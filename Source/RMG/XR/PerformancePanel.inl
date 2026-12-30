// A static quad reuses the editor swapchain while the editor is closed.
// Only upload a new label on a sample boundary, never at headset cadence.
::XR::quest::FrameMeter frameMeter;
int uploadedLevel=0;
void PaintPerformance(QPainter& painter,int level){
    const auto& r=frameMeter.display;
    const auto number=[](int n){return n<0?QStringLiteral("--"):QString::number(n);};
    const QColor mint(102,237,217),white(242,247,255),muted(190,211,233);
    auto text=[&](QRect box,int size,const QColor& color,const QString& label){
        QFont font;font.setBold(true);font.setPixelSize(size);
        painter.setFont(font);painter.setPen(color);
        painter.drawText(box,Qt::AlignCenter,label);
    };
    const QString game=number(r.game)+" FPS";
    if(level==1){
        text({10,0,245,192},65,mint,"GAME");
        text({250,0,505,192},105,white,game);
        return;
    }
    text({12,0,144,97},39,mint,"GAME");
    text({156,0,278,97},58,white,game);
    text({441,0,150,97},36,white,"VR "+number(r.vr));
    text({595,0,164,97},36,white,"XR "+number(r.xr));
    painter.fillRect(30,95,708,2,QColor(64,91,110));
    const bool showGenerated=RMGVRFixes::DeveloperInterpolation && r.generated>0;
    const QString stats="VI "+number(r.vi)+(showGenerated?"    Gen "+number(r.generated):QString())+"    VR peak "+number(r.peak)+" ms";
    const bool extra=level==3 && (r.timing>=0 || r.tier!=-3);
    const QString basic="VI "+number(r.vi)+" /s"+(showGenerated?"       Generated "+number(r.generated)+" /s":QString());
    text({0,98,768,extra?46:90},extra?30:37,muted,level==2?basic:stats);
    if(extra){
        const char* timing=r.timing<0?"n/a":r.timing==3?"Dialogue":r.timing==1?"Boost":r.timing==2?"Limited":"Original";
        const char* visibility=r.tier==-2?"Rejected":r.tier==-1?"Off":r.tier==0?"Guard":
            r.tier==-3?"n/a":r.tier==1?"Wide":r.tier==2?"Compact":r.tier==5?"Margin":"Active";
        text({0,143,768,45},30,mint,QString("Timing  %1     Culling  %2").arg(timing,visibility));
    }
}

bool PreparePerformancePanel(XrCompositionLayerQuad& quad,unsigned reserved,int level,
                             bool update,bool& reuse){
    if(!level || questResize.Target() || resizePanelFailed ||
       sessionState!=XR_SESSION_STATE_FOCUSED || reserved>=resizeMaxLayers)return false;
    reuse=uploadedLevel==level && !update;
    if(!reuse){
        QImage image(768,192,QImage::Format_RGBA8888_Premultiplied);
        image.fill(Qt::transparent);
        {
            QPainter painter(&image);
            painter.setRenderHint(QPainter::Antialiasing,!directMrMode);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(12,23,35,directMrMode?255:222));
            painter.drawRoundedRect(0,0,768,192,22,22);
            PaintPerformance(painter,level);
        }
        if(!CreateResizeChain() || !UploadPanelImage(image)){
            resizePanelFailed=true;
            LogWarning("XR performance panel unavailable for this session.");
            return false;
        }
        uploadedLevel=level;
    }
    quad.layerFlags=XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
    quad.space=viewSpace;quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
    quad.subImage.swapchain=resizeSwapchain;quad.subImage.imageRect.extent={768,192};
    quad.pose.orientation.w=1;
    const float width=level==1?.29f:.58f;
    quad.pose.position={-.78f+width*.5f,.51f-width*.125f,-1.4f};
    quad.size={width,width*.25f};
    return true;
}
