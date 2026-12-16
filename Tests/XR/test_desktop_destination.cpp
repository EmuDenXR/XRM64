#include "RMGXRDesktopDestination.h"
#include <cassert>
struct Window {
    unsigned w,h,gameW,gameH,offset;
    unsigned getScreenWidth() const { return w; }
    unsigned getScreenHeight() const { return h; }
    unsigned getWidth() const { return gameW; }
    unsigned getHeight() const { return gameH; }
    unsigned getHeightOffset() const { return offset; }
};
int main(){
    int x=0,y=0;
    unsigned draw=640,w=640,h=480;
    auto resize=[&](Window win,bool overscan=false){
        rmgxr::UpdateDesktopDestination(win,overscan,x,y,draw,w,h);
    };
    resize({1920,1080,1440,1080,0});
    assert(x==240 && y==0 && draw==1440 && w==1920 && h==1080);
    resize({480,721,480,360,3});
    assert(x==0 && y==180 && draw==480 && w==480 && h==724);
    resize({640,480,640,480,0});
    assert(!x && !y && draw==640 && w==640 && h==480);
    resize({1920,1080,1440,1080,0},true);
    assert(x==240 && y==0 && draw==640 && w==640 && h==480);
}
