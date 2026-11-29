#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "../ghosts/type/ghost_type.h"

namespace paranormal {

enum class EvidenceKind : uint8_t { EMFLevel5=0, UVFingerprint=1, FreezingTemperature=2, GhostOrbs=3, SpiritBox=4, GhostWriting=5, DOTSProjector=6, Count=7 };
enum class EvidenceState : uint8_t { Unknown=0, Confirmed=1, RuledOut=2 };

struct EvidenceRecord {
    EvidenceKind kind = EvidenceKind::EMFLevel5;
    EvidenceState state = EvidenceState::Unknown;
    float timeSeconds = 0.0f;
    std::string source;
    std::string note;
    bool automatic = false;
};

struct GhostDefinition {
    GhostType type;
    const char* name;
    const char* description;
    const char* behaviour;
    const char* strengths;
    const char* weaknesses;
    // Empty until the game has an implemented, verified type/evidence mapping.
    std::vector<EvidenceKind> evidence;
    bool hasVerifiedEvidenceProfile = false;
};

class GhostIdentification {
    EvidenceRecord evidence[static_cast<int>(EvidenceKind::Count)];
    GhostType selected = GhostType::Residual;
    bool submitted = false;
    bool resultCorrect = false;
public:
    GhostIdentification() { reset(); }
    void reset() {
        for (int i=0;i<static_cast<int>(EvidenceKind::Count);++i) {
            evidence[i]=EvidenceRecord(); evidence[i].kind=static_cast<EvidenceKind>(i);
        }
        selected=GhostType::Residual; submitted=false; resultCorrect=false;
    }
    static const char* evidenceName(EvidenceKind e) {
        switch(e){case EvidenceKind::EMFLevel5:return "EMF LEVEL 5";case EvidenceKind::UVFingerprint:return "UV FINGERPRINTS";case EvidenceKind::FreezingTemperature:return "FREEZING TEMPERATURE";case EvidenceKind::GhostOrbs:return "GHOST ORBS";case EvidenceKind::SpiritBox:return "SPIRIT BOX";case EvidenceKind::GhostWriting:return "GHOST WRITING";case EvidenceKind::DOTSProjector:return "DOTS PROJECTOR";default:return "UNKNOWN";}
    }
    bool setAutomatic(EvidenceKind e,float time,const char* source,const char* note) {
        if(submitted) return false;
        EvidenceRecord& r=evidence[static_cast<int>(e)];
        if(r.state==EvidenceState::Confirmed) return false;
        r.state=EvidenceState::Confirmed; r.timeSeconds=time; r.source=source?source:"DEVICE"; r.note=note?note:""; r.automatic=true; return true;
    }
    bool setManual(EvidenceKind e,EvidenceState s) {
        if(submitted) return false;
        EvidenceRecord& r=evidence[static_cast<int>(e)];
        if(r.automatic && r.state==EvidenceState::Confirmed) return false;
        r.state=s; r.automatic=false; return true;
    }
    const EvidenceRecord& get(EvidenceKind e) const { return evidence[static_cast<int>(e)]; }
    int confirmedCount() const { int n=0; for(const auto& e:evidence) if(e.state==EvidenceState::Confirmed) ++n; return n; }
    int candidateCount() const {
        int count=0; for(int t=0;t<static_cast<int>(GhostType::Count);++t) if(isCandidate(static_cast<GhostType>(t))) ++count; return count;
    }
    bool isCandidate(GhostType t) const {
        // No archetype currently declares a verified evidence signature. Never eliminate
        // a ghost from an absent/unknown mapping or from missing evidence.
        (void)t;
        return true;
    }
    int candidateCount(const GhostDefinition* definitions,int count) const {
        if(!definitions||count<=0) return static_cast<int>(GhostType::Count);
        int remaining=0; for(int i=0;i<count;++i) if(isCandidate(definitions[i])) ++remaining; return remaining;
    }
    bool isCandidate(const GhostDefinition& definition) const {
        if(!definition.hasVerifiedEvidenceProfile) return true;
        for(const auto& record:evidence){
            bool supported=false;
            for(EvidenceKind kind:definition.evidence) if(kind==record.kind){supported=true;break;}
            if(record.state==EvidenceState::Confirmed && !supported) return false;
            if(record.state==EvidenceState::RuledOut && supported) return false;
        }
        return true;
    }
    void select(GhostType t) { if(!submitted) selected=t; }
    GhostType selection() const { return selected; }
    bool submit(GhostType actual) { if(submitted) return resultCorrect; submitted=true; resultCorrect=(selected==actual); return resultCorrect; }
    bool isSubmitted() const { return submitted; }
    bool wasCorrect() const { return resultCorrect; }
};

} // namespace paranormal
