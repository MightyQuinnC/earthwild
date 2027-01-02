// Navigation terrain is deliberately abstract; adventure scenery is continuous.
enum class Landscape { Meadow, Forest, Mountain, Desert, Water, Town, Castle, Cave, Dungeon, Toxic };
Landscape landscape_at(unsigned x,unsigned y){
 const auto land=trailLand(x,y);return land==TrailLand::Toxic?Landscape::Toxic:static_cast<Landscape>(land);
}
unsigned landscape_color(Landscape kind){
 const unsigned colors[]={0x7da469,0x346d55,0x788393,0xd5b370,0x497f9b,0xbda378,0x9296ae,0x72645c,0x655578,0x80558f};
 return colors[static_cast<unsigned>(kind)];
}
lv_obj_t* gradient(lv_obj_t* p,int x,int y,int w,int h,unsigned top,unsigned bottom,int radius=0){
 auto* o=box(p,x,y,w,h,top,radius);lv_obj_set_style_bg_grad_color(o,lv_color_hex(bottom),0);lv_obj_set_style_bg_grad_dir(o,LV_GRAD_DIR_VER,0);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);return o;
}
unsigned mix_sky(unsigned a,unsigned b,unsigned step,unsigned total){
 unsigned out=0;for(unsigned shift:{0u,8u,16u}){const unsigned first=(a>>shift)&255,last=(b>>shift)&255;out|=((first*(total-step)+last*step)/total)<<shift;}return out;
}
lv_obj_t* landscape_picture(lv_obj_t* parent,const lv_image_dsc_t* source,int x,int y,unsigned size,unsigned tint=0){
 auto* image=lv_image_create(parent);lv_obj_set_pos(image,x,y);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);if(!source||!source->header.w){safe_image_source(image,nullptr);return image;}safe_image_source(image,source);lv_image_set_pivot(image,0,0);lv_image_set_scale(image,size*256/source->header.w);lv_image_set_antialias(image,false);lv_obj_set_pos(image,x,y);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);
 if(tint){lv_obj_set_style_image_recolor(image,lv_color_hex(0x18283f),0);lv_obj_set_style_image_recolor_opa(image,tint,0);}return image;
}
void scenery(lv_obj_t* p,int height,bool campsite=false){
 const auto local=landscape_at(g.s->world.x,g.s->world.y);
 const auto kind=campsite&&(local==Landscape::Town||local==Landscape::Castle)?Landscape::Meadow:local;
 const unsigned minute=g.s->wallMinute%1440;const bool night=minute<300||minute>=1200;
 const int town=currentTown(*g.s);const unsigned region=town>=0?town:g.s->world.x>=6?1:g.s->world.y>=6?2:0;
 const bool dark=!atHome(*g.s)&&!g.s->world.guardianDefeated[region];
 const bool rain=!night&&((g.s->wallMinute/180+g.s->world.x*3+g.s->world.y)%9==0);
 const auto light=skyLighting(minute,rain,dark);const unsigned sky=light.sky,horizon=light.horizon;
 for(int band=0;band<16;++band){int y=band*height/16;box(p,0,y,W,(band+1)*height/16-y,mix_sky(sky,horizon,band,15));}
 const unsigned moon=light.sun;const unsigned spans[]={12,20,26,30,32,32,30,26,20,12};
 for(unsigned row=0;row<10;++row)box(p,278+(32-spans[row])/2,28+row*3,spans[row],3,moon);
 if(night)for(int i=0;i<13;++i)box(p,12+(i*61)%344,16+(i*29)%105,2,2,0xb1c7d4);
 const unsigned tint=light.tint;
 const bool home=atHome(*g.s)&&!campsite;
 // Retain readable terrain even while the SD image is missing or evicted.
 // This pixel fallback sits beneath the original painting, never over it.
 if(kind==Landscape::Toxic){
  const int ground=height*2/5;
  gradient(p,0,ground,W,height-ground,night?0x40364f:0x795580,night?0x62506c:0xa783a2);
  for(unsigned i=0;i<7;++i){const int x=(i*71+g.s->world.x*17)%int(W),y=ground+16+(i*37)%(std::max(1,height-ground-34));
   box(p,x,y,32,12,night?0x344b40:0x547953);box(p,x+4,y+3,24,5,night?0x668b62:0x8fb27a);
   box(p,(x+39)%int(W),y+14,12,7,night?0x81728d:0xb0a0b9);
  }
 }
 const auto* scene=kind==Landscape::Toxic?art::toxic_landscape():worldSceneImageFrames[home?0:static_cast<unsigned>(kind)];
 landscape_picture(p,scene,0,0,W,tint);
 if(campsite)landscape_picture(p,&campSceneImage,0,kind==Landscape::Water?54:0,W,tint/2);
 if(home)landscape_picture(p,&homeExteriorImage,122,70,124,tint);
 if(rain)for(int i=0;i<28;++i)box(p,(i*53)%366,15+(i*37)%(height-20),1,8,0xacc4cb);
 if(dark&&town>=0&&!campsite&&!boost_hud_visible()&&current_ride()==kNoIndex)hud_label(p,"A town waiting for its light",14,29,320);
}
void animate_position(lv_obj_t* o,int from,int to,bool horizontal){
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,o);lv_anim_set_values(&a,from,to);lv_anim_set_duration(&a,420);lv_anim_set_path_cb(&a,lv_anim_path_ease_in_out);
 lv_anim_set_exec_cb(&a,horizontal?+[](void* p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);}: +[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
}
lv_point_t riding_anchor(const Monster& m){
 // Coordinates in the unchanged 96px monster frames. Aquatic bodies have
 // very different silhouettes: Cogglefin's raised tail is not its back,
 // Bytebat's ears are not its head, and hat stems/crowns are not seats.
 // These calibrated points are compiled data; animation never reads/scans SD.
 struct Seat{unsigned char x,y;};
 static constexpr Seat seats[kSpeciesCount][3]={
  {{48,24},{48,24},{48,24}}, // Dewdrop (not a mount)
  {{48,24},{48,24},{48,24}}, // Spriggle (not a mount)
  {{48,24},{48,24},{48,24}}, // Mossmellow
  {{48,24},{48,24},{48,24}}, // Bellibloom
  {{48,24},{48,24},{48,30}}, // Bramblebuck: below adult antlers
  {{48,24},{48,24},{48,24}}, // Wickwyrm
  {{48,24},{48,29},{48,24}}, // Coalcoat: young forehead
  {{48,24},{48,24},{48,24}}, // Kilnram
  {{48,32},{48,37},{48,27}}, // Abacrab: head / abacus frame
  {{48,34},{48,46},{48,45}}, // Bytebat: between the ears
  {{48,26},{48,26},{48,20}}, // Socktopus: soft head
  {{48,24},{48,24},{48,24}}, // Turnipunk
  {{48,29},{48,31},{48,31}}, // Jellyjester: hat, below its stem
  {{55,36},{56,28},{58,31}}, // Lanternoodle: head, below antennae
  {{52,41},{54,40},{50,55}}, // Cogglefin: actual back, below the raised tail
  {{48,35},{48,24},{48,24}}, // Hushmallow: baby fleece
  {{48,24},{48,24},{48,24}}, // Prismantler
  {{54,43},{49,29},{49,40}}, // Orbitoad: head, below the orbiting pebbles
  {{48,24},{48,24},{48,24}}, // Aurorook
  {{48,24},{48,24},{48,24}}, // Wishmane
  {{48,46},{48,37},{52,32}}, // Nythera: shoulders, not horns or wings
  {{45,31},{48,37},{48,35}}  // Silverdrop: jelly, below the crest
 };
 if(m.species==59)return {48,m.stage==1?52:m.stage==2?47:43};
 if(m.species>=22)return {48,35};
 const auto seat=seats[m.species][std::min(3u,std::max(1u,unsigned(m.stage)))-1];return {seat.x,seat.y};
}
bool rider_image_ready(lv_obj_t* image){
 const auto* source=lv_image_get_src(image);
 if(!source||lv_image_src_get_type(source)!=LV_IMAGE_SRC_VARIABLE)return false;
 const auto* frame=static_cast<const lv_image_dsc_t*>(source);
 return frame->header.w==96&&frame->header.h==96&&frame->data&&frame->data_size;
}
lv_point_t supported_riding_anchor(const Monster& monster,lv_obj_t* image){
 auto seat=riding_anchor(monster);if(!rider_image_ready(image))return seat;
 const auto& frame=*static_cast<const lv_image_dsc_t*>(lv_image_get_src(image));if(frame.header.cf!=LV_COLOR_FORMAT_RGB565A8)return seat;
 const auto opaque=[&](int x,int y){return x>=0&&y>=0&&x<96&&y<96&&frame.data[frame.header.stride*frame.header.h+y*96+x]>=96;};
 if(opaque(seat.x,seat.y))return seat;
 // Existing expression drawings can shift a shoulder by a few pixels. Find
 // nearby solid support once, on the decoded frame, rather than leave the
 // legacy expression rider suspended over an unchanged happy-frame anchor.
 // Prefer a lower seat over a crown/hat stem. Animation only uses the result.
 int best=1<<20;lv_point_t supported=seat;
 for(int dy=-16;dy<=16;++dy)for(int dx=-16;dx<=16;++dx){const int score=dx*dx+dy*dy+(dy<0?9:0);if(score>=best||!opaque(seat.x+dx,seat.y+dy))continue;best=score;supported={seat.x+dx,seat.y+dy};}
 return supported;
}
void position_rider(lv_obj_t* mount){
 if(!g.riderImage||g.riderImage==g.mountedImage)return;
 if(lv_obj_has_flag(mount,LV_OBJ_FLAG_HIDDEN)||!rider_image_ready(mount)||!rider_image_ready(g.riderImage)){
  lv_obj_add_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN);return;
 }
 lv_obj_remove_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN);
 lv_point_t pivot{};lv_image_get_pivot(mount,&pivot);
 const double angle=lv_image_get_rotation(mount)*3.14159265358979323846/1800.0;
 const double x=(g.riderAnchor.x-pivot.x)*lv_image_get_scale_x(mount)/256.0;
 const double y=(g.riderAnchor.y-pivot.y)*lv_image_get_scale_y(mount)/256.0;
 const int seatX=std::lround(lv_obj_get_style_x(mount,0)+lv_obj_get_style_translate_x(mount,0)+pivot.x+x*std::cos(angle)-y*std::sin(angle));
 const int seatY=std::lround(lv_obj_get_style_y(mount,0)+lv_obj_get_style_translate_y(mount,0)+pivot.y+x*std::sin(angle)+y*std::cos(angle));
 // The hero rotates about the seat itself. Breathing, walk lift and jiggle
 // move that point with the mount, even though the hero's lean is subtler.
 const int nextX=seatX-g.riderPivot.x,nextY=seatY-g.riderPivot.y;
 if(lv_obj_get_style_x(g.riderImage,0)!=nextX)lv_obj_set_x(g.riderImage,nextX);
 if(lv_obj_get_style_y(g.riderImage,0)!=nextY)lv_obj_set_y(g.riderImage,nextY);
}
bool mounted_frame_ready(const art::MountedSprite* sprite){
 if(!sprite||!sprite->image)return false;
 const auto& d=*sprite->image;
 return d.data&&d.header.cf==LV_COLOR_FORMAT_RGB565A8&&d.header.stride==sprite->width*2u&&
   d.data_size==sprite->width*sprite->height*3u&&d.header.w==sprite->width&&d.header.h==sprite->height&&
   sprite->width>=96&&sprite->width<=256&&sprite->height>=96&&sprite->height<=256&&
   sprite->originX>=0&&sprite->originY>=0&&sprite->originX+96<=sprite->width&&sprite->originY+96<=sprite->height&&
   sprite->boundsLeft>=0&&sprite->boundsTop>=0&&sprite->boundsRight<=sprite->width&&sprite->boundsBottom<=sprite->height&&
   sprite->boundsLeft<sprite->boundsRight&&sprite->boundsTop<sprite->boundsBottom&&
   sprite->pivotX==48+sprite->originX&&sprite->pivotY==48+sprite->originY;
}
// The old 96px body window keeps its existing scale, center and baseline.
// Additional canvas above/alongside it belongs to the rider, not a reason to
// shrink a large companion or stretch a baby to fill an adult-sized box.
lv_obj_t* mounted_picture(lv_obj_t* parent,const art::MountedSprite& sprite,int size){
 auto* image=lv_image_create(parent);safe_image_source(image,sprite.image);
 lv_image_set_antialias(image,false);lv_image_set_scale(image,size*256/96);
 lv_image_set_pivot(image,sprite.pivotX,sprite.pivotY);
 lv_obj_set_pos(image,(size-96)/2-sprite.originX,(size-96)/2-sprite.originY);
 lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);return image;
}
unsigned companion_scale_margin(unsigned scale){return std::max(3u,(scale*14+999)/1000);}
MountedPlacement mounted_scene_nudge(const art::MountedSprite& sprite,int size,int baseX,int baseY){
 // Compute a placement once for this immutable frame/layout, before it is
 // shown. A tall baby rider can need more headroom than its monster's square;
 // moving the complete pair preserves proportions and does not stretch it.
 struct CachedFit{const lv_image_dsc_t* frame=nullptr;int size=0,x=0,y=0;MountedPlacement placement{};};static CachedFit cached;
 if(cached.frame==sprite.image&&cached.size==size&&cached.x==baseX&&cached.y==baseY)return cached.placement;
 const auto& d=*sprite.image;
 if(d.header.cf!=LV_COLOR_FORMAT_RGB565A8)return {};
 short leftEdges[256]{},rightEdges[256]{};
 for(int y=sprite.boundsTop;y<sprite.boundsBottom;++y){leftEdges[y]=rightEdges[y]=-1;
  for(int x=sprite.boundsLeft;x<sprite.boundsRight;++x)if(d.data[d.header.stride*d.header.h+y*d.header.w+x]>=96){if(leftEdges[y]<0)leftEdges[y]=x;rightEdges[y]=x;}
 }
 const int normalScale=size*256/96;
 struct Profile{int angle,low,high;unsigned margin;double sine,cosine;};
 const Profile profiles[]={
  {80,-7,5,companion_scale_margin(normalScale),.13917310096006544,.99026806874157036},
  {40,-4,3,std::max(1u,(normalScale*8u+999)/1000),.06975647374412530,.99756405025982425},
  {20,-2,2,std::max(1u,(normalScale*4u+999)/1000),.03489949670250097,.99939082701909576},
  {10,-1,1,std::max(1u,(normalScale*2u+999)/1000),.01745240643728351,.99984769515639127},
  {0,0,0,0,0,1}
 };
 struct Turn{double sine,cosine,scale;};
 // All trigonometry is constant. The ESP32 must not evaluate double
 // trigonometry hundreds of times while opening one companion scene.
 for(const auto& profile:profiles){
  double minX=1e6,minY=1e6,maxX=-1e6,maxY=-1e6;
  const double lowScale=(normalScale-int(profile.margin))/256.0,highScale=(normalScale+profile.margin)/256.0;
  const Turn turns[]={{-profile.sine,profile.cosine,lowScale},{-profile.sine,profile.cosine,highScale},{0,1,lowScale},{0,1,highScale},{profile.sine,profile.cosine,lowScale},{profile.sine,profile.cosine,highScale}};
  for(int y=sprite.boundsTop;y<sprite.boundsBottom;++y){if(leftEdges[y]<0)continue;
   for(const auto& turn:turns)for(const int x:{int(leftEdges[y]),int(rightEdges[y])}){
   const double dx=(x-sprite.pivotX)*turn.scale,dy=(y-sprite.pivotY)*turn.scale;
   const double px=baseX+size/2+dx*turn.cosine-dy*turn.sine,py=baseY+size/2+dx*turn.sine+dy*turn.cosine;
    minX=std::min(minX,px);maxX=std::max(maxX,px);minY=std::min(minY,py+profile.low);maxY=std::max(maxY,py+profile.high);
   }
  }
  if(minX>maxX)return {};
  // Native image placement is integral and LVGL rounds source points before
  // the watch transform. Reserve the last half-pixel rather than allowing a
  // nominally fitted toe to round into the footer.
  const int lowerX=int(std::ceil(1.51-minX)),upperX=int(std::floor(W-1.51-maxX));
  const int lowerY=int(std::ceil(23.51-minY)),upperY=int(std::floor(SCENE_H-1.51-maxY));
  if((lowerX>upperX||lowerY>upperY)&&profile.angle)continue;
  const auto fit=[](int lower,int upper){return lower<=upper?std::max(lower,std::min(0,upper)):lower;};
  MountedPlacement placement{{fit(lowerX,upperX),fit(lowerY,upperY)},{profile.angle,profile.low,profile.high,profile.margin}};
  cached={sprite.image,size,baseX,baseY,placement};return placement;
 }
 return {};
}
void constrain_mounted_motion(lv_obj_t* image,unsigned normalScale,int& angle,unsigned& scale,int& lift){
 if(image!=g.mountedImage)return;
 const auto& limit=g.mountedMotion;angle=std::max(-limit.angle,std::min(angle,limit.angle));
 lift=std::max(limit.minimumLift,std::min(lift,limit.maximumLift));
 scale=std::max(normalScale-limit.scaleMargin,std::min(scale,normalScale+limit.scaleMargin));
}
unsigned companion_alpha_at(lv_obj_t* image,const lv_point_t& point,int radius=2,unsigned threshold=64){
 if(!image||lv_obj_has_flag(image,LV_OBJ_FLAG_HIDDEN))return false;
 const auto* source=lv_image_get_src(image);
 if(!source||lv_image_src_get_type(source)!=LV_IMAGE_SRC_VARIABLE)return false;
 const auto& d=*static_cast<const lv_image_dsc_t*>(source);
 if(!d.data||!d.header.w||!d.header.h)return false;
 lv_point_t pivot{};lv_image_get_pivot(image,&pivot);lv_area_t box{};lv_obj_get_coords(image,&box);
 const auto sx=lv_image_get_scale_x(image),sy=lv_image_get_scale_y(image);if(!sx||!sy)return false;
 int x=0,y=0;
 if(!radius){
  // Match pinned LVGL's non-AA software renderer, including its quantized
  // trig and 8-bit source rounding. Double-precision inverse geometry differs
  // by one contour pixel during a scaled/rotated focus transition.
  const int angle=-lv_image_get_rotation(image),dx=point.x-box.x1-pivot.x,dy=point.y-box.y1-pivot.y;
  int sourceX=0,sourceY=0;
  if(!angle){sourceX=dx*65536/int(sx)+pivot.x*256;sourceY=dy*65536/int(sy)+pivot.y*256;}
  else{
   const int low=angle/10,high=low+1,rem=angle-low*10;
   const int sine=((lv_trigo_sin(low)*(10-rem)+lv_trigo_sin(high)*rem)/10)>>(LV_TRIGO_SHIFT-10);
   const int cosine=((lv_trigo_sin(low+90)*(10-rem)+lv_trigo_sin(high+90)*rem)/10)>>(LV_TRIGO_SHIFT-10);
   sourceX=(((cosine*dx-sine*dy)*256/int(sx))>>2)+pivot.x*256;
   sourceY=(((sine*dx+cosine*dy)*256/int(sy))>>2)+pivot.y*256;
  }
  x=(sourceX+128)>>8;y=(sourceY+128)>>8;
 }else{
  const double angle=lv_image_get_rotation(image)*3.14159265358979323846/1800.0;
  const double dx=point.x-box.x1-pivot.x,dy=point.y-box.y1-pivot.y;
  x=std::lround(pivot.x+(dx*std::cos(angle)+dy*std::sin(angle))*256/sx);
  y=std::lround(pivot.y+(-dx*std::sin(angle)+dy*std::cos(angle))*256/sy);
 }
 // A little tolerance around opaque pixels helps a fingertip. Empty atlas
 // padding must pass through to companions behind the featured one.
 const int step=std::max(1,radius);
 for(int yy=y-radius;yy<=y+radius;yy+=step)for(int xx=x-radius;xx<=x+radius;xx+=step){
  if(xx<0||yy<0||xx>=d.header.w||yy>=d.header.h)continue;
  if(d.header.cf==LV_COLOR_FORMAT_RGB565A8){const unsigned offset=d.header.stride*d.header.h+yy*d.header.w+xx;if(offset<d.data_size&&d.data[offset]>=threshold)return d.data[offset];}
  else if(d.header.cf==LV_COLOR_FORMAT_ARGB8888){const unsigned offset=yy*d.header.stride+xx*4+3;if(offset<d.data_size&&d.data[offset]>=threshold)return d.data[offset];}
  else return 255;
 }
 return false;
}
bool companion_overlay_clear(const lv_area_t& area,int margin){
 const auto obstructs=[&](lv_obj_t* image){
  if(!image||lv_obj_has_flag(image,LV_OBJ_FLAG_HIDDEN))return false;
  const auto* source=lv_image_get_src(image);if(!source||lv_image_src_get_type(source)!=LV_IMAGE_SRC_VARIABLE)return false;
  const auto& d=*static_cast<const lv_image_dsc_t*>(source);if(!d.data||d.header.cf!=LV_COLOR_FORMAT_RGB565A8)return false;
  int originX=0,originY=0;for(auto* parent=image;parent&&parent!=g.root;parent=lv_obj_get_parent(parent)){originX+=lv_obj_get_style_x(parent,0);originY+=lv_obj_get_style_y(parent,0);}
  lv_point_t pivot{};lv_image_get_pivot(image,&pivot);const double scale=lv_image_get_scale_x(image)/256.0;if(scale<=0)return false;
  const int x1=std::max(0,int(std::floor(pivot.x+(area.x1-margin-originX-pivot.x)/scale))),x2=std::min(int(d.header.w)-1,int(std::ceil(pivot.x+(area.x2+margin-originX-pivot.x)/scale)));
  const int y1=std::max(0,int(std::floor(pivot.y+(area.y1-margin-originY-pivot.y)/scale))),y2=std::min(int(d.header.h)-1,int(std::ceil(pivot.y+(area.y2+margin-originY-pivot.y)/scale)));
  for(int y=y1;y<=y2;++y)for(int x=x1;x<=x2;++x)if(d.data[d.header.stride*d.header.h+y*d.header.w+x]>=64)return true;
  return false;
 };
 for(unsigned i=0;i<g.petCount;++i)if(obstructs(g.petImages[i]))return false;
 return g.riderImage!=g.mountedImage?!obstructs(g.riderImage):true;
}
int companion_touch_owner(const lv_point_t& point){
 // Resolve visible pixels before generous padding. A foreground atlas's
 // invisible corners must not take a tap on the teammate behind it. Sources
 // are already decoded and pinned by the displayed objects; no asset lookup,
 // allocation, SD access or decoding happens in this input path.
 int visible=-1;unsigned remaining=255,largest=0;bool exactOpaque=false;
 const auto opacity=[&](lv_obj_t* image){return image?companion_alpha_at(image,point,0,1)*lv_obj_get_style_image_opa(image,LV_PART_MAIN)/255:0u;};
 for(int i=int(g.petCount)-1;i>=0;--i){
  if(!g.petTargets[i])continue;
  unsigned alpha=opacity(g.petImages[i]);
  if(g.riderImage!=g.mountedImage&&g.petIndices[i]==g.riderIndex){const auto hero=opacity(g.riderImage);alpha=hero+alpha*(255-hero)/255;}
  exactOpaque|=alpha>=253;
  // A translucent contour or KO portrait must not steal an opaque teammate
  // underneath it. Compare each actor's contribution after front-layer alpha.
  const unsigned contribution=remaining*alpha;
  if(contribution>largest){largest=contribution;visible=i;}
  remaining=remaining*(255-alpha)/255;
  if(!remaining)break;
 }
 // LVGL rounds the endpoints of a scaled scanline. At a sparse outline an
 // inverse point can land one source pixel away. If every exact sample is
 // translucent, prefer the nearest opaque foreground contour; never override
 // an exact opaque pixel of another companion. This reads pinned alpha only.
 if(!exactOpaque){
  for(int i=int(g.petCount)-1;i>=0;--i){
   if(!g.petTargets[i])continue;
   auto* image=g.petImages[i];
   if(image&&lv_obj_get_style_image_opa(image,LV_PART_MAIN)>=253&&companion_alpha_at(image,point,1,253)>=253)return i;
  }
 }
 if(visible>=0)return visible;
 // Near-body taps use a fixed, comfortable rectangle, independent of the
 // breathing/rotation of the picture inside it. Pick one owner for all hit
 // objects so their overlapping transparent padding cannot steal contacts.
 int chosen=-1;std::int64_t nearest=INT64_MAX;
 for(int i=int(g.petCount)-1;i>=0;--i){
  auto* target=g.petTargets[i];if(!target||lv_obj_has_flag(g.petImages[i],LV_OBJ_FLAG_HIDDEN))continue;
  lv_area_t area{};lv_obj_get_coords(target,&area);const auto& body=g.petTouchBodies[i];
  const int x=point.x-area.x1,y=point.y-area.y1;
  if(x<body.x1||x>body.x2||y<body.y1||y>body.y2)continue;
  const std::int64_t dx=x-(body.x1+body.x2)/2,dy=y-(body.y1+body.y2)/2;
  const auto distance=dx*dx+dy*dy;if(distance<nearest){nearest=distance;chosen=i;}
 }
 return chosen;
}
void companion_hit_test(lv_event_t* e){
 auto* hit=lv_event_get_hit_test_info(e);if(!hit||!hit->res)return;
 const int owner=companion_touch_owner(*hit->point);
 hit->res=owner>=0&&g.petTargets[owner]==lv_event_get_current_target(e);
}
lv_point_t fit_companion_hit(lv_obj_t* hit,lv_obj_t* mount,lv_obj_t* hero,int size){
 int left=-8,top=-8,right=size+8,bottom=size+8;
 for(auto* image:{mount,hero}){if(!image||lv_obj_has_flag(image,LV_OBJ_FLAG_HIDDEN))continue;
  const auto* source=static_cast<const lv_image_dsc_t*>(lv_image_get_src(image));if(!source)continue;
  lv_point_t pivot{};lv_image_get_pivot(image,&pivot);
  const double scale=lv_image_get_scale_x(image)/256.0;
  // A static envelope contains every short walk/jiggle pose, including the
  // enlarged image's internal scale/rotation which LVGL's native box omits.
  for(const int rotation:{-80,80}){const double angle=rotation*3.14159265358979323846/1800.0;
   for(const int px:{0,int(source->header.w)})for(const int py:{0,int(source->header.h)}){
    const double dx=(px-pivot.x)*scale*1.02,dy=(py-pivot.y)*scale*1.02;
    const double x=lv_obj_get_style_x(image,0)+pivot.x+dx*std::cos(angle)-dy*std::sin(angle);
    const double y=lv_obj_get_style_y(image,0)+pivot.y+dx*std::sin(angle)+dy*std::cos(angle);
    left=std::min(left,int(std::floor(x))-4);right=std::max(right,int(std::ceil(x))+4);
    top=std::min(top,int(std::floor(y))-8);bottom=std::max(bottom,int(std::ceil(y))+8);
   }
  }
 }
 const int oldX=lv_obj_get_style_x(hit,0),oldY=lv_obj_get_style_y(hit,0);
 lv_obj_set_pos(hit,oldX+left,oldY+top);lv_obj_set_size(hit,right-left,bottom-top);
 lv_obj_set_pos(mount,lv_obj_get_style_x(mount,0)-left,lv_obj_get_style_y(mount,0)-top);
 if(hero&&hero!=mount)lv_obj_set_pos(hero,lv_obj_get_style_x(hero,0)-left,lv_obj_get_style_y(hero,0)-top);
 lv_obj_add_flag(hit,LV_OBJ_FLAG_ADV_HITTEST);lv_obj_add_event_cb(hit,companion_hit_test,LV_EVENT_HIT_TEST,nullptr);
 return {left,top};
}
void draw_companions(bool camp=false){
 const unsigned carrier=camp?kNoIndex:current_ride();const unsigned featured=featuredPartySlot(*g.s);
 const auto position=[&](unsigned slot,unsigned lead){return slot==lead?0:slot<lead?slot+1:slot;};
 for(unsigned depth=1;depth<=g.s->partyCount;++depth){const unsigned rank=depth==g.s->partyCount?0:depth;
  for(unsigned slot=0;slot<g.s->partyCount;++slot){if(position(slot,featured)!=rank)continue;
   const auto idx=g.s->party[slot];const auto& m=g.s->monsters[idx];
   const int size=camp?(rank?96:144):(rank?116:168),x=rank==1?8:rank==2?(camp?264:244):(camp?112:96),y=camp?(rank?184:158):(rank?118:137);
   auto* hit=box(g.scene,x,y,size,size,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_flag(hit,LV_OBJ_FLAG_OVERFLOW_VISIBLE);bind(hit,Command::PetTap,idx);
   const art::MountedSprite* mounted=nullptr;
   if(idx==carrier&&m.hp&&!m.sleeping&&!m.hibernating&&!isEgg(m)&&companion_mood(idx)==art::Mood::Happy){
    const auto* candidate=m.species>=22?art::chapterTwoMounted(m.species,m.stage,g.profileLoaded?g.playerProfile.avatar:0):art::mounted(m.species,m.stage,g.profileLoaded?g.playerProfile.avatar:0,m.sex);
    if(mounted_frame_ready(candidate))mounted=candidate;
   }
   const auto placement=mounted?mounted_scene_nudge(*mounted,size,x,y):MountedPlacement{};
   const auto sceneNudge=placement.delta;
   if(mounted)lv_obj_set_pos(hit,x+sceneNudge.x,y+sceneNudge.y);
   auto* im=mounted?mounted_picture(hit,*mounted,size):companion_picture(hit,idx,0,0,size);track_pet(im,idx);
   lv_point_t hitOffset{};
   if(idx==carrier){
    const int heroSize=size*96/168;
    g.riderIndex=idx;g.riderAnchor=mounted?riding_anchor(m):supported_riding_anchor(m,im);g.riderPivot={48,67};
    if(mounted){g.mountedFrame=mounted;g.mountedImage=g.riderImage=im;g.riderPivot={mounted->pivotX,mounted->pivotY};g.mountedMotion=placement.motion;}
    else {g.riderImage=landscape_picture(hit,art::rider(g.profileLoaded?g.playerProfile.avatar:0),0,0,heroSize);lv_image_set_pivot(g.riderImage,g.riderPivot.x,g.riderPivot.y);position_rider(im);}
   }
   hitOffset=fit_companion_hit(hit,im,idx==carrier?g.riderImage:nullptr,size);
   const unsigned touch=g.petCount-1;g.petTargets[touch]=hit;
   g.petTouchBodies[touch]={-hitOffset.x-8,-hitOffset.y-8,size+7-hitOffset.x,size+7-hitOffset.y};
   if(idx==carrier){g.riderHit=hit;g.riderBodyHit={-hitOffset.x,-hitOffset.y,size-1-hitOffset.x,size-1-hitOffset.y};}
   if(!m.hp){lv_obj_set_style_image_opa(im,110,0);hud_label(hit,"KO",size/2-16-hitOffset.x,8-hitOffset.y,40);}
   if(!rank){g.petImage=im;char info[80];std::snprintf(info,sizeof(info),"%s  Lv %u  HP %u%s",m.nickname,m.level,m.hp,!m.hp?"  KO":"");hud_label(g.scene,info,8,SCENE_H-24,W-16,LV_TEXT_ALIGN_CENTER);}
   if(rank){char hp[48];std::snprintf(hp,sizeof(hp),"HP %u%s",m.hp,!m.hp?"  KO":"");hud_label(g.scene,hp,rank==1?8:274,camp?282:254,86,LV_TEXT_ALIGN_CENTER);}
   if(g.featureTransitionUntil>lv_tick_get()){
    const auto old=position(slot,g.previousFeaturedSlot);int oldX=old==1?8:old==2?(camp?264:244):(camp?112:96),oldY=camp?(old?184:158):(old?118:137);
    animate_position(hit,oldX+sceneNudge.x+hitOffset.x,x+sceneNudge.x+hitOffset.x,true);animate_position(hit,oldY+sceneNudge.y+hitOffset.y,y+sceneNudge.y+hitOffset.y,false);
   }
  }
 }
}
