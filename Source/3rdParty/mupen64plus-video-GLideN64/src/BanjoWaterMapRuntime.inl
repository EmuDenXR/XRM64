// Included by RSP.cpp after the ordinary renderer headers.
// Admission is scoped to one synchronous task and never changes guest bytes.
static unsigned waterGroups=0,waterCalls=0,waterCommands=0;
static double waterMicros=0;
static void BanjoWaterRefused(const char*reason){
 rmgxr::banjo_water::current.valid=false;static unsigned count=0;static const char*last=nullptr;
 ++count;if(count<=12||count%300==0||last!=reason)std::printf("BANJO_WATER_REFUSED %s count=%u\n",reason,count);last=reason;
}
static bool BanjoWaterFlow(unsigned pc,unsigned depth,unsigned&budget,const rmgxr::banjo_water::WaterPlan&p,unsigned&lowMode,unsigned&geometry){
 if(depth>4)return false;
 for(;;){
  if(!budget--||(pc&7)||pc+8>p.bytes)return false;
  const bool material=pc>=gSP.segment[3]&&pc+8<=gSP.segment[3]+0x30;
  if(!material&&(pc<p.base||pc+8>p.base+742*8))return false;
  const unsigned a=p.w(pc),b=p.w(pc+4),op=a>>24;
  if(material){if(op==0xb8)return a==0xb8000000;if(a!=0xb900031d)return false;lowMode=(lowMode&7U)|(b&~7U);}
  else switch(op){
   case 0xb8:return a==0xb8000000;
   case 6:{if(a!=0x06000000||(b>>24)!=3||(b&0xffffff)>0x20)return false;const unsigned target=gSP.segment[3]+(b&0xffffff);if(!BanjoWaterFlow(target,depth+1,budget,p,lowMode,geometry))return false;break;}
   case 4:{const unsigned address=gSP.segment[(b>>24)&15]+(b&0xffffff),n=(a>>10)&63,v=(a>>17)&127;if((b>>24)!=1||!n||v+n>64||address<p.model+0x9450||address+n*16>p.model+0x9450+672*16)return false;break;}
   case 0xfd:{const unsigned address=gSP.segment[(b>>24)&15]+(b&0xffffff);if((b>>24)!=2||address<p.model+0xe0||address+8>p.model+0x7d00||frameBufferList().findBuffer(address))return false;break;}
   case 0xb6:geometry&=~b;break;
   case 0xb7:geometry|=b;break;
   case 0xb1:case 0xbf:if((lowMode&0x34U)!=0x10U||!(geometry&G_ZBUFFER))return false;break;
   case 0xbb:case 0xba:case 0xf5:case 0xf0:case 0xf3:case 0xf2:case 0xe7:case 0xe6:case 0xfc:break;
   default:return false;
  }
  pc+=8;
 }
}
static void BanjoWaterPrepare(){
 rmgxr::banjo_water::current={};rmgxr::banjo_water::extra=false;
 waterGroups=waterCalls=waterCommands=0;waterMicros=0;
 const bool requested=rmgxr::banjo_map::VisibilityRequested("RMG_XR_BANJO_WATER");
 if(!requested||std::strcmp(RSP.romname,"Banjo-Kazooie")||GBI.getMicrocodeType()!=F3DEX)return;
 auto&p=rmgxr::banjo_water::current;
 const bool accepted=p.Prepare(RDRAM,RDRAMSize+1,*(u32*)(DMEM+0xff0)&0x1fffffff,*(u32*)(DMEM+0xff4));
 static unsigned notes=0;if(notes++<8)std::printf("BANJO_WATER_PLAN accepted=%u original=%u extra=%u groups=%u setup-receipt=%u\n",unsigned(accepted),p.originalCount,p.extraCount,p.groupCount,unsigned(p.pending));
}
static void BanjoWaterAtAnchor(){
 using namespace rmgxr::banjo_water;auto&p=current;
 if(!extra&&p.pending&&RSP.PCi==0&&RSP.PC[0]==p.first){
  if(gSP.matrix.modelViewi>=32||!p.BindMatrix(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0])){BanjoWaterRefused("matrix-sort-or-distance");return;}
  static unsigned notes=0;if(notes++<8)std::printf("BANJO_WATER_BOUND original=%u extra=%u sorts=%u camera=%.3f/%.3f/%.3f\n",p.originalCount,p.extraCount,p.sorts,p.camera[0],p.camera[1],p.camera[2]);
 }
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
    (gSP.segment[1]!=p.model+0x9450?8U:0U)|(gSP.segment[2]!=p.model+0xe0?16U:0U)|
    (!requested?32U:0U)|(gDP.colorImage.width!=VI.width?64U:0U)|(gDP.colorImage.address==gDP.depthImageAddress?128U:0U)|
    (gDP.otherMode.depthSource!=G_ZS_PIXEL?256U:0U)|(gSP.DMAOffsets.tex_offset!=0?512U:0U)|
    (!mainTarget?1024U:0U);
 if(mask){
  static unsigned count=0,last=~0U;++count;if(count<=8||count%300==0||last!=mask)std::printf("BANJO_WATER_GATE mask=%x anchor=%x seg1=%x expected1=%x seg2=%x expected2=%x requested=%u inherited-depth=%u/%u source=%u main=%u\n",mask,group.anchor,gSP.segment[1],p.model+0x9450,gSP.segment[2],p.model+0xe0,unsigned(requested),unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate),unsigned(gDP.otherMode.depthSource),unsigned(currentBuffer&&currentBuffer->m_isMainBuffer));last=mask;
  BanjoWaterRefused("live-gate");return;
 }
 // Additional geometry must never source the current render/depth targets or
 // the submitted root. All borrowed model bytes remain ordinary resident assets.
 const unsigned assetEnd=p.model+0xd614;
 const auto overlaps=[&](unsigned start,std::uint64_t bytes){return start<assetEnd&&std::uint64_t(start)+bytes>p.model;};
 if(overlaps(gDP.colorImage.address,std::uint64_t(VI.width)*VI.height*4)||overlaps(gDP.depthImageAddress,std::uint64_t(VI.width)*VI.height*2)||overlaps(p.root,p.rootBytes)){
  BanjoWaterRefused("resource-target-alias");return;
 }
 // Three fixed-size stock compare-only translucent render-mode lists.
 if(p.w(gSP.segment[3])!=0xb900031d||p.w(gSP.segment[3]+4)!=0x0f0a4010||p.w(gSP.segment[3]+8)!=0xb8000000||
    p.w(gSP.segment[3]+0x10)!=0xb900031d||p.w(gSP.segment[3]+0x14)!=0x0c192058||p.w(gSP.segment[3]+0x18)!=0xb8000000||p.w(gSP.segment[3]+0x20)!=0xb900031d||p.w(gSP.segment[3]+0x24)!=0x0c184250||p.w(gSP.segment[3]+0x28)!=0xb8000000){BanjoWaterRefused("material-table");return;}
 // A camera turn can cull the first retail leaf. At this anchor the state may
 // still be the sky's no-depth mode. Certify the material AT EVERY TRIANGLE,
 // including each nested B9 mode write, instead of requiring inherited depth.
 unsigned budget=16384,lowMode=unsigned(gDP.otherMode._u64),geometry=gSP.geometryMode;
 for(unsigned call:group.calls)if(!BanjoWaterFlow(call,0,budget,p,lowMode,geometry)){BanjoWaterRefused("child-flow-depth");return;}
 if(!gDP.otherMode.depthCompare||gDP.otherMode.depthUpdate){static unsigned notes=0;if(notes++<8)std::printf("BANJO_WATER_ENTRY anchor=%x inherited-depth=%u/%u child-triangle-depth-certified=1\n",group.anchor,unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate));}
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
 ++waterGroups;waterCalls+=unsigned(group.calls.size());waterCommands+=executed;
 waterMicros+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-started).count();
 static unsigned notes=0;if(notes++<16)std::printf("BANJO_WATER_ADMITTED anchor=%x calls=%u commands=%u restored-parser-tmem-vertices\n",group.anchor,unsigned(group.calls.size()),executed);
}
static void BanjoWaterFinish(){
 using namespace rmgxr::banjo_water;
 static unsigned frames=0;if(current.valid||waterGroups){++frames;if(frames<=8||frames%300==0)std::printf("BANJO_WATER_SUMMARY frame=%u groups=%u calls=%u commands=%u cpu-us=%.1f complete=%u guest-writes=0\n",frames,waterGroups,waterCalls,waterCommands,waterMicros,unsigned(current.valid&&current.groupIndex==current.groupCount));}
 current={};extra=false;
}
