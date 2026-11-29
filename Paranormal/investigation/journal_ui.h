#pragma once
#include <algorithm>
#include "investigation_manager.h"
#include "ghost_database.h"

namespace paranormal {
enum class JournalPage : int { Overview=0, Evidence=1, Behaviour=2, Database=3, Identify=4 };
struct JournalRect { float x0,y0,x1,y1; bool contains(float x,float y) const { return x>=x0&&x<=x1&&y>=y0&&y<=y1; } };
class JournalUI {
    bool open=false;
    JournalPage page=JournalPage::Overview;
    float x0=0,y0=0,x1=0,y1=0,scale=1;
public:
    void updateLayout(float w,float h){
        scale=std::max(0.65f,h/720.0f);
        float pw=std::min(w*0.94f,1320.0f*scale), ph=std::min(h*0.92f,650.0f*scale);
        x0=(w-pw)*0.5f; x1=x0+pw; y0=(h-ph)*0.5f; y1=y0+ph;
    }
    bool isOpen()const{return open;}
    void toggle(){open=!open;}
    void close(){open=false;}
    JournalPage getPage()const{return page;}
    float left()const{return x0;} float top()const{return y0;} float right()const{return x1;} float bottom()const{return y1;} float uiScale()const{return scale;}
    JournalRect closeButton() const { return {x1-82*scale,y0+16*scale,x1-22*scale,y0+64*scale}; }
    JournalRect tabButton(int i) const { float gap=8*scale,w=(x1-x0-64*scale-4*gap)/5.0f;float x=x0+24*scale+i*(w+gap);return{x,y0+72*scale,x+w,y0+124*scale}; }
    JournalRect evidenceButton(int i) const {float x=x1-286*scale,y=y0+154*scale+i*60*scale;return{x,y,x+246*scale,y+52*scale};}
    JournalRect candidateButton(int i) const {float x=x0+40*scale,y=y0+156*scale+i*52*scale;return{x,y,x1-40*scale,y+46*scale};}
    JournalRect submitButton() const {return{x1-300*scale,y1-82*scale,x1-38*scale,y1-28*scale};}
    bool selectionIsCandidate(const GhostIdentification& id) const {
        const GhostDefinition* defs=getGhostDefinitions();
        for(int i=0;i<getGhostDefinitionCount();++i) if(defs[i].type==id.selection()) return id.isCandidate(defs[i]);
        return false;
    }
    bool handleTap(float x,float y,InvestigationManager& inv,GhostType actual){
        if(!open)return false;
        // Keep the selected answer inside the live candidate set after new evidence arrives.
        const GhostDefinition* currentDefs=getGhostDefinitions();
        if(!selectionIsCandidate(inv.getIdentification())) {
            for(int i=0;i<getGhostDefinitionCount();++i) if(inv.getIdentification().isCandidate(currentDefs[i])) { inv.getIdentification().select(currentDefs[i].type); break; }
        }
        if(closeButton().contains(x,y)){close();return true;}
        // The whole modal consumes input; tapping the dimmed background never leaks to gameplay.
        for(int i=0;i<5;++i) if(tabButton(i).contains(x,y)){page=static_cast<JournalPage>(i);return true;}
        if(page==JournalPage::Evidence){
            for(int i=0;i<static_cast<int>(EvidenceKind::Count);++i) if(evidenceButton(i).contains(x,y)){
                EvidenceKind k=static_cast<EvidenceKind>(i);const EvidenceRecord& r=inv.getIdentification().get(k);
                if(!r.automatic){EvidenceState next=r.state==EvidenceState::Unknown?EvidenceState::Confirmed:(r.state==EvidenceState::Confirmed?EvidenceState::RuledOut:EvidenceState::Unknown);inv.getIdentification().setManual(k,next);
                    for(int n=0;n<getGhostDefinitionCount();++n)if(inv.getIdentification().isCandidate(currentDefs[n])){inv.getIdentification().select(currentDefs[n].type);break;}
                }return true;
            }
        }
        if(page==JournalPage::Identify&&!inv.getIdentification().isSubmitted()){
            const GhostDefinition* defs=getGhostDefinitions();int visible=0;
            for(int i=0;i<getGhostDefinitionCount();++i){if(!inv.getIdentification().isCandidate(defs[i]))continue;if(candidateButton(visible).contains(x,y)){inv.getIdentification().select(defs[i].type);return true;}++visible;}
            if(submitButton().contains(x,y) && selectionIsCandidate(inv.getIdentification()))inv.getIdentification().submit(actual);
        }
        return true;
    }
};
}
