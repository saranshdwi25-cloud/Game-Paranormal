#pragma once
#include <GLES3/gl3.h>
#include <cmath>
#include <algorithm>
#include "../../graphics/math3d.h"
#include "../../graphics/lighting.h"
#include "../../player/controller.h"
#include "../../ghosts/ghost_manager.h"
#include "../../World/21st_street/scene_geometry.h"
#include "dots_projector_material.h"
#include "dots_projector_body.h"
#include "dots_projector_sensor.h"
#include "dots_projector_evidence.h"

// Full gadget controller. Mirrors the EMF/IR/UV architecture: material library,
// cached indexed body mesh, sensor/evidence simulation and a small lifecycle API.
class DOTSProjector {
    DOTSProjectorMaterialLibrary materials;
    DOTSProjectorBodyMesh bodyMesh;
    DOTSProjectorSensor sensor;
    mutable DOTSProjectorEvidenceRenderer evidenceRenderer;
    bool initialized=false,equipped=false;
    float equipBlend=0.0f,idlePhase=0.0f,bobPhase=0.0f,moveIntensity=0.0f;
    float smoothedYaw=0.0f,smoothedPitch=0.0f,yawLag=0.0f,pitchLag=0.0f;

    static Mat4 makeModel(const Vec3& position,const Vec3& right,const Vec3& up,const Vec3& forward){
        Mat4 m=Mat4::identity();
        m.m[0]=right.x;m.m[1]=right.y;m.m[2]=right.z;
        m.m[4]=up.x;m.m[5]=up.y;m.m[6]=up.z;
        m.m[8]=forward.x;m.m[9]=forward.y;m.m[10]=forward.z;
        m.m[12]=position.x;m.m[13]=position.y;m.m[14]=position.z;return m;
    }
public:
    bool initialize(){
        if(initialized)return true;
        if(!materials.initialize())return false;
        if(!bodyMesh.initialize()){materials.shutdown();return false;}
        if(!evidenceRenderer.initialize()){bodyMesh.shutdown();materials.shutdown();return false;}
        equipped=false;equipBlend=0.0f;initialized=true;return true;
    }
    void shutdown(){evidenceRenderer.shutdown();bodyMesh.shutdown();materials.shutdown();initialized=false;equipped=false;equipBlend=0.0f;}
    void setEquipped(bool value){equipped=value;}
    bool isEquipped()const{return equipped;}
    bool isVisible()const{return equipBlend>0.01f;}
    bool isDeployed()const{return sensor.isPlaced();}
    bool isOn()const{return sensor.isOn();}
    bool hasObservedManifestation()const{return sensor.hasObservedManifestation();}
    bool isEvidenceConfirmed()const{return sensor.isEvidenceConfirmed();}
    bool isManifestationActive()const{return sensor.isManifestationActive();}
    void resetEvidence(){sensor.resetEvidence();}
    void setProjectionAngles(float horizontalDegrees,float verticalDegrees){sensor.setProjectionAngles(horizontalDegrees,verticalDegrees);}
    void setProjectionRange(float meters){sensor.setProjectionRange(meters);}

    void placeOrPack(const FirstPersonController& player,uint32_t seed,const SceneGeometryBuffer* geometry=nullptr,const std::vector<Mat4>* transforms=nullptr){
        if(!sensor.isPlaced())sensor.place(player,seed,geometry,transforms);else sensor.pack();
    }
    void pickUp(){ sensor.pack(); }
    void togglePower(){sensor.togglePower();}

    void update(float dt,const FirstPersonController& player,const paranormal::GhostManager& ghost,bool shouldEquip=false){
        if(!initialized)return;if(dt<0.0f)dt=0.0f;if(dt>0.05f)dt=0.05f;
        equipped=shouldEquip;
        const float target=equipped?1.0f:0.0f;
        equipBlend+=(target-equipBlend)*(1.0f-std::exp(-8.0f*dt));
        if(std::fabs(target-equipBlend)<0.002f)equipBlend=target;
        sensor.update(dt,player,ghost);
        const float speed=clampf(std::sqrt(player.moveX*player.moveX+player.moveY*player.moveY),0.0f,1.0f);
        moveIntensity+=(speed-moveIntensity)*0.12f;idlePhase+=dt*1.7f;bobPhase+=dt*(4.0f+6.2f*moveIntensity);
        if(idlePhase>6.2831853f)idlePhase-=6.2831853f;if(bobPhase>6.2831853f)bobPhase-=6.2831853f;
        const float dy=player.yaw-smoothedYaw,dp=player.pitch-smoothedPitch;smoothedYaw=player.yaw;smoothedPitch=player.pitch;
        yawLag=clampf(yawLag+dy*0.30f,-0.075f,0.075f)*0.84f;
        pitchLag=clampf(pitchLag+dp*0.30f,-0.055f,0.055f)*0.84f;
    }

    // World render: deployed textured model plus its cached projection-dot batch.
    void renderWorld(const Mat4& viewProj,const FirstPersonController& player,const LightingSystem& lighting)const{
        if(!initialized||!sensor.isPlaced())return;
        const Vec3 f=sensor.getForward(),r=Vec3(f.z,0.0f,-f.x).normalized(),u(0,1,0);
        const Mat4 model=makeModel(sensor.getOrigin(),r,u,f);
        bodyMesh.render(materials,viewProj,model,player.eye(),lighting,sensor.isOn());
        evidenceRenderer.render(sensor,viewProj);
    }

    // First-person model render follows the same camera-relative placement and
    // equip/holster animation style as UVFlashlight and EMFReader.
    void renderHandheld(const FirstPersonController& player,const Mat4& viewProj,const LightingSystem& lighting,float aspect)const{
        if(!initialized||!equipped||sensor.isPlaced()||equipBlend<=0.01f)return;
        glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
        glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
        const Vec3 cam=player.eye(),f=player.forward(),r=player.right(),u=player.up();
        const float ease=equipBlend*equipBlend*(3.0f-2.0f*equipBlend);
        const float af=clampf(aspect/(1600.0f/720.0f),0.72f,1.15f);
        const float bobX=std::cos(bobPhase*0.5f)*0.007f*moveIntensity+std::sin(idlePhase)*0.0017f;
        const float bobY=std::fabs(std::sin(bobPhase))*0.008f*moveIntensity+std::cos(idlePhase*0.8f)*0.0020f;
        const Vec3 pos=cam+f*0.37f+r*(0.17f*af+bobX)-u*(0.13f+(1.0f-ease)*0.30f-bobY);
        Mat4 tilt=multiply(Mat4::rotationY(-0.18f-yawLag),Mat4::rotationX(-0.10f-pitchLag-(1.0f-ease)*0.52f));
        Mat4 basis=makeModel(Vec3(),r,u,f);Mat4 model=multiply(Mat4::translation(pos),multiply(basis,tilt));
        bodyMesh.render(materials,viewProj,model,cam,lighting,false);
    }
};
