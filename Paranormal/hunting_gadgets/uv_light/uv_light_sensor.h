#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "../../graphics/math3d.h"
#include "../../player/controller.h"
#include "../../ghosts/world/house_room_registry.h"
#include "../../World/21st_street/scene_geometry.h"

// World-space UV evidence scanner. Evidence belongs to the selected room,
// but is revealed only when the UV torch is equipped and the player aims at it.
class UVFingerprintSensor {
private:
    struct Fingerprint {
        Vec3 position;
        Vec3 normal;
        bool discovered = false;
    };
    Fingerprint prints[3];
    bool configured = false;
    bool evidenceVisible = false;
    int visibleIndex = -1;
    float evidenceDistance = 0.0f;
    int discoveredCount = 0;

public:
    void initialize(const paranormal::RoomBounds* room, uint32_t seed, const SceneGeometryBuffer* geometry=nullptr) {
        configured=false; evidenceVisible=false; visibleIndex=-1;
        discoveredCount=0;
        if(!room) return;
        const float margin=0.24f;
        const int side=static_cast<int>(seed%4u);
        const float ts[7]={0.16f,0.25f,0.34f,0.50f,0.66f,0.75f,0.84f};
        int placed=0;
        for(int i=0;i<3;++i) {
            bool found=false;
            for(int k=0;k<7 && !found;++k) {
                float t=ts[(k+i*2+(seed%7u))%7]; Vec3 pos,n;
                if(side==0) { pos=Vec3(room->minX+margin,room->floorY+1.48f,room->minZ+(room->maxZ-room->minZ)*t); n=Vec3(1,0,0); }
                else if(side==1) { pos=Vec3(room->maxX-margin,room->floorY+1.48f,room->minZ+(room->maxZ-room->minZ)*t); n=Vec3(-1,0,0); }
                else if(side==2) { pos=Vec3(room->minX+(room->maxX-room->minX)*t,room->floorY+1.48f,room->minZ+margin); n=Vec3(0,0,1); }
                else { pos=Vec3(room->minX+(room->maxX-room->minX)*t,room->floorY+1.48f,room->maxZ-margin); n=Vec3(0,0,-1); }
                bool blocked=false;
                if(geometry) for(const auto& c:geometry->colliders) {
                    if(pos.x>=c.minX-0.12f && pos.x<=c.maxX+0.12f && pos.y>=c.minY-0.12f && pos.y<=c.maxY+0.12f && pos.z>=c.minZ-0.12f && pos.z<=c.maxZ+0.12f) { blocked=true; break; }
                }
                if(!blocked) { prints[i].position=pos; prints[i].normal=n; found=true; }
            }
            prints[i].discovered=false;
            if(found) ++placed;
        }
        configured=(placed>0);
    }

    // Fingerprints are persistent world evidence; room changes never relocate them.
    void setCurrentGhostRoom(const paranormal::RoomBounds* room,uint32_t seed) {
        // Evidence locations are persistent world objects. Do not teleport undiscovered
        // prints when the ghost wanders; future interactions may create new traces.
        (void)room; (void)seed;
        return;
        /*if(!room) return;
        const float margin=0.24f;
        const int side=static_cast<int>(seed%4u);
        const float ts[3]={0.31f,0.50f,0.69f};
        for(int i=0;i<3;++i){
            if(prints[i].discovered) continue;
            float t=ts[i];
            if(side==0){prints[i].position=Vec3(room->minX+margin,room->floorY+1.48f,room->minZ+(room->maxZ-room->minZ)*t);prints[i].normal=Vec3(1,0,0);}
            else if(side==1){prints[i].position=Vec3(room->maxX-margin,room->floorY+1.48f,room->minZ+(room->maxZ-room->minZ)*t);prints[i].normal=Vec3(-1,0,0);}
            else if(side==2){prints[i].position=Vec3(room->minX+(room->maxX-room->minX)*t,room->floorY+1.48f,room->minZ+margin);prints[i].normal=Vec3(0,0,1);}
            else{prints[i].position=Vec3(room->minX+(room->maxX-room->minX)*t,room->floorY+1.48f,room->maxZ-margin);prints[i].normal=Vec3(0,0,-1);}
        }
        configured=true;
        */
    }

    static bool occluded(const Vec3& origin,const Vec3& dir,float targetDistance,const SceneGeometryBuffer* geometry) {
        if(!geometry) return false;
        for(const auto& c:geometry->colliders){
            float lo=0.0f,hi=targetDistance;
            const float o[3]={origin.x,origin.y,origin.z}, d[3]={dir.x,dir.y,dir.z};
            const float mn[3]={c.minX,c.minY,c.minZ}, mx[3]={c.maxX,c.maxY,c.maxZ};
            bool hit=true;
            for(int a=0;a<3;++a){
                if(std::fabs(d[a])<1e-6f){if(o[a]<mn[a]||o[a]>mx[a]){hit=false;break;}}
                else {float t1=(mn[a]-o[a])/d[a],t2=(mx[a]-o[a])/d[a];if(t1>t2)std::swap(t1,t2);lo=std::max(lo,t1);hi=std::min(hi,t2);if(lo>hi){hit=false;break;}}
            }
            if(hit && lo>0.04f && lo<targetDistance-0.36f) return true;
        }
        return false;
    }

    void update(const FirstPersonController& player,bool equipped,bool uvOn,const SceneGeometryBuffer* geometry=nullptr) {
        evidenceVisible=false; visibleIndex=-1; evidenceDistance=0.0f;
        if(!configured || !equipped || !uvOn) return;
        const Vec3 eye=player.eye(), forward=player.forward();
        float best=999.0f;
        for(int i=0;i<3;++i) {
            Vec3 delta=prints[i].position-eye;
            float d=delta.length();
            if(d<0.15f || d>10.5f) continue;
            Vec3 dir=delta*(1.0f/d);
            const float facing=dot3(forward,dir);
            // Require the player to face the surface, not merely look near it.
            if(facing>0.875f && d<best && !occluded(eye,dir,d,geometry)) { best=d; visibleIndex=i; }
        }
        if(visibleIndex>=0) {
            evidenceVisible=true;
            evidenceDistance=best;
            // Discovery is persistent once illuminated at close range.
            if(best<2.2f && !prints[visibleIndex].discovered) {
                prints[visibleIndex].discovered=true;
                ++discoveredCount;
            }
        }
    }

    bool isEvidenceVisible() const { return evidenceVisible; }
    float getEvidenceDistance() const { return evidenceDistance; }
    bool isConfigured() const { return configured; }
    int getDiscoveredCount() const { return discoveredCount; }
    int getPrintCount() const { return configured ? 3 : 0; }
    Vec3 getPrintPosition(int i) const { return (i>=0 && i<3) ? prints[i].position : Vec3(); }
    Vec3 getPrintNormal(int i) const { return (i>=0 && i<3) ? prints[i].normal : Vec3(0,0,1); }
};
