#include <atomic>
#include "m64p_plugin.h"
#include "m64p_frontend.h"
static std::atomic<unsigned> keys{0};
extern "C" {
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle, void*, ptr_DebugCallback) { return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown() { keys=0; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type* t,int* v,int* api,const char** n,int* c) {
 if(t)*t=M64PLUGIN_INPUT; if(v)*v=0x010000; if(api)*api=0x020100; if(n)*n="XRMG64 Quest Touch"; if(c)*c=0; return M64ERR_SUCCESS;
}
EXPORT void QuestSetButtons(unsigned value) {keys.store(value,std::memory_order_relaxed);}
EXPORT void CALL InitiateControllers(CONTROL_INFO info) {for(int i=0;i<4;++i){info.Controls[i].Present=i==0;info.Controls[i].RawData=0;info.Controls[i].Plugin=PLUGIN_MEMPAK;info.Controls[i].Type=CONT_TYPE_STANDARD;}}
EXPORT void CALL GetKeys(int c,BUTTONS* out){out->Value=c==0?keys.load(std::memory_order_relaxed):0;}
EXPORT int CALL RomOpen(){return 1;}
EXPORT void CALL RomClosed(){keys=0;}
EXPORT void CALL ControllerCommand(int,unsigned char*){}
EXPORT void CALL ReadController(int,unsigned char*){}
EXPORT void CALL SDL_KeyDown(int,int){}
EXPORT void CALL SDL_KeyUp(int,int){}
}
