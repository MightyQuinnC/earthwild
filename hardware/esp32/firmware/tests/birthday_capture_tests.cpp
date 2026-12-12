#include "../web/birthday_capture.hpp"
#include <cstdio>
#include <cstdlib>
namespace {
unsigned checks=0,draws=0,restores=0,flushes=0;
bool sized=true,tileWorks=true,hasDisplay=true;
std::uint32_t width=368,height=1001,lastOffset=0;
lv_display_t display;
void check(bool value,const char* label){++checks;if(!value){std::fprintf(stderr,"FAIL %s\n",label);std::exit(1);}}
}
lv_display_t* lv_display_get_default(){return hasDisplay?&display:nullptr;}
void lv_refr_now(lv_display_t* target){check(target==&display,"flush uses actual display");++flushes;}
namespace hearthwild {
bool hw_ui_birthday_size(std::uint32_t& w,std::uint32_t& h){w=width;h=height;return sized;}
bool hw_ui_birthday_render_tile(std::uint32_t offset){++draws;lastOffset=offset;return tileWorks;}
void hw_ui_birthday_export_end(){++restores;}
}
int main(){
 hw::BirthdayCapture capture;
 check(!capture.active()&&!capture.tile(0),"no tile without begin");
 check(capture.begin()==1001&&capture.active(),"valid complete height locks renderer");
 check(capture.begin()==0&&capture.active(),"second begin cannot unlock original capture");
 check(!capture.tile(400)&&draws==0,"skip rejected before any render");
 check(capture.tile(0)&&lastOffset==0,"first tile");
 check(!capture.tile(0)&&draws==1,"repeat tile rejected");
 check(capture.tile(400)&&capture.tile(800)&&lastOffset==800,"all panorama tiles sequential");
 check(!capture.tile(1001)&&!capture.tile(1200),"no tile after final row");
 capture.end();check(!capture.active()&&restores==1&&flushes==4,"end synchronously restores UI");
 capture.end();check(restores==1,"end idempotent");
 height=400;check(capture.begin()==400,"one-screen card");tileWorks=false;
 check(!capture.tile(0)&&capture.active(),"read failure stays locked until explicit cleanup");
 capture.end();check(!capture.active()&&restores==2,"failed render can restore");tileWorks=true;
 for(unsigned reason=0;reason<4;++reason){
  width=reason==0?367:368;height=reason==1?0:reason==2?0xffffffffu:400;sized=reason!=3;
  check(capture.begin()==0&&!capture.active(),"invalid dimensions or unavailable party never lock");
 }
 width=368;height=400;sized=true;hasDisplay=false;
 check(capture.begin()==0&&!capture.active(),"missing display not exported");hasDisplay=true;
 check(capture.begin()==400,"recover after display returns");hasDisplay=false;
 check(!capture.tile(0),"lost display fails cleanly");capture.end();
 check(!capture.active()&&restores==3,"lost display still ends transaction");
 std::printf("birthday renderer capture: %u checks passed\n",checks);
}
