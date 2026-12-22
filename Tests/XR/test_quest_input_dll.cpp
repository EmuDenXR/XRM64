// Real RMG-Core + RMG-Input DLL bridge, no ROM/runtime/config initialization.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "../../Source/RMG-Core/XRInput.hpp"
#include "../../Source/RMG-Core/m64p/api/m64p_plugin.h"
#include <cassert>
#include <iostream>
int wmain(int argc,wchar_t**argv){
 assert(argc==2);auto module=LoadLibraryW(argv[1]);if(!module){std::cerr<<"Input DLL load failed "<<GetLastError()<<'\n';return 1;}
 auto getKeys=reinterpret_cast<ptr_GetKeys>(GetProcAddress(module,"GetKeys"));assert(getKeys);
 CoreXRInputSetEnabled(true);CoreXRInputPublish({true,0x10a0,-40,70});BUTTONS keys{};getKeys(0,&keys);
 assert(keys.A_BUTTON&&keys.START_BUTTON==0&&keys.Z_TRIG&&keys.R_TRIG&&keys.X_AXIS==-40&&keys.Y_AXIS==70);
 for(int port=1;port<4;++port){keys.Value=0xffffffffU;getKeys(port,&keys);assert(keys.Value==0);}
 // Tabletop turns should rotate the stick exactly once without losing buttons.
 CoreXRInputSetCameraBasis(true,0,-1,1,0);
 CoreXRInputPublish({true,0x80,60,0});getKeys(0,&keys);
 assert(keys.A_BUTTON&&keys.X_AXIS==0&&keys.Y_AXIS==60);
 CoreXRInputSetCameraBasis(false,1,0,0,1);getKeys(0,&keys);
 assert(keys.A_BUTTON&&keys.X_AXIS==60&&keys.Y_AXIS==0);
 CoreXRInputClear();keys.Value=0xffffffffU;getKeys(0,&keys);assert(keys.Value==0);
 CoreXRInputPublish({true,128,85,0});CoreXRInputSetEnabled(false);getKeys(0,&keys);assert(keys.Value==0);
 CoreXRInputSetEnabled(true);getKeys(0,&keys);assert(keys.Value==0);
 getKeys(-1,&keys);getKeys(4,&keys);getKeys(0,nullptr);CoreXRInputClear();FreeLibrary(module);
 std::cout<<"Real DLL input PASS: host bridge snapshot consumed by actual RMG-Input GetKeys, player1 only, N64 bits/signed axes, Tabletop turn/reset, clear/disable/re-enable neutral, bounds/null guard. Unplugged-input branch; no emulation or hardware test.\n";
 return 0;
}
