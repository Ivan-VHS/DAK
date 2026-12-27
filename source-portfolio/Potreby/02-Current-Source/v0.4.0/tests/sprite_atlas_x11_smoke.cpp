#include "fighter_animation.hpp"
#include "fighter_sprite_atlas_x11.hpp"
#include <X11/Xlib.h>
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc,char** argv){
    if(argc!=2){
        std::cerr<<"usage: sprite_atlas_x11_smoke <combat_pose_atlas.png>\n";
        return EXIT_FAILURE;
    }
    Display* display=XOpenDisplay(nullptr);
    if(!display){std::cerr<<"XOpenDisplay failed\n";return EXIT_FAILURE;}
    const int screen=DefaultScreen(display);
    constexpr unsigned int width=960,height=576;
    Pixmap canvas=XCreatePixmap(display,RootWindow(display,screen),width,height,
                                static_cast<unsigned int>(DefaultDepth(display,screen)));
    GC gc=XCreateGC(display,canvas,0,nullptr);
    XSetForeground(display,gc,BlackPixel(display,screen));
    XFillRectangle(display,canvas,gc,0,0,width,height);
    potreby::FighterSpriteAtlasX11 atlas;
    std::string error;
    if(!atlas.load(display,screen,argv[1],&error)){
        std::cerr<<error<<'\n';
        XFreeGC(display,gc);XFreePixmap(display,canvas);XCloseDisplay(display);
        return EXIT_FAILURE;
    }
    for(std::size_t slot=0;slot<potreby::kFighterSpriteSlots;++slot){
        const int column=static_cast<int>(slot%5U),row=static_cast<int>(slot/5U);
        if(!atlas.drawScaled(canvas,gc,potreby::poseFrameForSlot(slot),
                             column*192+96,(row+1)*192,192,192,slot==1U)){
            std::cerr<<"draw failed for sprite slot "<<slot<<'\n';
            atlas.reset();XFreeGC(display,gc);XFreePixmap(display,canvas);XCloseDisplay(display);
            return EXIT_FAILURE;
        }
    }
    XSync(display,False);
    atlas.reset();XFreeGC(display,gc);XFreePixmap(display,canvas);XCloseDisplay(display);
    std::cout<<"X11 sprite atlas smoke test passed for all 15 slots.\n";
    return EXIT_SUCCESS;
}
