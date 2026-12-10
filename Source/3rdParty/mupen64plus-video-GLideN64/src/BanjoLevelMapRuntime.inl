#include <memory>
// Included by RSP.cpp after the ordinary renderer headers.
// Admission is scoped to one synchronous task and never changes guest bytes.
// Value-only RDP/RSP state for a synchronous model span. Tile pointers refer
// only to the permanent gDP tile array, never to evictable GPU resources.
struct BanjoLevelSimState {
 decltype(gSP)sp;decltype(gDP)dp;std::array<u64,512>tmem;
 std::array<SPVertex,VERTBUFF_SIZE>vertices;unsigned cursor=0,executed=0;
};
static std::unique_ptr<BanjoLevelSimState>levelSim[2];
static void BanjoLevelDirty(){
 gSP.changed|=CHANGED_VIEWPORT|CHANGED_MATRIX|CHANGED_TEXTURE|CHANGED_GEOMETRYMODE|CHANGED_FOGPOSITION|CHANGED_LIGHT|CHANGED_LOOKAT|CHANGED_TEXTURESCALE|CHANGED_HW_LIGHT;
 gDP.changed|=CHANGED_RENDERMODE|CHANGED_CYCLETYPE|CHANGED_SCISSOR|CHANGED_TMEM|CHANGED_TILE|CHANGED_COMBINE|CHANGED_ALPHACOMPARE|CHANGED_FOGCOLOR|CHANGED_BLENDCOLOR;
 dwnd().getDrawer().dropRenderState();
}
static void BanjoLevelSave(BanjoLevelSimState&s){s.sp=gSP;s.dp=gDP;std::memcpy(s.tmem.data(),TMEM,sizeof(TMEM));std::copy_n(dwnd().getDrawer().getVertexPtr(0),VERTBUFF_SIZE,s.vertices.begin());}
static void BanjoLevelRestore(const BanjoLevelSimState&s){gSP=s.sp;gDP=s.dp;std::memcpy(TMEM,s.tmem.data(),sizeof(TMEM));std::copy(s.vertices.begin(),s.vertices.end(),dwnd().getDrawer().getVertexPtr(0));BanjoLevelDirty();}
static bool BanjoLevelExecute(const rmgxr::banjo_levels::LevelPlan&p,unsigned target,bool paint,unsigned&executed){
 RSP.PCi=1;RSP.PC[1]=target;RSP.halt=false;RSP.count=-1;
 while(RSP.PCi>=1&&!RSP.halt&&executed<32768){
  RSP.w0=p.w(RSP.PC[RSP.PCi]);RSP.w1=p.w(RSP.PC[RSP.PCi]+4);RSP.cmd=RSP.w0>>24;RSP.PC[RSP.PCi]+=8;RSP.nextCmd=p.w(RSP.PC[RSP.PCi])>>24;
  if(paint||(RSP.cmd!=0xb1&&RSP.cmd!=0xbf))GBI.cmd[RSP.cmd](RSP.w0,RSP.w1);
  RSP_CheckDLCounter();++executed;
 }
 return RSP.PCi==0&&!RSP.halt;
}
static unsigned levelGroups=0,levelCalls=0,levelCommands=0;
static unsigned levelFlowPC=0,levelFlowOp=0,levelFlowMode=0,levelFlowGeometry=0;
static double levelMicros=0;
static void BanjoLevelRefused(rmgxr::banjo_levels::LevelPlan&p,const char*reason){
 p.valid=false;static unsigned count=0;static const char*last=nullptr;
 ++count;if(count<=12||count%300==0||last!=reason)std::printf("BANJO_LEVEL_REFUSED kind=%u map=%x asset=%x stage=%u %s count=%u\n",p.kind,p.mapID,p.asset,p.failure,reason,count);last=reason;
}
static bool BanjoLevelFlow(unsigned pc,unsigned depth,unsigned&budget,const rmgxr::banjo_levels::LevelPlan&p,unsigned&lowMode,unsigned&geometry,std::bitset<64>&defined){
 if(depth>4)return false;
 for(;;){
  if(!budget--||(pc&7)||pc+8>p.bytes)return false;
  const bool material=pc>=gSP.segment[3]&&pc+8<=gSP.segment[3]+0xd0;
  const bool wrapper=(pc>=p.clampDL&&pc+8<=p.clampDL+88)||(pc>=p.wrapDL&&pc+8<=p.wrapDL+104);
  if(!material&&!wrapper&&(pc<p.base||pc+8>p.base+p.profile->gfxCount*8))return false;
  const unsigned a=p.w(pc),b=p.w(pc+4),op=a>>24;
  levelFlowPC=pc;levelFlowOp=a;levelFlowMode=lowMode;levelFlowGeometry=geometry;
  if(material){if(op==0xb8)return a==0xb8000000;if(a!=0xb900031d)return false;lowMode=(lowMode&7U)|(b&~7U);}
  else switch(op){
   case 0xb8:return a==0xb8000000;
   case 6:{if(a!=0x06000000||(b>>24)!=3||((b&0xffffff)>0xc0||((b&0xffffff)&15)))return false;const unsigned target=gSP.segment[3]+(b&0xffffff);if(!BanjoLevelFlow(target,depth+1,budget,p,lowMode,geometry,defined))return false;break;}
   case 4:{const unsigned address=gSP.segment[(b>>24)&15]+(b&0xffffff),n=(a>>10)&63,v=(a>>17)&127;if((b>>24)!=1||!n||v+n>64||address<p.model+p.profile->vtx+24||address+n*16>p.model+p.profile->vtx+24+p.profile->vertices*16)return false;for(unsigned i=v;i<v+n;++i)defined.set(i);break;}
   case 0xfd:{const unsigned address=gSP.segment[(b>>24)&15]+(b&0xffffff);if(((b>>24)!=2&&((b>>24)<11||(b>>24)>15))||address<p.model+p.profile->texData||address+8>p.model+p.profile->gfx||frameBufferList().findBuffer(address))return false;break;}
   case 0xb9:if(a!=0xb9000002||(b&~3U))return false;lowMode=(lowMode&~3U)|(b&3U);break;
   case 0xb6:geometry&=~b;break;
   case 0xb7:geometry|=b;break;
   case 0xb1:case 0xbf:{if(!(lowMode&0x10U)||!(geometry&G_ZBUFFER))return false;for(unsigned half=0;half<(op==0xb1?2U:1U);++half){const unsigned tri=half?a:b;for(unsigned shift:{1U,9U,17U}){unsigned index=(tri>>shift)&127U;if(index>=64||!defined[index])return false;}}break;}
   case 0xbb:case 0xba:case 0xf5:case 0xf0:case 0xf3:case 0xf2:case 0xe7:case 0xe6:case 0xfc:break;
   default:return false;
  }
  pc+=8;
 }
}
static void BanjoLevelPrepare(){
 levelGroups=levelCalls=levelCommands=0;levelMicros=0;
 const bool requested=rmgxr::banjo_map::VisibilityRequested("RMG_XR_BANJO_LEVELS");
 for(unsigned kind=0;kind<2;++kind){
  auto&p=rmgxr::banjo_levels::current[kind];p={};levelSim[kind].reset();
  if(!requested||std::strcmp(RSP.romname,"Banjo-Kazooie")||GBI.getMicrocodeType()!=F3DEX)continue;
  const bool accepted=p.Prepare(RDRAM,RDRAMSize+1,*(u32*)(DMEM+0xff0)&0x1fffffff,*(u32*)(DMEM+0xff4),kind);
  static unsigned notes[2]={},lastMap[2]={~0U,~0U};if(notes[kind]++<4||lastMap[kind]!=p.mapID)std::printf("BANJO_LEVEL_PLAN kind=%u map=%x asset=%x accepted=%u stage=%u\n",kind,p.mapID,p.asset,unsigned(accepted),p.failure);lastMap[kind]=p.mapID;
 }
}
static void BanjoLevelAtPlan(rmgxr::banjo_levels::LevelPlan&p){
 using namespace rmgxr::banjo_levels;
 if(!extra&&p.pending&&RSP.PCi==0&&RSP.PC[0]==p.first){
  if(gSP.matrix.modelViewi>=32||!p.BindMatrix(&gSP.matrix.modelView[gSP.matrix.modelViewi][0][0])){BanjoLevelRefused(p,"matrix-sort-or-distance");return;}
  if(p.profile->wrapNodes&&p.valid){auto&drawer=dwnd().getDrawer();drawer.drawTriangles();drawer.flush();levelSim[p.kind]=std::make_unique<BanjoLevelSimState>();BanjoLevelSave(*levelSim[p.kind]);}
  static unsigned notes=0;if(notes++<8)std::printf("BANJO_LEVEL_BOUND kind=%u map=%x asset=%x original=%u extra=%u sorts=%u camera=%.3f/%.3f/%.3f\n",p.kind,p.mapID,p.asset,p.originalCount,p.extraCount,p.sorts,p.camera[0],p.camera[1],p.camera[2]);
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
    (gSP.segment[1]!=p.model+p.profile->vtx+24?8U:0U)|(gSP.segment[2]!=p.model+p.profile->texData?16U:0U)|
    (!requested?32U:0U)|(gDP.colorImage.width!=VI.width?64U:0U)|(gDP.colorImage.address==gDP.depthImageAddress?128U:0U)|
    (gDP.otherMode.depthSource!=G_ZS_PIXEL?256U:0U)|(gSP.DMAOffsets.tex_offset!=0?512U:0U)|
    (!mainTarget?1024U:0U);
 if(mask){
  static unsigned count=0,last=~0U;++count;if(count<=8||count%300==0||last!=mask)std::printf("BANJO_LEVEL_GATE mask=%x anchor=%x seg1=%x expected1=%x seg2=%x expected2=%x requested=%u inherited-depth=%u/%u source=%u main=%u\n",mask,group.anchor,gSP.segment[1],p.model+p.profile->vtx+24,gSP.segment[2],p.model+p.profile->texData,unsigned(requested),unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate),unsigned(gDP.otherMode.depthSource),unsigned(currentBuffer&&currentBuffer->m_isMainBuffer));last=mask;
  BanjoLevelRefused(p,"live-gate");return;
 }
 // Additional geometry must never source the current render/depth targets or
 // the submitted root. All borrowed model bytes remain ordinary resident assets.
 const unsigned assetEnd=p.model+p.profile->size;
 const auto overlaps=[&](unsigned start,std::uint64_t bytes){return start<assetEnd&&std::uint64_t(start)+bytes>p.model;};
 if(overlaps(gDP.colorImage.address,std::uint64_t(VI.width)*VI.height*4)||overlaps(gDP.depthImageAddress,std::uint64_t(VI.width)*VI.height*2)||overlaps(p.root,p.rootBytes)){
  BanjoLevelRefused(p,"resource-target-alias");return;
 }
 // All thirteen stock render-mode entries. Preserve authored Z writes;
 // every admitted triangle still requires Z comparison and pixel depth.
 static constexpr unsigned modes[2][13]={{0xf0a4030U,0xc192078U,0xc184270U,0xc1841f8U,0xc184270U,0xc1841f8U,0xf0a4010U,0xc192058U,0xc184250U,0xc1841d8U,0xc184250U,0xc1841d8U,0xc1843d8U},{0xf0a4010U,0xc192058U,0xc184250U,0xc1841d8U,0xc184250U,0xc1841d8U,0xf0a4010U,0xc192058U,0xc184250U,0xc1841d8U,0xc184250U,0xc1841d8U,0xc1843d8U}};
 for(unsigned i=0;i<13;++i){unsigned at=gSP.segment[3]+16*i;if(p.w(at)!=0xb900031d||p.w(at+4)!=modes[p.kind][i]||p.w(at+8)!=0xb8000000||p.w(at+12)){BanjoLevelRefused(p,"material-table");return;}}
 if(p.profile->wrapNodes&&(!levelSim[p.kind]||rmgxr::banjo_map::Plan::Hash(RDRAM+p.clampDL,88)!=0x70a02ee652a38a3aULL||rmgxr::banjo_map::Plan::Hash(RDRAM+p.wrapDL,104)!=0xf94a38c40ded588bULL)){BanjoLevelRefused(p,"wrap-library-or-baseline");return;}
 // A camera turn can cull the first retail leaf. At this anchor the state may
 // still be the sky's no-depth mode. Certify the material AT EVERY TRIANGLE,
 // including each nested B9 mode write, instead of requiring inherited depth.
 unsigned budget=32768,lowMode=unsigned(gDP.otherMode._u64),geometry=gSP.geometryMode;
 if(!p.profile->wrapNodes)for(unsigned call:group.calls){std::bitset<64>defined;if(!BanjoLevelFlow(call,0,budget,p,lowMode,geometry,defined)){BanjoLevelRefused(p,"child-flow-depth-or-vertex-closure");return;}}
 if(!gDP.otherMode.depthCompare||bool(gDP.otherMode.depthUpdate)!=!bool(p.kind)){static unsigned notes=0;if(notes++<8)std::printf("BANJO_LEVEL_ENTRY anchor=%x inherited-depth=%u/%u child-triangle-depth-certified=1\n",group.anchor,unsigned(gDP.otherMode.depthCompare),unsigned(gDP.otherMode.depthUpdate));}
 const auto started=std::chrono::steady_clock::now();
 auto&drawer=dwnd().getDrawer();drawer.drawTriangles();drawer.flush();
 // Complete decoder/TMEM/vertex state, not just the last combiner. No matrices,
 // lights, targets, DMA, conditionals, rects or sync-to-CPU exist in certified children.
 const auto savedSP=gSP;const auto savedDP=gDP;const auto savedRSP=RSP;
 std::array<u64,512>savedTMEM;std::memcpy(savedTMEM.data(),TMEM,sizeof(TMEM));
 std::array<SPVertex,VERTBUFF_SIZE>savedVertices;std::copy_n(drawer.getVertexPtr(0),VERTBUFF_SIZE,savedVertices.begin());
 extra=true;unsigned executed=0;bool completed=true;
 if(p.profile->wrapNodes){
  auto&sim=*levelSim[p.kind];const unsigned groupID=p.groupIndex-1,begin=p.groupBegin[groupID],end=p.groupEnd[groupID];
  BanjoLevelRestore(sim);unsigned remaining=32768-sim.executed,mode=unsigned(gDP.otherMode._u64),geom=gSP.geometryMode;
  bool approved=sim.cursor<=begin&&begin<end&&end<=p.program.size();
  for(unsigned i=sim.cursor;approved&&i<end;++i){std::bitset<64>defined;approved=BanjoLevelFlow(p.program[i],0,remaining,p,mode,geom,defined);}
  if(approved){
   unsigned total=sim.executed;
   while(approved&&sim.cursor<begin){approved=BanjoLevelExecute(p,p.program[sim.cursor],false,total);++sim.cursor;}
   BanjoLevelDirty();
   while(approved&&sim.cursor<end){approved=BanjoLevelExecute(p,p.program[sim.cursor],true,total);++sim.cursor;}
   drawer.drawTriangles();drawer.flush();executed=total-sim.executed;sim.executed=total;BanjoLevelSave(sim);
  }
  if(!approved){completed=false;static unsigned notes=0;if(notes++<8)std::printf("BANJO_LEVEL_FLOW_FAILURE pc=%x op=%x mode=%x geometry=%x remaining=%u\n",levelFlowPC,levelFlowOp,levelFlowMode,levelFlowGeometry,remaining);BanjoLevelRefused(p,"state-prefix-flow-or-budget");}
 }else for(unsigned call:group.calls){if(!BanjoLevelExecute(p,call,true,executed)){completed=false;BanjoLevelRefused(p,"execution-bound");break;}}
 drawer.drawTriangles();extra=false;
 gSP=savedSP;gDP=savedDP;RSP=savedRSP;std::memcpy(TMEM,savedTMEM.data(),sizeof(TMEM));std::copy(savedVertices.begin(),savedVertices.end(),drawer.getVertexPtr(0));
 // Rebind all ordinary material/viewport/depth states after the private draws.
 gSP.changed|=CHANGED_VIEWPORT|CHANGED_MATRIX|CHANGED_TEXTURE|CHANGED_GEOMETRYMODE|CHANGED_FOGPOSITION|CHANGED_LIGHT|CHANGED_LOOKAT|CHANGED_TEXTURESCALE|CHANGED_HW_LIGHT;
 gDP.changed|=CHANGED_RENDERMODE|CHANGED_CYCLETYPE|CHANGED_SCISSOR|CHANGED_TMEM|CHANGED_TILE|CHANGED_COMBINE|CHANGED_ALPHACOMPARE|CHANGED_FOGCOLOR|CHANGED_BLENDCOLOR;
 drawer.dropRenderState();
 if(!completed)return;
 ++levelGroups;levelCalls+=unsigned(group.calls.size());levelCommands+=executed;
 levelMicros+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-started).count();
 static unsigned notes=0;if(notes++<16)std::printf("BANJO_LEVEL_ADMITTED anchor=%x calls=%u commands=%u restored-parser-tmem-vertices\n",group.anchor,unsigned(group.calls.size()),executed);
}
static void BanjoLevelAtAnchor(){for(auto&p:rmgxr::banjo_levels::current)BanjoLevelAtPlan(p);}
static void BanjoLevelFinish(){
 using namespace rmgxr::banjo_levels;
 static unsigned frames=0;if(levelGroups){++frames;if(frames<=8||frames%300==0)std::printf("BANJO_LEVEL_SUMMARY frame=%u groups=%u calls=%u commands=%u cpu-us=%.1f guest-writes=0\n",frames,levelGroups,levelCalls,levelCommands,levelMicros);}
 for(auto&p:current)p={};for(auto&sim:levelSim)sim.reset();extra=false;
}
