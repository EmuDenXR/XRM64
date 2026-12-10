#include "RMGXRNativeOverlayPolicy.h"
#include <cassert>
#include <iostream>
gSPInfo gSP{};gDPInfo gDP{};VIInfo VI;u8*HEADER=nullptr;u8*RDRAM=nullptr;u32 RDRAMSize=0;
struct Buffer{unsigned m_startAddress=3578496,m_width=640,m_height=480;bool m_isMainBuffer=true,m_isDepthBuffer=false;rmgxr::cpu_canvas::Surface m_rmgxrCpuCanvas;};
struct Rect{bool texrect=true,rmgxrCopyPass=false,rmgxrCpuPresentation=false,rmgxrHud=true;SPVertex*vertices;unsigned verticesCount=4;bool rmgxrSampledPanelUi=false;};
struct Item{bool fill;unsigned long long mode;float r[4];};
constexpr Item capture[]={
 {0,0x802c0f00504240ULL,{80.0f,326.0f,88.0f,334.0f}},
 {0,0x802c0f00504240ULL,{80.0f,412.0f,88.0f,420.0f}},
 {0,0x802c0f00504240ULL,{543.0f,412.0f,551.0f,420.0f}},
 {0,0x802c0f00504240ULL,{543.0f,326.0f,551.0f,334.0f}},
 {0,0x802c0f00504240ULL,{88.0f,326.0f,543.0f,334.0f}},
 {0,0x802c0f00504240ULL,{88.0f,412.0f,543.0f,420.0f}},
 {0,0x802c0f00504240ULL,{80.0f,334.0f,88.0f,412.0f}},
 {0,0x802c0f00504240ULL,{543.0f,334.0f,551.0f,412.0f}},
 {1,0xb02c0f00000000ULL,{85.0f,331.0f,546.0f,415.0f}},
 {0,0xa02c0f00000001ULL,{87.0f,337.0f,113.0f,363.0f}},
 {0,0xa02c0f00000001ULL,{241.0f,337.0f,267.0f,363.0f}},
 {0,0xa02c0f00000001ULL,{395.0f,337.0f,421.0f,363.0f}},
 {0,0xa02c0f00000001ULL,{87.0f,379.0f,113.0f,405.0f}},
 {0,0xa02c0f00000001ULL,{241.0f,379.0f,267.0f,405.0f}},
 {0,0xa02c0f00000001ULL,{395.0f,379.0f,421.0f,405.0f}},
 {0,0x802c0f00504241ULL,{115.0f,332.0f,155.0f,372.0f}},
 {0,0x802c0f00504241ULL,{269.0f,332.0f,309.0f,372.0f}},
 {0,0x802c0f00504241ULL,{423.0f,332.0f,463.0f,372.0f}},
 {0,0x802c0f00504241ULL,{115.0f,374.0f,155.0f,414.0f}},
 {0,0x802c0f00504241ULL,{269.0f,374.0f,309.0f,414.0f}},
 {0,0x802c0f00504241ULL,{423.0f,374.0f,463.0f,414.0f}},
 {0,0x802c0f00504240ULL,{155.0f,334.0f,165.0f,350.0f}},
 {0,0x802c0f00504240ULL,{163.0f,334.0f,173.0f,350.0f}},
 {0,0x802c0f00504240ULL,{171.0f,334.0f,181.0f,350.0f}},
 {0,0x802c0f00504240ULL,{179.0f,334.0f,189.0f,350.0f}},
 {0,0x802c0f00504240ULL,{187.0f,334.0f,197.0f,350.0f}},
 {0,0x802c0f00504240ULL,{195.0f,334.0f,205.0f,350.0f}},
 {0,0x802c0f00504240ULL,{203.0f,334.0f,213.0f,350.0f}},
 {0,0x802c0f00504240ULL,{211.0f,334.0f,221.0f,350.0f}},
 {0,0x802c0f00504240ULL,{219.0f,334.0f,229.0f,350.0f}},
 {0,0x802c0f00504240ULL,{155.0f,354.0f,165.0f,370.0f}},
 {0,0x802c0f00504240ULL,{163.0f,354.0f,173.0f,370.0f}},
 {0,0x802c0f00504240ULL,{171.0f,354.0f,181.0f,370.0f}},
 {0,0x802c0f00504240ULL,{309.0f,334.0f,319.0f,350.0f}},
 {0,0x802c0f00504240ULL,{317.0f,334.0f,327.0f,350.0f}},
 {0,0x802c0f00504240ULL,{325.0f,334.0f,335.0f,350.0f}},
 {0,0x802c0f00504240ULL,{333.0f,334.0f,343.0f,350.0f}},
 {0,0x802c0f00504240ULL,{341.0f,334.0f,351.0f,350.0f}},
 {0,0x802c0f00504240ULL,{349.0f,334.0f,359.0f,350.0f}},
 {0,0x802c0f00504240ULL,{357.0f,334.0f,367.0f,350.0f}},
 {0,0x802c0f00504240ULL,{365.0f,334.0f,375.0f,350.0f}},
 {0,0x802c0f00504240ULL,{373.0f,334.0f,383.0f,350.0f}},
 {0,0x802c0f00504240ULL,{309.0f,354.0f,319.0f,370.0f}},
 {0,0x802c0f00504240ULL,{317.0f,354.0f,327.0f,370.0f}},
 {0,0x802c0f00504240ULL,{325.0f,354.0f,335.0f,370.0f}},
 {0,0x802c0f00504240ULL,{463.0f,334.0f,473.0f,350.0f}},
 {0,0x802c0f00504240ULL,{471.0f,334.0f,481.0f,350.0f}},
 {0,0x802c0f00504240ULL,{479.0f,334.0f,489.0f,350.0f}},
 {0,0x802c0f00504240ULL,{487.0f,334.0f,497.0f,350.0f}},
 {0,0x802c0f00504240ULL,{495.0f,334.0f,505.0f,350.0f}},
 {0,0x802c0f00504240ULL,{503.0f,334.0f,513.0f,350.0f}},
 {0,0x802c0f00504240ULL,{463.0f,354.0f,473.0f,370.0f}},
 {0,0x802c0f00504240ULL,{471.0f,354.0f,481.0f,370.0f}},
 {0,0x802c0f00504240ULL,{479.0f,354.0f,489.0f,370.0f}},
 {0,0x802c0f00504240ULL,{155.0f,376.0f,165.0f,392.0f}},
 {0,0x802c0f00504240ULL,{163.0f,376.0f,173.0f,392.0f}},
 {0,0x802c0f00504240ULL,{171.0f,376.0f,181.0f,392.0f}},
 {0,0x802c0f00504240ULL,{179.0f,376.0f,189.0f,392.0f}},
 {0,0x802c0f00504240ULL,{187.0f,376.0f,197.0f,392.0f}},
 {0,0x802c0f00504240ULL,{195.0f,376.0f,205.0f,392.0f}},
 {0,0x802c0f00504240ULL,{203.0f,376.0f,213.0f,392.0f}},
 {0,0x802c0f00504240ULL,{211.0f,376.0f,221.0f,392.0f}},
 {0,0x802c0f00504240ULL,{219.0f,376.0f,229.0f,392.0f}},
 {0,0x802c0f00504240ULL,{227.0f,376.0f,237.0f,392.0f}},
 {0,0x802c0f00504240ULL,{155.0f,396.0f,165.0f,412.0f}},
 {0,0x802c0f00504240ULL,{163.0f,396.0f,173.0f,412.0f}},
 {0,0x802c0f00504240ULL,{171.0f,396.0f,181.0f,412.0f}},
 {0,0x802c0f00504240ULL,{309.0f,376.0f,319.0f,392.0f}},
 {0,0x802c0f00504240ULL,{317.0f,376.0f,327.0f,392.0f}},
 {0,0x802c0f00504240ULL,{325.0f,376.0f,335.0f,392.0f}},
 {0,0x802c0f00504240ULL,{333.0f,376.0f,343.0f,392.0f}},
 {0,0x802c0f00504240ULL,{341.0f,376.0f,351.0f,392.0f}},
 {0,0x802c0f00504240ULL,{349.0f,376.0f,359.0f,392.0f}},
 {0,0x802c0f00504240ULL,{357.0f,376.0f,367.0f,392.0f}},
 {0,0x802c0f00504240ULL,{309.0f,396.0f,319.0f,412.0f}},
 {0,0x802c0f00504240ULL,{317.0f,396.0f,327.0f,412.0f}},
 {0,0x802c0f00504240ULL,{325.0f,396.0f,335.0f,412.0f}},
 {0,0x802c0f00504240ULL,{463.0f,376.0f,473.0f,392.0f}},
 {0,0x802c0f00504240ULL,{471.0f,376.0f,481.0f,392.0f}},
 {0,0x802c0f00504240ULL,{479.0f,376.0f,489.0f,392.0f}},
 {0,0x802c0f00504240ULL,{487.0f,376.0f,497.0f,392.0f}},
 {0,0x802c0f00504240ULL,{495.0f,376.0f,505.0f,392.0f}},
 {0,0x802c0f00504240ULL,{503.0f,376.0f,513.0f,392.0f}},
 {0,0x802c0f00504240ULL,{511.0f,376.0f,521.0f,392.0f}},
 {0,0x802c0f00504240ULL,{463.0f,396.0f,473.0f,412.0f}},
 {0,0x802c0f00504240ULL,{471.0f,396.0f,481.0f,412.0f}},
 {0,0x802c0f00504240ULL,{479.0f,396.0f,489.0f,412.0f}},
 {0,0x802c0f00504240ULL,{80.0f,240.0f,88.0f,248.0f}},
 {0,0x802c0f00504240ULL,{80.0f,315.0f,88.0f,323.0f}},
 {0,0x802c0f00504240ULL,{423.0f,315.0f,431.0f,323.0f}},
 {0,0x802c0f00504240ULL,{423.0f,240.0f,431.0f,248.0f}},
 {0,0x802c0f00504240ULL,{88.0f,240.0f,423.0f,248.0f}},
 {0,0x802c0f00504240ULL,{88.0f,315.0f,423.0f,323.0f}},
 {0,0x802c0f00504240ULL,{80.0f,248.0f,88.0f,315.0f}},
 {0,0x802c0f00504240ULL,{423.0f,248.0f,431.0f,315.0f}},
 {1,0xb02c0f00000000ULL,{85.0f,245.0f,426.0f,318.0f}},
 {0,0x902c0f0c184240ULL,{193.0f,265.0f,211.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{209.0f,265.0f,219.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{217.0f,265.0f,227.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{225.0f,265.0f,235.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{233.0f,265.0f,249.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{247.0f,265.0f,263.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{261.0f,265.0f,277.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{275.0f,265.0f,291.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{289.0f,265.0f,305.0f,297.0f}},
 {0,0x902c0f0c184240ULL,{303.0f,265.0f,317.0f,297.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,63.0f,77.0f,75.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,75.0f,77.0f,98.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,98.0f,77.0f,121.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,121.0f,77.0f,144.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,144.0f,77.0f,167.0f}},
 {0,0xa02c0f00000001ULL,{37.0f,167.0f,77.0f,213.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,33.0f,81.0f,59.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,112.0f,77.0f,132.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,89.0f,77.0f,109.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,66.0f,77.0f,86.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,241.0f,85.0f,285.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,285.0f,77.0f,308.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,308.0f,77.0f,331.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,331.0f,77.0f,354.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,354.0f,77.0f,377.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,377.0f,77.0f,391.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,393.0f,81.0f,419.0f}},
 {0,0xa02c0f00000001ULL,{51.0f,253.0f,75.0f,273.0f}},
 {0,0xa02c0f00000001ULL,{51.0f,276.0f,75.0f,296.0f}},
 {0,0xa02c0f00000001ULL,{51.0f,299.0f,75.0f,319.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,322.0f,77.0f,342.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,345.0f,77.0f,365.0f}},
 {0,0xa02c0f00000001ULL,{45.0f,368.0f,77.0f,388.0f}},
 {0,0x802c0f00504240ULL,{552.0f,32.0f,560.0f,40.0f}},
 {0,0x802c0f00504240ULL,{552.0f,414.0f,560.0f,422.0f}},
 {0,0x802c0f00504240ULL,{590.0f,414.0f,598.0f,422.0f}},
 {0,0x802c0f00504240ULL,{590.0f,32.0f,598.0f,40.0f}},
 {0,0x802c0f00504240ULL,{560.0f,32.0f,590.0f,40.0f}},
 {0,0x802c0f00504240ULL,{560.0f,414.0f,590.0f,422.0f}},
 {0,0x802c0f00504240ULL,{552.0f,40.0f,560.0f,414.0f}},
 {0,0x802c0f00504240ULL,{590.0f,40.0f,598.0f,414.0f}},
 {0,0x802c0f00504240ULL,{570.0f,44.0f,578.0f,68.0f}},
 {0,0x802c0f00504240ULL,{567.0f,68.0f,580.0f,92.0f}},
 {0,0x802c0f00504240ULL,{567.0f,92.0f,580.0f,116.0f}},
 {0,0x802c0f00504240ULL,{567.0f,116.0f,580.0f,140.0f}},
 {0,0x802c0f00504240ULL,{567.0f,140.0f,580.0f,164.0f}},
 {0,0x802c0f00504240ULL,{570.0f,164.0f,578.0f,188.0f}},
 {0,0x802c0f00504240ULL,{567.0f,188.0f,580.0f,212.0f}},
 {0,0x802c0f00504240ULL,{567.0f,212.0f,580.0f,236.0f}},
 {0,0x802c0f00504240ULL,{570.0f,236.0f,578.0f,260.0f}},
 {0,0x802c0f00504240ULL,{567.0f,260.0f,580.0f,284.0f}},
 {0,0x802c0f00504240ULL,{567.0f,284.0f,580.0f,308.0f}},
 {0,0x802c0f00504240ULL,{567.0f,308.0f,580.0f,332.0f}},
 {0,0x802c0f00504240ULL,{570.0f,332.0f,578.0f,356.0f}},
 {0,0x802c0f00504240ULL,{567.0f,356.0f,580.0f,380.0f}},
 {0,0x802c0f00504240ULL,{567.0f,380.0f,580.0f,404.0f}},
 {0,0x802c0f00504240ULL,{567.0f,404.0f,580.0f,428.0f}}
};
int main(){namespace o=rmgxr::overlay;_putenv_s("RMG_XR_SHARED_2D","1");
 VI.width=gDP.colorImage.width=640;VI.height=480;gDP.colorImage.address=3578496;gDP.depthImageAddress=2537344;gDP.colorImage.size=G_IM_SIZ_16b;
 float*l=&gSP.matrix.projection[0][0];l[0]=.00624084473f;l[5]=.00833129883f;l[10]=-.5f;l[12]=l[13]=-1;l[15]=1;
 gDP.scissor.ulx=gDP.scissor.uly=0;gDP.scissor.lrx=640;gDP.scissor.lry=480;gDP.rectColor.a=1;
 // Uniform repeated 16-bit green; capturecontains actual RGBA alpha1 but not raw fillword.
 gDP.fillColor.color=0x03410341;
 Buffer b;b.m_rmgxrCpuCanvas.Upload(640,480,true,false,false);b.m_rmgxrCpuCanvas.Invalidate(rmgxr::cpu_canvas::Cause::Triangles);
 SPVertex v[4]{};Rect p{true,false,false,true,v};
 auto draw=[&](bool fill,const float*r){p.texrect=!fill;p.rmgxrHud=!fill;for(unsigned i=0;i<4;++i){v[i].x=(i&1)?r[2]:r[0];v[i].y=(i&2)?r[3]:r[1];}o::ObserveRetainedMenuUi(p,false);};
 auto replay=[&](bool panels){o::gSharedPhase.Reset();for(const auto&i:capture){if(i.fill&&!panels)continue;gDP.otherMode._u64=i.mode;draw(i.fill,i.r);}};
 o::gRetainedMenu.Reset();for(unsigned i=0;i<6;++i){replay(false);auto&e=o::gSharedPhase.retainedMenuUi;assert(e.draws==151&&e.cells.count()==29&&!e.panel&&!e.Dense()&&!o::FinishRetainedMenu(&b,true));}
 for(unsigned i=0;i<4;++i){replay(true);auto&e=o::gSharedPhase.retainedMenuUi;assert(e.draws==153&&e.fills==2&&e.cells.count()==50&&e.panel&&e.Dense());assert(o::FinishRetainedMenu(&b,true)==(i==3));}
 const float panel[]{85,331,546,415},glyph[]{85,200,95,216},full[]{0,0,640,480};
 o::gSharedPhase.Reset();gDP.otherMode._u64=0xb02c0f00000000ULL;draw(true,panel);assert(o::gSharedPhase.retainedMenuUi.fills==1&&o::FinishRetainedMenu(&b,true)); // cached fill-only edit
 o::gRetainedMenu.Reset();o::gSharedPhase.Reset();draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.draws); // no explicit/prior UI proof
 auto seed=[&]{o::gSharedPhase.Reset();gDP.otherMode._u64=0x802c0f00504240ULL;draw(false,glyph);assert(o::gSharedPhase.retainedMenuUi.draws==1);gDP.otherMode._u64=0xb02c0f00000000ULL;};
 seed();draw(true,full);assert(!o::gSharedPhase.retainedMenuUi.fills);
 seed();gDP.fillColor.color=0x03410000;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);gDP.fillColor.color=0x03410341;
 seed();gDP.rectColor.a=0;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);gDP.rectColor.a=1;
 seed();gDP.otherMode.depthCompare=1;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);gDP.otherMode.depthCompare=0;
 seed();gDP.colorImage.address=gDP.depthImageAddress;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);gDP.colorImage.address=3578496;
 seed();o::gSharedPhase.world=true;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);
 seed();o::gSharedPhase.geometry=true;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);
 seed();draw(true,glyph);assert(!o::gSharedPhase.retainedMenuUi.fills);
 seed();l[11]=-1;draw(true,panel);assert(!o::gSharedPhase.retainedMenuUi.fills);l[11]=0;
 std::cout<<"Solid panel menu PASS:151capturedUIrects alone29cells fail;plus2capturedFILLpanels153draws50cells admitafter4;cachedfill-onlyhold;fullclear/pattern/alpha/depth/noUI/world/geometry/small/perspective negatives\n";
}
