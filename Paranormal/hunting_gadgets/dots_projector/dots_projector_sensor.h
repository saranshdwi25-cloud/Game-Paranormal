#pragma once
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "../../graphics/math3d.h"
#include "../../player/controller.h"
#include "../../ghosts/ghost_manager.h"
#include "../../World/21st_street/scene_geometry.h"

// Directional, surface-only DOTS projector. The regular angular grid is raycast
// against static, transformed and instanced room meshes at placement time.
class DOTSProjectorSensor {
    const SceneGeometryBuffer* geometry=nullptr;
    const std::vector<Mat4>* dynamicTransforms=nullptr;
    std::vector<Vec3> projectionPoints,manifestationPoints;
    Vec3 origin,forward,right,up,lastGhostPosition;
    float horizontalSpread=0.6249f; // tan(32 degrees)
    float verticalSpread=0.7002f;   // tan(35 degrees)
    float range=5.0f;
    float manifestationTimer=0.0f,attemptTimer=0.0f;
    bool placed=false,powered=false,manifestationActive=false;
    bool manifestationObserved=false,evidenceConfirmed=false;
    uint32_t revision=1;
    // Projection is built incrementally so placing the unit never performs a
    // full-scene raycast burst on the gameplay thread.
    size_t projectionCursor=0;
    bool projectionBuilding=false;
    static constexpr int GRID_X=72; // 5-degree azimuth steps across all 360 degrees
    static constexpr int GRID_Y=9;
    std::mt19937 rng{0xD075u};

    static Vec3 transformPoint(const Mat4& m,const Vec3& p){
        return Vec3(m.m[0]*p.x+m.m[4]*p.y+m.m[8]*p.z+m.m[12],
                    m.m[1]*p.x+m.m[5]*p.y+m.m[9]*p.z+m.m[13],
                    m.m[2]*p.x+m.m[6]*p.y+m.m[10]*p.z+m.m[14]);
    }
    static bool rayTriangle(const Vec3& o,const Vec3& d,const Vec3& a,const Vec3& b,const Vec3& c,float& t,float maxD){
        const Vec3 e1=b-a,e2=c-a,h=cross3(d,e2);const float det=dot3(e1,h);
        if(std::fabs(det)<1.0e-6f)return false;
        const float inv=1.0f/det;const Vec3 s=o-a;const float u=inv*dot3(s,h);
        if(u<0.0f||u>1.0f)return false;const Vec3 q=cross3(s,e1);const float v=inv*dot3(d,q);
        if(v<0.0f||u+v>1.0f)return false;const float hit=inv*dot3(e2,q);
        if(hit<0.10f||hit>maxD)return false;t=hit;return true;
    }
    template<class F> void forEachWorldTriangle(F&& fn)const{
        if(!geometry)return;
        auto visitRange=[&](size_t begin,size_t end,const Mat4* transform){
            end=std::min(end,geometry->indices.size());
            for(size_t i=begin;i+2<end;i+=3){
                const uint32_t ia=geometry->indices[i],ib=geometry->indices[i+1],ic=geometry->indices[i+2];
                if(ia>=geometry->vertices.size()||ib>=geometry->vertices.size()||ic>=geometry->vertices.size())continue;
                const StreetVertex& va=geometry->vertices[ia];const StreetVertex& vb=geometry->vertices[ib];const StreetVertex& vc=geometry->vertices[ic];
                Vec3 a(va.px,va.py,va.pz),b(vb.px,vb.py,vb.pz),c(vc.px,vc.py,vc.pz);
                if(transform){a=transformPoint(*transform,a);b=transformPoint(*transform,b);c=transformPoint(*transform,c);}
                fn(a,b,c);
            }
        };
        if(geometry->batches.empty())visitRange(0,geometry->indices.size(),nullptr);
        else for(const StreetMaterialBatch& batch:geometry->batches){
            const Mat4* transform=nullptr;
            if(batch.dynamicTransformIndex>=0&&dynamicTransforms&&static_cast<size_t>(batch.dynamicTransformIndex)<dynamicTransforms->size())
                transform=&(*dynamicTransforms)[static_cast<size_t>(batch.dynamicTransformIndex)];
            visitRange(batch.indexOffset,static_cast<size_t>(batch.indexOffset)+batch.indexCount,transform);
        }
        // Furniture and props rendered through instanced prototypes are not in
        // the merged world index buffer; include each prototype instance here.
        for(const InstancedPrototypeSpec& proto:geometry->instancedPrototypes){
            for(const Mat4& instance:proto.instanceTransforms){
                for(size_t i=0;i+2<proto.localIndices.size();i+=3){
                    const uint32_t ia=proto.localIndices[i],ib=proto.localIndices[i+1],ic=proto.localIndices[i+2];
                    if(ia>=proto.localVertices.size()||ib>=proto.localVertices.size()||ic>=proto.localVertices.size())continue;
                    const StreetVertex& va=proto.localVertices[ia];const StreetVertex& vb=proto.localVertices[ib];const StreetVertex& vc=proto.localVertices[ic];
                    fn(transformPoint(instance,Vec3(va.px,va.py,va.pz)),transformPoint(instance,Vec3(vb.px,vb.py,vb.pz)),transformPoint(instance,Vec3(vc.px,vc.py,vc.pz)));
                }
            }
        }
    }
    bool nearestSurfaceHit(const Vec3& rayOrigin,const Vec3& dir,float& closest)const{
        bool hit=false;closest=range;
        forEachWorldTriangle([&](const Vec3& a,const Vec3& b,const Vec3& c){float t=0.0f;if(rayTriangle(rayOrigin,dir,a,b,c,t,range)&&t<closest){closest=t;hit=true;}});
        return hit;
    }
    bool clearView(const Vec3& from,const Vec3& to)const{
        const Vec3 delta=to-from;const float d=delta.length();if(d<0.3f)return true;
        const Vec3 dir=delta*(1.0f/d);const float limit=d-0.10f;bool blocked=false;
        forEachWorldTriangle([&](const Vec3& a,const Vec3& b,const Vec3& c){if(blocked)return;float t=0.0f;if(rayTriangle(from,dir,a,b,c,t,limit))blocked=true;});
        return !blocked;
    }
    bool insideProjectionFrustum(const Vec3& p)const{
        // The emitter now covers the full horizontal 360-degree ring.
        // Keep a vertical fan so evidence is limited to the projector's
        // actual upper/lower coverage rather than an unrestricted sphere.
        const Vec3 rel=p-origin;
        const float horizontalDistance=std::sqrt(rel.x*rel.x+rel.z*rel.z);
        if(horizontalDistance<0.18f||horizontalDistance>range)return false;
        return std::fabs(rel.y)<=horizontalDistance*verticalSpread;
    }
    void buildProjection(){
        // Start/restart only. Actual scene queries are spread over later frames.
        // The azimuth spans a complete circle; each azimuth has vertical rows.
        projectionPoints.clear();
        projectionPoints.reserve(GRID_X*GRID_Y);
        projectionCursor=0;
        projectionBuilding=true;
        ++revision;
    }
    void processProjectionBudget(){
        if(!projectionBuilding||!placed||!powered)return;
        constexpr size_t RAYS_PER_FRAME=4;
        constexpr size_t TOTAL=static_cast<size_t>(GRID_X*GRID_Y);
        const Vec3 rayOrigin=origin+forward*0.045f;
        const size_t end=std::min(TOTAL,projectionCursor+RAYS_PER_FRAME);
        for(;projectionCursor<end;++projectionCursor){
            const int x=static_cast<int>(projectionCursor%GRID_X);
            const int y=static_cast<int>(projectionCursor/GRID_X);
            const float azimuth=(static_cast<float>(x)+0.5f)*(6.28318530718f/static_cast<float>(GRID_X));
            const float fy=(2.0f*(static_cast<float>(y)+0.5f)/GRID_Y-1.0f)*verticalSpread;
            const Vec3 horizontal=forward*std::cos(azimuth)+right*std::sin(azimuth);
            const Vec3 dir=(horizontal+up*fy).normalized();
            float hitDistance=range;
            if(nearestSurfaceHit(rayOrigin,dir,hitDistance))
                projectionPoints.push_back(rayOrigin+dir*std::max(0.02f,hitDistance-0.018f));
        }
        ++revision;
        if(projectionCursor>=TOTAL){projectionBuilding=false;++revision;}
    }
    void buildManifestation(const Vec3& ghostPos){
        manifestationPoints.clear();manifestationPoints.reserve(72);
        // A compact, dotted human silhouette. It is only generated while the
        // DOTS-evidence ghost is physically inside the directional beam.
        const float levels[12]={0.08f,0.22f,0.38f,0.55f,0.72f,0.90f,1.08f,1.25f,1.42f,1.58f,1.73f,1.86f};
        for(int y=0;y<12;++y){
            const float half=(y<2?0.12f:(y<5?0.18f:(y<10?0.28f:0.13f)));
            for(int side=-2;side<=2;++side){
                const float x=half*(static_cast<float>(side)*0.5f);
                manifestationPoints.push_back(ghostPos+right*x+up*(levels[y]-0.92f));
            }
        }
        lastGhostPosition=ghostPos;++revision;
    }
public:
    bool isPlaced()const{return placed;}
    bool isOn()const{return placed&&powered;}
    bool isManifestationActive()const{return manifestationActive;}
    bool hasObservedManifestation()const{return manifestationObserved;}
    bool isEvidenceConfirmed()const{return evidenceConfirmed;}
    const std::vector<Vec3>& getProjectionPoints()const{return projectionPoints;}
    const std::vector<Vec3>& getManifestationPoints()const{return manifestationPoints;}
    uint32_t getRevision()const{return revision;}
    bool isProjectionBuilding()const{return projectionBuilding;}
    float getProjectionProgress()const{return projectionBuilding?static_cast<float>(projectionCursor)/static_cast<float>(GRID_X*GRID_Y):1.0f;}
    Vec3 getOrigin()const{return origin;}
    Vec3 getForward()const{return forward;}

    void setProjectionAngles(float horizontalDegrees,float verticalDegrees){
        horizontalDegrees=clampf(horizontalDegrees,8.0f,70.0f);verticalDegrees=clampf(verticalDegrees,8.0f,60.0f);
        horizontalSpread=std::tan(horizontalDegrees*0.01745329252f);verticalSpread=std::tan(verticalDegrees*0.01745329252f);
        if(placed)buildProjection();
    }
    void setProjectionRange(float meters){range=clampf(meters,1.5f,6.0f);if(placed)buildProjection();}
    void place(const FirstPersonController& player,uint32_t seed,const SceneGeometryBuffer* scene,const std::vector<Mat4>* transforms=nullptr){
        geometry=scene;dynamicTransforms=transforms;
        forward=Vec3(player.forward().x,0.0f,player.forward().z).normalized();
        if(forward.length()<0.01f)forward=Vec3(0,0,-1);
        right=Vec3(forward.z,0,-forward.x).normalized();up=Vec3(0,1,0);
        // Place the emitter low, facing the direction the player is looking.
        origin=player.position+forward*0.34f;origin.y=player.position.y-1.38f;
        rng.seed(seed^0xD075A11u);placed=true;powered=true;manifestationActive=false;
        manifestationObserved=false;evidenceConfirmed=false;manifestationTimer=0;attemptTimer=0;
        manifestationPoints.clear();buildProjection();
    }
    void pack(){placed=false;powered=false;projectionBuilding=false;projectionCursor=0;manifestationActive=false;manifestationObserved=false;manifestationPoints.clear();projectionPoints.clear();geometry=nullptr;dynamicTransforms=nullptr;++revision;}
    void togglePower(){if(!placed)return;powered=!powered;if(!powered){manifestationActive=false;manifestationObserved=false;manifestationTimer=0;manifestationPoints.clear();++revision;}}
    void resetEvidence(){manifestationObserved=false;evidenceConfirmed=false;manifestationActive=false;manifestationTimer=attemptTimer=0;manifestationPoints.clear();++revision;}
    void update(float dt,const FirstPersonController& player,const paranormal::GhostManager& ghost){
        manifestationObserved=false;
        if(isOn())processProjectionBudget();
        if(!isOn()||!ghost.isActive()||dt<=0.0f)return;dt=std::min(dt,0.05f);
        if(manifestationTimer>0){manifestationTimer=std::max(0.0f,manifestationTimer-dt);if(manifestationTimer<=0){manifestationActive=false;manifestationPoints.clear();++revision;}}
        const auto& g=ghost.getActiveGhost();if(!g.profile.hasDOTSProjectorEvidence)return;
        const bool inField=insideProjectionFrustum(g.physicalPosition)&&clearView(origin,g.physicalPosition);
        if(inField&&!manifestationActive){attemptTimer-=dt;if(attemptTimer<=0){
            std::uniform_real_distribution<float> chance(0.0f,1.0f);
            if(chance(rng)<0.28f){manifestationActive=true;manifestationTimer=2.6f;buildManifestation(g.physicalPosition);}
            attemptTimer=1.0f;
        }}
        if(manifestationActive){
            const Vec3 delta=g.physicalPosition-lastGhostPosition;if(dot3(delta,delta)>0.0225f)buildManifestation(g.physicalPosition);
            const Vec3 target=g.physicalPosition+up*0.15f,to=target-player.eye();const float d=to.length();
            if(d>0.01f&&d<13.0f&&dot3(player.forward(),to*(1.0f/d))>0.72f&&clearView(player.eye(),target)){
                manifestationObserved=true;evidenceConfirmed=true;
            }
        }
    }
};
