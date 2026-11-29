#pragma once
#include "ghost_identification.h"
namespace paranormal {
inline const GhostDefinition* getGhostDefinitions(){
    static const GhostDefinition defs[]={
        {GhostType::Residual,"RESIDUAL","A lingering imprint with generally subdued activity.","Mostly passive/dormant with occasional activity.","Lower EMF output and subtle temperature offsets.","No verified weakness is implemented.",{EvidenceKind::UVFingerprint},true},
        {GhostType::Poltergeist,"POLTERGEIST","A volatile entity with frequent electromagnetic disturbances.","Frequent active periods and stronger EMF spikes.","Higher EMF intensity and more frequent disturbances.","No verified weakness is implemented.",{EvidenceKind::EMFLevel5,EvidenceKind::UVFingerprint},true},
        {GhostType::Wraith,"WRAITH","A frigid atmospheric anomaly with pronounced cold spots.","Longer cold anomalies and activity-linked temperature drops.","Strong room-wide cooling and large cold-spot radius.","No verified weakness is implemented.",{EvidenceKind::EMFLevel5,EvidenceKind::UVFingerprint,EvidenceKind::FreezingTemperature},true},
        {GhostType::Hollow,"HOLLOW","A quiet entity whose presence is easier to notice through visual manifestations.","Long pauses, subtle disturbances, and slow movement.","Low electromagnetic activity and a reserved activity cycle.","Its silence can make investigations take longer.",{EvidenceKind::DOTSProjector,EvidenceKind::GhostWriting,EvidenceKind::SpiritBox,EvidenceKind::UVFingerprint},true},
        {GhostType::Stalker,"STALKER","An entity that tends to drift toward the investigator without constantly revealing itself.","Selects wander targets near the player's room and keeps its distance unpredictably.","More frequent proximity-related activity.","Its movement can be mistaken for ordinary roaming.",{EvidenceKind::SpiritBox,EvidenceKind::UVFingerprint,EvidenceKind::EMFLevel5},true},
        {GhostType::Warden,"WARDEN","A territorial entity strongly associated with its assigned room.","Strongly favours its assigned room but occasionally wanders into other rooms.","Steady EMF spikes and controlled movement.","Its territorial pattern can make it appear less mobile.",{EvidenceKind::DOTSProjector,EvidenceKind::GhostWriting,EvidenceKind::EMFLevel5,EvidenceKind::UVFingerprint},true},
        {GhostType::Mimic,"MIMIC","An entity that imitates selected movement temperaments while retaining a fixed evidence identity.","Uses a seeded movement style for the entire investigation.","Its movement can resemble another archetype.","Behavioural imitation does not change its evidence signature.",{EvidenceKind::GhostOrbs,EvidenceKind::SpiritBox,EvidenceKind::UVFingerprint},true}
    }; return defs;
}
inline int getGhostDefinitionCount(){return static_cast<int>(GhostType::Count);}
}
