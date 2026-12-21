#pragma once
#include "RMGXRHunterAPI.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <locale>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
namespace rmgxr::hunter_profile {
// Profile files are keyed by the internal ROM title, not its library name.
// The renderer strips right padding before handing us the title. Cached ROM
// headers may still include it. An empty result cannot identify a game.
inline std::string ProfileStem(const char* text, std::size_t length)
{
    if (!text) return {};
    const auto end = std::find(text, text + length, '\0');
    length = static_cast<std::size_t>(end - text);
    while (length && text[length - 1] == ' ') --length;
    std::string output;
    for (std::size_t i = 0; i < length; ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_')
            output.push_back(static_cast<char>(c));
        else if ((c == ' ' || c == '.') && (output.empty() || output.back() != '_'))
            output.push_back('_');
    }
    return output;
}

struct Rule {
    std::uint32_t scope=0,mode=0;std::uint64_t key=0;
    float distance=1.5f,scale=1,offsetX=0,offsetY=0,opacity=1;
    bool enabled=true;std::string label;
};
struct Profile {bool enabled=false;std::vector<Rule> rules;};
inline bool ActiveSkip(const Rule&r,bool profileEnabled,bool previewEnabled){return r.enabled&&r.mode==RMGXR_HUNTER_RENDER_SKIP&&(profileEnabled||previewEnabled);}

template<class Lookup>const Rule* Resolve(std::uint64_t element,std::uint64_t pipeline,std::uint64_t material,Lookup lookup,unsigned*scopeOut=nullptr,std::uint64_t*keyOut=nullptr){
    const std::pair<unsigned,std::uint64_t>keys[]={{RMGXR_HUNTER_SCOPE_ELEMENT,element},{RMGXR_HUNTER_SCOPE_MATERIAL,material},{RMGXR_HUNTER_SCOPE_PIPELINE,pipeline}};
    for(const auto&key:keys)if(const auto*rule=lookup(key.first,key.second))if(rule->enabled){if(scopeOut)*scopeOut=key.first;if(keyOut)*keyOut=key.second;return rule;}
    return nullptr;
}
inline bool Valid(const Rule&r){
    return r.scope<=2&&r.key!=0&&r.mode<=10&&std::isfinite(r.distance)&&r.distance>=.05f&&r.distance<=100&&
        std::isfinite(r.scale)&&r.scale>=.01f&&r.scale<=10&&std::isfinite(r.offsetX)&&std::abs(r.offsetX)<=2&&
        std::isfinite(r.offsetY)&&std::abs(r.offsetY)<=2&&std::isfinite(r.opacity)&&r.opacity>=0&&r.opacity<=1&&
        r.label.size()<=256&&r.label.find_first_of("\r\n")==std::string::npos;
}
inline bool Fields(const std::string&line,std::vector<std::string>&out){
    out.clear();std::string field;bool quoted=false,closed=false;
    for(size_t i=0;i<line.size();++i){char c=line[i];
        if(quoted){if(c=='"'){if(i+1<line.size()&&line[i+1]=='"'){field+='"';++i;}else{quoted=false;closed=true;}}else field+=c;}
        else if(c==','){out.push_back(field);field.clear();closed=false;}
        else if(c=='"'){if(!field.empty()||closed)return false;quoted=true;}
        else {if(closed)return false;field+=c;}
    }
    if(quoted)return false;out.push_back(field);return true;
}
inline bool Number(const std::string&s,unsigned long long&v,int base=10){
    if(s.empty()||s[0]=='-'||s[0]=='+'||s.find_first_of(" \t\r\n")!=std::string::npos)return false;
    try{size_t end=0;v=std::stoull(s,&end,base);return end==s.size();}catch(...){return false;}
}
inline bool Real(const std::string&s,float&v){
    std::istringstream in(s);in.imbue(std::locale::classic());in>>std::noskipws>>v;return in&&in.peek()==std::char_traits<char>::eof()&&std::isfinite(v);
}
// Parse transactionally: malformed input never replaces the caller's profile.
inline bool Read(std::istream&in,Profile&out,std::string&error){
    Profile parsed;std::string line;unsigned lineNumber=0;bool header=false;std::set<std::pair<unsigned,std::uint64_t>>keys;
    while(std::getline(in,line)){
        ++lineNumber;if(line.size()>4096){error="Profile line too long";return false;}
        if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty())continue;
        if(!header&&line.rfind("# rmgxr-hunter-profile enabled=",0)==0){
            const auto flag=line.substr(31);if(flag!="0"&&flag!="1"){error="Invalid profile enable flag";return false;}parsed.enabled=flag=="1";continue;
        }
        std::vector<std::string>f;if(!Fields(line,f)){error="Invalid CSV quoting at line "+std::to_string(lineNumber);return false;}
        if(!header){if(f.size()<9||f[0]!="schema"||f[1]!="scope"||f[2]!="key"){error="Unrecognized Hunter profile header";return false;}header=true;continue;}
        if(f.size()!=9&&f.size()!=11){error="Invalid rule columns at line "+std::to_string(lineNumber);return false;}
        Rule r;unsigned long long scope=0,mode=0,key=0;
        if(!Number(f[1],scope)||scope>2||!Number(f[2],key,16)||!Number(f[3],mode)||mode>10||
            !Real(f[4],r.distance)||!Real(f[5],r.scale)||!Real(f[6],r.offsetX)||!Real(f[7],r.offsetY)||!Real(f[8],r.opacity)){
            error="Invalid numeric rule at line "+std::to_string(lineNumber);return false;
        }
        r.scope=unsigned(scope);r.key=key;r.mode=unsigned(mode);
        if(f.size()==11){if(f[9]!="0"&&f[9]!="1"){error="Invalid rule enable flag";return false;}r.enabled=f[9]=="1";r.label=f[10];}
        // Preserve legacy staged modes, but never silently arm an old mirror.
        if(r.mode==RMGXR_HUNTER_RENDER_HEADLOCKED_HUD&&f[0]!="0.7A.7"&&f[0]!="1.06A")r.enabled=false;
        if(!Valid(r)||!keys.insert({r.scope,r.key}).second||parsed.rules.size()>=4096){error="Invalid, duplicate or excessive rule at line "+std::to_string(lineNumber);return false;}
        parsed.rules.push_back(std::move(r));
    }
    if(!in.eof()||!header){error="Incomplete profile";return false;}out=std::move(parsed);error.clear();return true;
}
inline std::string Quote(const std::string&s){std::string out="\"";for(char c:s){out+=c;if(c=='"')out+=c;}return out+'"';}
inline bool Write(std::ostream&out,const Profile&p){
    if(p.rules.size()>4096)return false;std::set<std::pair<unsigned,std::uint64_t>>keys;
    for(const auto&r:p.rules)if(!Valid(r)||!keys.insert({r.scope,r.key}).second)return false;
    out.imbue(std::locale::classic());out<<"# rmgxr-hunter-profile enabled="<<(p.enabled?1:0)<<"\n";
    out<<"schema,scope,key,mode,distance,scale,offset_x,offset_y,opacity,enabled,label\n";
    for(const auto&r:p.rules)out<<"1.06B,"<<r.scope<<','<<std::hex<<std::setw(16)<<std::setfill('0')<<r.key<<std::dec<<','<<r.mode<<','<<std::setprecision(9)<<r.distance<<','<<r.scale<<','<<r.offsetX<<','<<r.offsetY<<','<<r.opacity<<','<<(r.enabled?1:0)<<','<<Quote(r.label)<<'\n';
    return bool(out);
}
} // namespace rmgxr::hunter_profile
