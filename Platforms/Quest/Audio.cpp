#include <aaudio/AAudio.h>
#include <atomic>
#include <algorithm>
#include "m64p_plugin.h"
#include "m64p_frontend.h"
static AUDIO_INFO info{};
static AAudioStream* stream=nullptr;
static constexpr unsigned capacity=32768;
static int16_t ring[capacity*2];
static std::atomic<unsigned> rd{0},wr{0};
static int rate=32000,volume=100;
static aaudio_data_callback_result_t data(AAudioStream*,void*,void* buffer,int32_t frames){
 auto* dst=static_cast<int16_t*>(buffer); unsigned r=rd.load(),w=wr.load(std::memory_order_acquire);
 for(int i=0;i<frames;++i){bool valid=r!=w;for(int c=0;c<2;++c)dst[i*2+c]=valid?ring[(r%capacity)*2+c]:0;if(valid)++r;}
 rd.store(r,std::memory_order_release);return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void closeStream(){if(stream){AAudioStream_requestStop(stream);AAudioStream_close(stream);stream=nullptr;}rd=0;wr=0;}
static void openStream(){
 closeStream();AAudioStreamBuilder* b=nullptr;if(AAudio_createStreamBuilder(&b)!=AAUDIO_OK)return;
 AAudioStreamBuilder_setDirection(b,AAUDIO_DIRECTION_OUTPUT);AAudioStreamBuilder_setChannelCount(b,2);
 AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_I16);AAudioStreamBuilder_setSampleRate(b,rate);
 AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
 AAudioStreamBuilder_setDataCallback(b,data,nullptr);
 if(AAudioStreamBuilder_openStream(b,&stream)==AAUDIO_OK)AAudioStream_requestStart(stream);
 AAudioStreamBuilder_delete(b);
}
extern "C" {
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle,void*,ptr_DebugCallback){return M64ERR_SUCCESS;}
EXPORT m64p_error CALL PluginShutdown(){closeStream();return M64ERR_SUCCESS;}
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type*t,int*v,int*a,const char**n,int*c){if(t)*t=M64PLUGIN_AUDIO;if(v)*v=0x010000;if(a)*a=0x020000;if(n)*n="XRMG64 Quest AAudio";if(c)*c=0;return M64ERR_SUCCESS;}
EXPORT int CALL InitiateAudio(AUDIO_INFO i){info=i;return 1;}
EXPORT int CALL RomOpen(){openStream();return 1;}
EXPORT void CALL RomClosed(){closeStream();}
EXPORT void CALL AiDacrateChanged(int system){int clocks[]={48681812,49656530,48628316};int next=clocks[std::clamp(system,0,2)]/(*info.AI_DACRATE_REG+1);if(next>=8000&&next<=96000&&next!=rate){rate=next;openStream();}}
EXPORT void CALL AiLenChanged(){
 unsigned addr=*info.AI_DRAM_ADDR_REG&0x00fffff8,len=*info.AI_LEN_REG&0x3fff8;
 if(addr+len>0x800000)return;
 auto* src=reinterpret_cast<int16_t*>(info.RDRAM+addr);unsigned w=wr.load(),r=rd.load(std::memory_order_acquire);
 for(unsigned i=0;i<len/4&&w-r<capacity;++i,++w){ring[(w%capacity)*2]=src[i*2+1]*volume/100;ring[(w%capacity)*2+1]=src[i*2]*volume/100;}
 wr.store(w,std::memory_order_release);
}
EXPORT void CALL ProcessAList(){}
EXPORT void CALL SetSpeedFactor(int){}
EXPORT void CALL VolumeUp(){volume=std::min(volume+5,100);}
EXPORT void CALL VolumeDown(){volume=std::max(volume-5,0);}
EXPORT int CALL VolumeGetLevel(){return volume;}
EXPORT void CALL VolumeSetLevel(int v){volume=std::clamp(v,0,100);}
EXPORT void CALL VolumeMute(){volume=0;}
EXPORT const char* CALL VolumeGetString(){return "Quest audio";}
}
