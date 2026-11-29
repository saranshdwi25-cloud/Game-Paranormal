#pragma once
#include "ghost_identification.h"
namespace paranormal {
struct EvidenceDefinition { EvidenceKind kind; const char* title; const char* acquisition; const char* confirmation; };
inline const EvidenceDefinition* getEvidenceDefinitions(){
    static const EvidenceDefinition defs[]={
        {EvidenceKind::EMFLevel5,"EMF Level 5","EMF reader while equipped and sampling the ghost signal","Reader remains at Level 5 for at least 0.75 seconds"},
        {EvidenceKind::UVFingerprint,"UV Fingerprints","Illuminate a configured fingerprint with the equipped UV flashlight","Fingerprint is discovered within close range"},
        {EvidenceKind::FreezingTemperature,"Freezing Temperature","Aim the IR thermometer at a surface in the ghost's currently affected room","A valid measured surface reading is at or below 0 C"},
        {EvidenceKind::GhostOrbs,"Ghost Orbs","Observe the ghost's room with a suitable camera","Visual observation confirmation is not yet implemented"},
        {EvidenceKind::SpiritBox,"Spirit Box","Ask questions with a Spirit Box in an appropriate location","Spirit Box acquisition is not yet implemented"},
        {EvidenceKind::GhostWriting,"Ghost Writing","Observe a ghost interaction with a writing surface","Writing acquisition is not yet implemented"},
        {EvidenceKind::DOTSProjector,"DOTS Projector","Observe the ghost manifesting inside an active projector field","A valid manifestation is observed by the player"}
    }; return defs;
}
inline int getEvidenceDefinitionCount(){return static_cast<int>(EvidenceKind::Count);}
}
