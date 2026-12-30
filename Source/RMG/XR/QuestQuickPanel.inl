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
 const char* tabs[]={"Mixed Reality","Display","World","HUD","Background","Performance"};
 const int edges[]={10,142,224,300,361,483,611};
 painter.fillRect(12,35,744,1,line);
 for(int j=0;j<M::TabCount;++j){
  const bool on=quickMenu.Page()==j;
  text({edges[j],1,edges[j+1]-edges[j],32},Qt::AlignCenter,17,on,on?accent:muted,tabs[j]);
  if(on)painter.fillRect(edges[j]+10,32,edges[j+1]-edges[j]-20,3,accent);
 }
 text({612,1,140,31},Qt::AlignRight,16,true,white,"X  ‹  Tabs  ›  Y");
 const char* mr[]={"Off  /  Native VR","3D world in room","Floating screen"};
 const char* cameras[]={"Normal","Lock rotation","Lock position + rotation",
                        "Tabletop / All still","Yaw only","Tabletop / Interactive"};
 const char* anchors[]={"Head locked","Room fixed"};
 const char* names[]={"Mode","Game sky","3D window","Window depth","Camera","Scale",
      "Horizontal","Vertical","Depth","Anchor","Width","Horizontal","Vertical","Distance",
      "Parallax speed","Copies per side","Anchor","Custom placement","Width","Height",
      "Horizontal","Vertical","Distance","Reset placement",
      "Overlay","Game FPS fix","Disable culling",RMGVRFixes::DeveloperInterpolation?"Interpolation (test)":"","Scenes & dialogue"};
 const auto& perf=v.performance;
 const char* overlays[]={"Off","FPS only","Standard","Detailed"};
 const auto rate=[](int value)->QString{
  return value==-2?"Unavailable":value==0?"Off":value==-1?"Headset rate":QString::number(value)+" FPS";
 };
 const auto metres=[](float x){return QString::number(x,'f',2)+" m";};
 const auto pct=[](float x){return QString::number(std::lround(x*100))+"%";};
 const QString values[]={mr[v.mr],v.mr==2?"Full image":v.Hidden()?"Hidden":"Shown",v.window?"On":"Off",pct(v.depth),
      cameras[v.camera],pct(s.world),metres(s.worldX),metres(s.worldY),metres(s.worldDepth),
      anchors[v.hudPlacement],metres(s.hud),metres(s.hudX),metres(s.hudY),metres(s.hudDistance),
      pct(v.parallax),QString::number(v.copies),anchors[v.backgroundPlacement],bg.enabled?"On":"Off",
      metres(s.background),metres(s.height),metres(bg.x),metres(bg.y),metres(bg.distance),"Center sky",
      overlays[perf.overlay],perf.game==-1?QString("Adaptive 60"):perf.game==0?QString("Original"):rate(perf.game),
      perf.culling<0?"Unavailable":perf.culling==0?"Disabled":perf.culling==1?"Adaptive":"Enabled",
      perf.interpolation==0?QString("Off (recommended)"):rate(perf.interpolation),
      perf.game==0?"Needs 60 target":perf.scenes==1?"60 FPS":"Original"};
 static_assert(std::size(names)==M::SaveGame && std::size(values)==M::SaveGame);
 const int count=quickMenu.Rows();
 const int first=std::clamp(quickMenu.Index()-2,0,std::max(0,count-4));
 for(int j=first;j<std::min(count,first+4);++j){
  const int id=quickMenu.Item(j),y=42+28*(j-first);
  const bool on=row==id;
  if(on)pill({12,y,413,27},accent);
  text({21,y,180,27},Qt::AlignLeft,16,on,on?dark:muted,names[id]);
  const bool editable=quickMenu.Editable(M::Row(id));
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
  const char* hint=quickMenu.Page()==M::Performance?
     (row==M::Scenes?(perf.game==0?"Select Adaptive 60 or 60 FPS\nunder Game FPS fix first.":
          "Supported cutscenes and dialogue.\nDemos keep original timing."):
      !quickMenu.Editable(row)?"Unavailable for this game\nor session.":
      row==M::GameRate?"Boosts eligible gameplay.\nSome scenes keep original timing.":
      row==M::Culling?"Adaptive limits extra drawing\nin busy areas.":
      RMGVRFixes::DeveloperInterpolation && row==M::Interpolation?"Highly experimental\nThe scene may shake or jump.":
      "Game counts N64 buffer swaps.\nXR counts app submissions."):
     row==M::Camera?
     (v.camera==rmgxr::tabletop::Hybrid?"Reframes on scene changes,\nthen holds the world still.":
      v.camera==rmgxr::tabletop::Mode?"Keeps the same view until\nyou change cameras.":
      "Selecting a camera turns off\nthe 3D window."):
     quickMenu.Page()==M::Display?"Window depth controls stereo\ninside the 3D window.":
     quickMenu.Page()==M::BackdropTab?
       (row==M::Parallax?"Scrolling skies only.\n0% stops scrolling. 100% is normal.":
        row==M::ResetBackdrop?"Restores the background plane.\nUse B to undo before saving.":
        "Placement moves the sky.\nVisibility is under Mixed Reality."):
       "Use the scene editor to rotate\nwith both grips.";
  if(quickMenu.Page()==M::Performance){
   const auto count=[](int n){return n<0?QStringLiteral("--"):QString::number(n);};
   const auto& reading=frameMeter.display;
   text({451,37,307,24},Qt::AlignLeft,17,true,accent,
        QString("GAME %1    VR %2    XR %3").arg(count(reading.game),count(reading.vr),count(reading.xr)));
   const bool warn=row==M::Interpolation && quickMenu.Editable(row);
   text({451,61,307,49},Qt::AlignLeft,16,false,warn?QColor(255,202,115):muted,hint);
  }else text({451,39,307,69},Qt::AlignLeft,16,false,muted,hint);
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
