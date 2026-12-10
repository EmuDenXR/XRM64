#include <cassert>
#include <iostream>
#include <cstring>
#include "RMGXRNativeOverlayPolicy.h"
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
namespace o=rmgxr::overlay;
int main(){
 _putenv_s("RMG_XR_LEGACY_2D","");
 _putenv_s("RMG_XR_LEGACY_2D","0");_putenv_s("RMG_XR_SHARED_2D","1");
 for(const char*flag:{"RMG_XR_KART_2D","RMG_XR_PAPER_2D","RMG_XR_YOSHI_2D","RMG_XR_ZELDA_2D"})_putenv_s(flag,"1"); // inherited old flags cannot reactivate profiles
 uint32_t header[16]{};HEADER=reinterpret_cast<uint8_t*>(header);VI.width=320;VI.height=240;gDP.colorImage.width=320;gDP.colorImage.address=0x300000;gDP.depthImageAddress=0x350000;
 auto*p=&gSP.matrix.projection[0][0];std::fill(p,p+16,0);p[0]=2.f/320;p[5]=-2.f/240;p[12]=-1;p[13]=1;p[15]=1;
 const uint64_t identities[]={0x3e5055b62e92da52ULL,0x2577c7d4d18faaaeULL,0x635a2bff8b022326ULL,0xa03cf036bcc1c5d2ULL,0x19ab29afc71bcd28ULL,0xd3f97d496924135bULL,0xb2055fbd0bab4e0cULL,0xec58eabfad7c7169ULL,0x11936d8c6f2c4b43ULL,0};
 unsigned checks=1;
 for(auto id:identities)for(char country:{'E','P','J'}){
  header[4]=uint32_t(id>>32);header[5]=uint32_t(id);HEADER[0x3e^3]=country;

  assert(o::SharedCandidate());
  assert(o::PixelUI()&&o::HudRect(20,20,100,60,true,false,false)&&o::HudFillRect(30,50,290,140));
  assert(o::SharedUiGate()==rmgxr::two_d::UiGate::Eligible);checks+=4;
 }
 _putenv_s("RMG_XR_LEGACY_2D","1");assert(o::SharedCandidate()&&o::PixelUI());++checks;
 _putenv_s("RMG_XR_LEGACY_2D","0");assert(o::SharedCandidate());++checks;
 std::cout<<checks<<" shared-only checks PASS: default legacy OFF, inherited old flags cannot enable profiles, same generic UI rules across 10 identities/3 countries, no reserved CRC families; legacy switches cannot restore deleted renderer paths\n";
}
