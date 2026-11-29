#pragma once
#include <vector>
#include <string>
#include <cstdio>
#include <algorithm>

namespace paranormal {
struct InvestigationLogEntry { float timeSeconds=0.0f; std::string category; std::string message; };
class InvestigationLog {
    std::vector<InvestigationLogEntry> entries;
    static constexpr size_t kMaxEntries=48;
public:
    void reset(){entries.clear();}
    void add(float time,const char* category,const char* message){
        if(entries.size()>=kMaxEntries) entries.erase(entries.begin());
        entries.push_back({time,category?category:"NOTE",message?message:""});
    }
    const std::vector<InvestigationLogEntry>& getEntries() const{return entries;}
};
inline void formatInvestigationTime(float seconds,char* out,size_t n){
    int s=static_cast<int>(seconds); std::snprintf(out,n,"%02d:%02d",s/60,s%60);
}
}
