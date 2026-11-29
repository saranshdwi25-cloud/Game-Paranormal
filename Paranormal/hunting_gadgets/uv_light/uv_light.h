#pragma once
#include <GLES3/gl3.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "../../graphics/math3d.h"
#include "../../graphics/lighting.h"
#include "../../player/controller.h"
#include "../../ghosts/world/house_room_registry.h"
#include "uv_light_material.h"
#include "uv_light_body.h"
#include "uv_light_sensor.h"
#include "uv_light_evidence.h"

// First-person UV torch controller: owns material, reusable mesh, sensor and
// equip/holster + idle/walk sway. Mirrors the EMF/IR device lifecycle.
class UVFlashlight {
private:
    UVLightMaterialLibrary materials;
    UVLightBodyMesh bodyMesh;
    UVFingerprintSensor sensor;
    UVEvidenceDecalRenderer evidenceRenderer;
    bool initialized=false, equipped=false, uvOn=false;
    float equipBlend=0.0f, idlePhase=0.0f, bobPhase=0.0f, moveIntensity=0.0f;
    float smoothedYaw=0.0f, smoothedPitch=0.0f, yawLag=0.0f, pitchLag=0.0f;

public:
    bool initialize(const paranormal::RoomBounds* room,uint32_t seed,const SceneGeometryBuffer* geometry=nullptr) {
        if(initialized) return true;
        if(!materials.initialize()) return false;
        if(!bodyMesh.initialize()) { materials.shutdown(); return false; }
        if(!evidenceRenderer.initialize()) { bodyMesh.shutdown(); materials.shutdown(); return false; }
        sensor.initialize(room,seed,geometry);
        equipped=false; uvOn=false; equipBlend=0.0f; initialized=true;
        return true;
    }

    void setEvidenceRoom(const paranormal::RoomBounds* room,uint32_t seed) { if(initialized) sensor.setCurrentGhostRoom(room,seed); }
    void resetEvidence(const paranormal::RoomBounds* room,uint32_t seed,const SceneGeometryBuffer* geometry=nullptr) { if(initialized) sensor.initialize(room,seed,geometry); }
    void setEquipped(bool value) { equipped=value; if(!equipped) uvOn=false; }
    void togglePower() { if(equipped) uvOn=!uvOn; }
    void setPower(bool value) { uvOn=equipped && value; }
    bool isOn() const { return equipped && uvOn; }
    bool isEquipped() const { return equipped; }
    bool isVisible() const { return equipBlend>0.01f; }
    bool isEvidenceVisible() const { return sensor.isEvidenceVisible(); }
    float getEvidenceDistance() const { return sensor.getEvidenceDistance(); }
    int getDiscoveredCount() const { return sensor.getDiscoveredCount(); }
    bool isConfigured() const { return sensor.isConfigured(); }

    void update(float dt,const FirstPersonController& player,bool shouldEquip,const SceneGeometryBuffer* geometry=nullptr) {
        if(!initialized) return;
        equipped=shouldEquip;
        if(!equipped) uvOn=false;
        if(dt<0.0f) dt=0.0f;
        if(dt>0.05f) dt=0.05f;
        float target=equipped?1.0f:0.0f;
        equipBlend+=(target-equipBlend)*(1.0f-std::exp(-8.0f*dt));
        if(std::fabs(target-equipBlend)<0.002f) equipBlend=target;
        sensor.update(player,equipped,uvOn,geometry);
        float speed=clampf(std::sqrt(player.moveX*player.moveX+player.moveY*player.moveY),0.0f,1.0f);
        moveIntensity+=(speed-moveIntensity)*0.12f;
        idlePhase+=dt*1.75f; bobPhase+=dt*(4.0f+6.4f*moveIntensity);
        if(idlePhase>6.2831853f) idlePhase-=6.2831853f;
        if(bobPhase>6.2831853f) bobPhase-=6.2831853f;
        float dy=player.yaw-smoothedYaw, dp=player.pitch-smoothedPitch;
        smoothedYaw=player.yaw; smoothedPitch=player.pitch;
        yawLag=clampf(yawLag+dy*0.32f,-0.08f,0.08f)*0.84f;
        pitchLag=clampf(pitchLag+dp*0.32f,-0.06f,0.06f)*0.84f;
    }

    void render(const FirstPersonController& player,const Mat4& viewProj,const LightingSystem& lighting,float aspect) {
        if(!initialized || !isVisible()) return;
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
        Vec3 cam=player.eye(), fwd=player.forward(), right=player.right(), up=player.up();
        float ease=equipBlend*equipBlend*(3.0f-2.0f*equipBlend);
        float bobX=std::cos(bobPhase*0.5f)*0.008f*moveIntensity+std::sin(idlePhase)*0.0018f;
        float bobY=std::fabs(std::sin(bobPhase))*0.009f*moveIntensity+std::cos(idlePhase*0.8f)*0.0022f;
        float af=clampf(aspect/(1600.0f/720.0f),0.72f,1.15f);
        Vec3 pos=cam+fwd*0.355f+right*(0.175f*af+bobX)-up*(0.115f+(1.0f-ease)*0.32f-bobY);
        Mat4 align=Mat4::identity();
        align.m[0]=right.x; align.m[4]=up.x; align.m[8]=-fwd.x;
        align.m[1]=right.y; align.m[5]=up.y; align.m[9]=-fwd.y;
        align.m[2]=right.z; align.m[6]=up.z; align.m[10]=-fwd.z;
        Mat4 tilt=multiply(Mat4::rotationY(-0.22f-yawLag),Mat4::rotationX(-0.08f-pitchLag-(1.0f-ease)*0.55f));
        Mat4 model=multiply(Mat4::translation(pos),multiply(align,tilt));
        Mat4 mvp=multiply(viewProj,model);
        bodyMesh.render(materials,mvp,model,cam,lighting,isOn());
    }

    void renderWorldEvidence(const Mat4& viewProj,const FirstPersonController& player) const {
        if(!initialized) return;
        evidenceRenderer.render(sensor,viewProj,player.eye(),player.forward(),isOn());
    }

    void shutdown() {
        evidenceRenderer.shutdown(); bodyMesh.shutdown(); materials.shutdown(); initialized=false;
    }
};
