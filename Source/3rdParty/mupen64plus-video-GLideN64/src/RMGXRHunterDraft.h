#pragma once
#include "RMGXRHunterProfile.h"
namespace rmgxr::hunter_profile {
constexpr unsigned DraftCommand=23;
template<class Queue,class Command>void QueueLatest(Queue&queue,Command command){
 for(auto i=queue.begin();i!=queue.end();)if(i->command==DraftCommand&&i->expectedGame==command.expectedGame)i=queue.erase(i);else ++i;
 queue.push_back(std::move(command));
}
inline bool ParseDraft(const std::string&expected,const std::string&active,const std::string&csv,Profile&out,std::string&error){
 if(expected!=active){error="Preview ignored: the running game changed.";return false;}
 std::istringstream input(csv);return Read(input,out,error);
}
}
