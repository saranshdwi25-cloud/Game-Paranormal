#pragma once
#include "ghost_identification.h"
#include "investigation_log.h"
#include "../ghosts/ghost_manager.h"
#include "../hunting_gadgets/uv_light/uv_light.h"
#include "../hunting_gadgets/dots_projector/dots_projector.h"

namespace paranormal {
class InvestigationManager {
    GhostIdentification identification;
    InvestigationLog log;
    float elapsed=0.0f, emfFiveTimer=0.0f;
    int lastUVCount=0;
    int lastGhostRoom=-2;
    GhostActivityState lastActivity=GhostActivityState::Dormant;
    bool hasLastActivity=false;
    int lastPlayerRoom=-2;
    bool started=false;
public:
    void begin(){identification.reset();log.reset();elapsed=0;emfFiveTimer=0;lastUVCount=0;lastGhostRoom=-2;lastPlayerRoom=-2;hasLastActivity=false;started=true;log.add(0,"SYSTEM","Investigation started at 21st Street.");}
    void update(float dt,const EMFReader& emf,const IRThermometer& ir,const UVFlashlight& uv,const DOTSProjector& dots,bool emfEquipped,const GhostManager* ghost,const Vec3& playerPosition){
        if(!started||dt<=0) return; elapsed+=dt;
        if(emfEquipped && emf.getSensor().getLevel()==5) emfFiveTimer+=dt; else emfFiveTimer=0.0f;
        if(emfFiveTimer>=0.75f && identification.setAutomatic(EvidenceKind::EMFLevel5,elapsed,"EMF READER","Level 5 signal held for 0.75 seconds."))
            log.add(elapsed,"EVIDENCE","EMF Level 5 confirmed by the reader.");
        int uvCount=uv.getDiscoveredCount();
        if(uvCount>lastUVCount){
            char msg[96]; std::snprintf(msg,sizeof(msg),"UV fingerprint discovered (%d/3).",uvCount);
            log.add(elapsed,"EVIDENCE",msg);
            identification.setAutomatic(EvidenceKind::UVFingerprint,elapsed,"UV FLASHLIGHT","Fingerprint illuminated and discovered by the player.");
            lastUVCount=uvCount;
        }
        if(ir.getSensor().isReadingValid() && ir.getSensor().getTemperatureC()<=0.0f &&
           identification.setAutomatic(EvidenceKind::FreezingTemperature,elapsed,"IR THERMOMETER","A valid scanned surface reading was at or below 0 C."))
            log.add(elapsed,"EVIDENCE","Freezing-range temperature reading confirmed by IR scan.");
        if(dots.isEvidenceConfirmed() &&
           identification.setAutomatic(EvidenceKind::DOTSProjector,elapsed,"DOTS PROJECTOR","The player observed a ghost manifestation inside the active projection field."))
            log.add(elapsed,"EVIDENCE","DOTS manifestation visually observed and confirmed.");
        if(ghost && ghost->isActive()){
            const auto& rooms=ghost->getRoomRegistry().getRooms();
            const Vec3 gp=ghost->getActiveGhost().physicalPosition;
            const auto& cfg=ghost->getWorldConfig();
            bool inside=gp.x>=cfg.houseMinX&&gp.x<=cfg.houseMaxX&&gp.z>=cfg.houseMinZ&&gp.z<=cfg.houseMaxZ;
            int room=ghost->getRoomRegistry().findRoomIndexAt(gp,inside);
            if(room!=lastGhostRoom){
                if(lastGhostRoom!=-2){char msg[128];std::snprintf(msg,sizeof(msg),"Ghost physical position moved into %s.",room>=0?rooms[room].name.c_str():"an unregistered area");log.add(elapsed,"GHOST",msg);}
                lastGhostRoom=room;
            }
            GhostActivityState state=ghost->getScheduler().getState();
            if(hasLastActivity && state!=lastActivity){char msg[128];std::snprintf(msg,sizeof(msg),"Ghost activity changed to %s.",ghostActivityStateToString(state));log.add(elapsed,"ACTIVITY",msg);}
            lastActivity=state;hasLastActivity=true;
        }
        if(ghost){
            const auto& rooms=ghost->getRoomRegistry().getRooms();
            const auto& cfg=ghost->getWorldConfig();
            bool inside=playerPosition.x>=cfg.houseMinX&&playerPosition.x<=cfg.houseMaxX&&playerPosition.z>=cfg.houseMinZ&&playerPosition.z<=cfg.houseMaxZ;
            int room=ghost->getRoomRegistry().findRoomIndexAt(playerPosition,inside);
            if(room!=lastPlayerRoom){if(lastPlayerRoom!=-2&&room>=0){char msg[128];std::snprintf(msg,sizeof(msg),"Player entered %s.",rooms[room].name.c_str());log.add(elapsed,"LOCATION",msg);}lastPlayerRoom=room;}
        }
    }
    void note(float time,const char* category,const char* message){log.add(time,category,message);}
    void reset(){begin();}
    float time() const{return elapsed;}
    const GhostIdentification& getIdentification() const{return identification;}
    GhostIdentification& getIdentification(){return identification;}
    const InvestigationLog& getLog() const{return log;}
    bool startedOK() const{return started;}
};
}
