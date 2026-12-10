// Included by RSP.cpp after the ordinary renderer headers.
// Admission is scoped to one synchronous task and never changes guest bytes.
static unsigned banjoGroups=0,banjoCalls=0,banjoCommands=0;
static double banjoMicros=0;
static void BanjoRefused(const char*reason){
 rmgxr::banjo_map::current.valid=false;static unsigned count=0;static const char*last=nullptr;
 ++count;if(count<=12||count%300==0||last!=reason)std::printf("BANJO_MAP_REFUSED %s count=%u\n",reason,count);last=reason;
}
static bool BanjoFlow(unsigned pc,unsigned depth,unsigned&budget,const rmgxr::banjo_map::Plan&p,unsigned&lowMode,unsigned&geometry){
 if(depth>4)return false;
 for(;;){
  if(!budget--||(pc&7)||pc+8>p.bytes)return false;
  const bool material=pc>=gSP.segment[3]&&pc+8<=gSP.segment[3]+0x30;
  if(!material&&(pc<p.base||pc+8>p.base+6791*8))return false;
  const unsigned a=p.w(pc),b=p.w(pc+4),op=a>>24;
  if(material){if(op==0xb8)return a==0xb8000000;if(a!=0xb900031d)return false;lowMode=(lowMode&7U)|(b&~7U);}
  else switch(op){
   case 0xb8:return a==0xb8000000;
   case 6:{if(a!=0x06000000||(b>>24)!=3||(b&0xffffff)>0x20)return false;const unsigned target=gSP.segment[3]+(b&0xffffff);if(!BanjoFlow(target,depth+1,budget,p,lowMode,geometry))return false;break;}
   case 4:{const unsigned address=gSP.segment[(b>>24)&15]+(b&0xffffff),n=(a>>10)&63,v=(a>>17)&127;if((b>>24)!=1||!n||v+n>64||address<p.model+0x382e8||address+n*16>p.model+0x382e8+4568*16)return false;break;}
   case 0xfd:{const unsigned address=gSP.segment[(b>>24)&15]+(b&0xffffff);if((b>>24)!=2||address<p.model+0x510||address+8>p.model+0x2ae90||frameBufferList().findBuffer(address))return false;break;}
   case 0xb6:geometry&=~b;break;
   case 0xb7:geometry|=b;break;
   case 0xb1:case 0xbf:if((lowMode&0x34U)!=0x30U||!(geometry&G_ZBUFFER))return false;break;
   case 0xbb:case 0xba:case 0xf5:case 0xf0:case 0xf3:case 0xf2:case 0xe7:case 0xe6:case 0xfc:break;
   default:return false;
  }
  pc+=8;
 }
}
static void BanjoPrepare(){
 rmgxr::banjo_map::current={};rmgxr::banjo_map::extra=false;
 banjoGroups=banjoCalls=banjoCommands=0;banjoMicros=0;
 const bool requested=rmgxr::banjo_map::VisibilityRequested("RMG_XR_BANJO_STATIC_MAP");
 if(!requested||std::strcmp(RSP.romname,"Banjo-Kazooie")||GBI.getMicrocodeType()!=F3DEX)return;
 auto&p=rmgxr::banjo_map::current;
 const bool accepted=p.Prepare(RDRAM,RDRAMSize+1,*(u32*)(DMEM+0xff0)&0x1fffffff,*(u32*)(DMEM+0xff4));
 static unsigned notes=0;if(notes++<8)std::printf("BANJO_MAP_PLAN accepted=%u original=%u extra=%u groups=%u camera-outside-witness=%u\n",unsigned(accepted),p.originalCount,p.extraCount,p.groupCount,unsigned(p.cameraOutsideWitness));
}
static void BanjoAtAnchor(){
 using namespace rmgxr::banjo_map;auto&p=current;
 if(extra||!p.valid||RSP.PCi||p.groupIndex>=p.groupCount)return;
 auto&group=p.groups[p.groupIndex];if(RSP.PC[0]!=group.anchor)return;
 ++p.groupIndex;
 const auto*currentBuffer=frameBufferList().getCurrent();
 const bool requested=rmgxr::clip_policy::Requested();
 // m_isMainBuffer is latched by VI presentation, not by creation/first draw.
 // A newly created current display buffer is valid before its first present.
 const unsigned origin=REG.VI_ORIGIN?(*REG.VI_ORIGIN&0x00ffffffU):0;
 const std::uint64_t displayBytes=std::uint64_t(VI.width)*std::max(1U,VI.height)*(gDP.colorImage.size==G_IM_SIZ_32b?4U:2U);
 const bool displayed=origin>=gDP.colorImage.address&&std::uint64_t(origin)-gDP.colorImage.address<displayBytes;
 const bool mainTarget=currentBuffer&&!currentBuffer->m_isDepthBuffer&&currentBuffer->m_startAddress==gDP.colorImage.address&&(currentBuffer->m_isMainBuffer||displayed);
 const unsigned mask=(RSP.count!=-1?1U:0U)|(GBI.getMicrocodeType()!=F3DEX?2U:0U)|(p.ram!=RDRAM?4U:0U)|
    (gSP.segment[1]!=p.model+0x382e8?8U:0U)|(gSP.segment[2]!=p.model+0x510?16U:0U)|
    (!requested?32U:0U)|(gDP.colorImage.width!=VI.width?64U:0U)|(gDP.colorImage.address==gDP.depthImageAddress?128U:0U)|
    (gDP.otherMode.depthSource!=G_ZS_PIXEL?256U:0U)|(gSP.DMAOffsets.tex_offset!=0?512U:0U)|
    (!mainTarget?1024U:0U);
 if(mask){
  static unsigned count=0,last=~0U;++count;if(count<=8||count%300==0||last!=mask)std::printf("BANJO_MAP_GATE mask=%x anchor=%x seg1=%x expected1=%x seg2=%x expected2=%x requested=%u inherited-depth=%u/%u source=%u main=%u\n",mask,group.anchor,gSP.segment[1],p.model+0x382e8,gSP.segment[2],p.model+0x510,unsigned(requested),unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate),unsigned(gDP.otherMode.depthSource),unsigned(currentBuffer&&currentBuffer->m_isMainBuffer));last=mask;
  BanjoRefused("live-gate");return;
 }
 // Additional geometry must never source the current render/depth targets or
 // the submitted root. All borrowed model bytes remain ordinary resident assets.
 const unsigned assetEnd=p.model+0x5e614;
 const auto overlaps=[&](unsigned start,std::uint64_t bytes){return start<assetEnd&&std::uint64_t(start)+bytes>p.model;};
 if(overlaps(gDP.colorImage.address,std::uint64_t(VI.width)*VI.height*4)||overlaps(gDP.depthImageAddress,std::uint64_t(VI.width)*VI.height*2)||overlaps(p.root,p.rootBytes)){
  BanjoRefused("resource-target-alias");return;
 }
 // The only two nested render-mode lists are fixed-size ordinary map tables.
 if(p.w(gSP.segment[3])!=0xb900031d||p.w(gSP.segment[3]+4)!=0x0f0a4030||p.w(gSP.segment[3]+8)!=0xb8000000||
    p.w(gSP.segment[3]+0x20)!=0xb900031d||p.w(gSP.segment[3]+0x24)!=0x0c184270||p.w(gSP.segment[3]+0x28)!=0xb8000000){BanjoRefused("material-table");return;}
 // A camera turn can cull the first retail leaf. At this anchor the state may
 // still be the sky's no-depth mode. Certify the material AT EVERY TRIANGLE,
 // including each nested B9 mode write, instead of requiring inherited depth.
 unsigned budget=16384,lowMode=unsigned(gDP.otherMode._u64),geometry=gSP.geometryMode;
 for(unsigned call:group.calls)if(!BanjoFlow(call,0,budget,p,lowMode,geometry)){BanjoRefused("child-flow-depth");return;}
 if(!gDP.otherMode.depthCompare||!gDP.otherMode.depthUpdate){static unsigned notes=0;if(notes++<8)std::printf("BANJO_MAP_ENTRY anchor=%x inherited-depth=%u/%u child-triangle-depth-certified=1\n",group.anchor,unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate));}
 const auto started=std::chrono::steady_clock::now();
 auto&drawer=dwnd().getDrawer();drawer.drawTriangles();drawer.flush();
 // Complete decoder/TMEM/vertex state, not just the last combiner. No matrices,
 // lights, targets, DMA, conditionals, rects or sync-to-CPU exist in certified children.
 const auto savedSP=gSP;const auto savedDP=gDP;const auto savedRSP=RSP;
 std::array<u64,512>savedTMEM;std::memcpy(savedTMEM.data(),TMEM,sizeof(TMEM));
 std::array<SPVertex,VERTBUFF_SIZE>savedVertices;std::copy_n(drawer.getVertexPtr(0),VERTBUFF_SIZE,savedVertices.begin());
 extra=true;unsigned executed=0;
 for(unsigned call:group.calls){
  RSP.PCi=1;RSP.PC[1]=call;RSP.halt=false;RSP.count=-1;
  while(RSP.PCi>=1&&!RSP.halt&&executed<16384){
   RSP.w0=p.w(RSP.PC[RSP.PCi]);RSP.w1=p.w(RSP.PC[RSP.PCi]+4);RSP.cmd=RSP.w0>>24;RSP.PC[RSP.PCi]+=8;
   RSP.nextCmd=p.w(RSP.PC[RSP.PCi])>>24;GBI.cmd[RSP.cmd](RSP.w0,RSP.w1);RSP_CheckDLCounter();++executed;
  }
 }
 drawer.drawTriangles();extra=false;
 gSP=savedSP;gDP=savedDP;RSP=savedRSP;std::memcpy(TMEM,savedTMEM.data(),sizeof(TMEM));std::copy(savedVertices.begin(),savedVertices.end(),drawer.getVertexPtr(0));
 // Rebind all ordinary material/viewport/depth states after the private draws.
 gSP.changed|=CHANGED_VIEWPORT|CHANGED_MATRIX|CHANGED_TEXTURE|CHANGED_GEOMETRYMODE|CHANGED_FOGPOSITION|CHANGED_LIGHT|CHANGED_LOOKAT|CHANGED_TEXTURESCALE|CHANGED_HW_LIGHT;
 gDP.changed|=CHANGED_RENDERMODE|CHANGED_CYCLETYPE|CHANGED_SCISSOR|CHANGED_TMEM|CHANGED_TILE|CHANGED_COMBINE|CHANGED_ALPHACOMPARE|CHANGED_FOGCOLOR|CHANGED_BLENDCOLOR;
 drawer.dropRenderState();
 ++banjoGroups;banjoCalls+=unsigned(group.calls.size());banjoCommands+=executed;
 banjoMicros+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-started).count();
 static unsigned notes=0;if(notes++<16)std::printf("BANJO_MAP_ADMITTED anchor=%x calls=%u commands=%u restored-parser-tmem-vertices\n",group.anchor,unsigned(group.calls.size()),executed);
}
static void BanjoFinish(){
 using namespace rmgxr::banjo_map;
 static unsigned frames=0;if(current.valid||banjoGroups){++frames;if(frames<=8||frames%300==0)std::printf("BANJO_MAP_SUMMARY frame=%u groups=%u calls=%u commands=%u cpu-us=%.1f complete=%u guest-writes=0\n",frames,banjoGroups,banjoCalls,banjoCommands,banjoMicros,unsigned(current.valid&&current.groupIndex==current.groupCount));}
 current={};extra=false;
}
