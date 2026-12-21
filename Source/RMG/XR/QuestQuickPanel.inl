// Same 768 x 192 swapchain as the scene editor, including async presentation.
void PaintQuickSettings(QPainter& painter){
 using M=::XR::quest::QuickMenu;
 using State=M::SaveState;
 const auto& v=quickMenu.Preview();
 const auto& s=quickMenu.Layout();
 const auto& bg=s.backgroundControls;
 const auto state=quickMenu.Status();
 const bool saved=state==State::Saved,pending=state==State::Pending,failed=state==State::Failed;
 const auto row=quickMenu.Selected();
 const QColor accent(102,237,217),muted(174,195,215),white(240,247,252),dark(10,32,43);
 const QColor line(50,74,92),error(255,158,146);
 QFont font;
 const auto text=[&](QRect bounds,int align,int pixels,bool bold,QColor color,const QString& label){
  font.setPixelSize(pixels);font.setBold(bold);
  painter.setFont(font);painter.setPen(color);
  painter.drawText(bounds,Qt::AlignVCenter|align,label);
 };
 const auto pill=[&](QRect r,QColor c){
  painter.setPen(Qt::NoPen);painter.setBrush(c);painter.drawRoundedRect(r,6,6);
 };
 const char* tabs[]={"Mixed Reality","Display","World","HUD","Background"};
 const int edges[]={12,164,264,356,422,564};
 painter.fillRect(12,35,744,1,line);
 for(int j=0;j<M::TabCount;++j){
  const bool on=quickMenu.Page()==j;
  text({edges[j],1,edges[j+1]-edges[j],32},Qt::AlignCenter,17,on,on?accent:muted,tabs[j]);
  if(on)painter.fillRect(edges[j]+10,32,edges[j+1]-edges[j]-20,3,accent);
 }
 text({580,1,171,31},Qt::AlignRight,16,true,white,"X  ‹    Tabs    ›  Y");
 const char* mr[]={"Off  /  Native VR","3D world in room","Floating screen"};
 const char* cameras[]={"Normal","Lock rotation","Lock position + rotation",
                        "Tabletop / All still","Yaw only","Tabletop / Interactive"};
 const char* anchors[]={"Head locked","Room fixed"};
 const char* names[]={"Mode","Game sky","3D window","Window depth","Camera","Scale",
      "Horizontal","Vertical","Depth","Anchor","Width","Horizontal","Vertical","Distance",
      "Parallax speed","Copies per side","Anchor","Custom placement","Width","Height",
      "Horizontal","Vertical","Distance","Reset placement"};
 const auto metres=[](float x){return QString::number(x,'f',2)+" m";};
 const auto pct=[](float x){return QString::number(std::lround(x*100))+"%";};
 const QString values[]={mr[v.mr],v.mr==2?"Full image":v.Hidden()?"Hidden":"Shown",v.window?"On":"Off",pct(v.depth),
      cameras[v.camera],pct(s.world),metres(s.worldX),metres(s.worldY),metres(s.worldDepth),
      anchors[v.hudPlacement],metres(s.hud),metres(s.hudX),metres(s.hudY),metres(s.hudDistance),
      pct(v.parallax),QString::number(v.copies),anchors[v.backgroundPlacement],bg.enabled?"On":"Off",
      metres(s.background),metres(s.height),metres(bg.x),metres(bg.y),metres(bg.distance),"Center sky"};
 static_assert(std::size(names)==M::SaveGame && std::size(values)==M::SaveGame);
 const int count=quickMenu.Rows();
 const int first=std::clamp(quickMenu.Index()-2,0,std::max(0,count-4));
 for(int j=first;j<std::min(count,first+4);++j){
  const int id=quickMenu.Item(j),y=42+28*(j-first);
  const bool on=row==id;
  if(on)pill({12,y,413,27},accent);
  text({21,y,180,27},Qt::AlignLeft,16,on,on?dark:muted,names[id]);
  const bool editable=id!=M::Backdrop || v.mr!=2;
  const auto val=on&&editable?"‹  "+values[id]+"  ›":values[id];
  text({171,y,245,27},Qt::AlignRight,16,true,on?dark:white,val);
 }
 if(count>4){
  painter.fillRect(430,43,3,109,line);
  painter.fillRect(430,43+first*109/count,3,4*109/count,accent);
 }
 if(quickMenu.Page()==M::MR){
  for(int j=0;j<3;++j){
   const bool on=j==v.mr;
   text({454,39+23*j,300,23},Qt::AlignLeft,16,on,on?accent:muted,QString(on?"●   ":"○   ")+mr[j]);
  }
  text({17,110,404,39},Qt::AlignLeft,15,false,muted,
       v.mr?"Virtual Desktop  ·  VR Passthrough":"Passthrough off");
 }else{
  const char* hint=row==M::Camera?
     (v.camera==rmgxr::tabletop::Hybrid?"Reframes on scene changes,\nthen holds the world still.":
      v.camera==rmgxr::tabletop::Mode?"Keeps the same view until\nyou change cameras.":
      "Selecting a camera turns off\nthe 3D window."):
     quickMenu.Page()==M::Display?"Window depth controls stereo\ninside the 3D window.":
     quickMenu.Page()==M::BackdropTab?
       (row==M::Parallax?"Scrolling skies only.\n0% stops scrolling. 100% is normal.":
        row==M::ResetBackdrop?"Restores the background plane.\nUse B to undo before saving.":
        "Placement moves the sky.\nVisibility is under Mixed Reality."):
       "Use the scene editor to rotate\nwith both grips.";
  text({451,39,307,69},Qt::AlignLeft,16,false,muted,hint);
 }
 const bool on=row==M::SaveGame;
 const auto tint=failed?error:accent;
 pill({445,114,311,38},on?tint:QColor(29,53,64));
 const bool battle=quickMenu.Battle();
 const char* label=pending?"Saving...":failed?"Save failed  ·  A to retry":
     !directPaperMarioSupported?(saved?"Game settings saved":"Save Game Settings"):
     saved?(battle?"Battle settings saved":"Field settings saved"):
           (battle?"Save Battle Settings":"Save Field Settings");
 text({446,114,309,38},Qt::AlignCenter,17,true,on?dark:tint,label);
 painter.fillRect(12,157,744,1,line);
 text({17,158,468,32},Qt::AlignLeft,16,false,white,"Left stick    ↑ ↓  Select     ← →  Change");
 text({474,158,278,32},Qt::AlignRight,16,true,accent,pending?"Saving...":saved?"A / B  Close":
      on?"A  Save      B  Undo":"A  Session      B  Undo");
}
