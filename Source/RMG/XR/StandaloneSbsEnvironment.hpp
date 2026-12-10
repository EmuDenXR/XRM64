#pragma once
#include <QByteArray>
#include <QtGlobal>
#include <array>
namespace XR {
class StandaloneSbsEnvironment {
 static constexpr std::array<const char*,10> names{"RMG_XR_DIRECT_EYES","RMG_XR_NATIVE_CAMERA","RMG_XR_NATIVE_SBS_PROBE","RMG_XR_NATIVE_HUD","RMG_XR_SHARED_2D","RMG_XR_LEGACY_2D","RMG_XR_GENERIC_PROJECTION","RMG_XR_NATIVE_UNCLIPPED","RMG_XR_NATIVE_WORLD_ONLY","RMG_XR_NATIVE_BILLBOARDS"};
 std::array<QByteArray,names.size()> values{};std::array<bool,names.size()> present{};bool active=false;
public:
 void Begin(bool enabled){if(active||!enabled)return;for(unsigned i=0;i<names.size();++i){present[i]=qEnvironmentVariableIsSet(names[i]);values[i]=qgetenv(names[i]);qputenv(names[i],i==5?"0":"1");}active=true;}
 void End(){if(!active)return;for(unsigned i=0;i<names.size();++i)if(present[i])qputenv(names[i],values[i]);else qunsetenv(names[i]);active=false;}
};
}
