#define main touch_scenario_main
#include "touch_controls_ui_tests.cpp"
#undef main
struct Rect{int x1,y1,x2,y2;};
Rect visible(lv_obj_t* o){lv_area_t a;lv_obj_get_coords(o,&a);Rect r{a.x1,a.y1,a.x2,a.y2};for(auto*p=lv_obj_get_parent(o);p;p=lv_obj_get_parent(p)){lv_obj_get_coords(p,&a);r={std::max(r.x1,int(a.x1)),std::max(r.y1,int(a.y1)),std::min(r.x2,int(a.x2)),std::min(r.y2,int(a.y2))};}return r;}
bool pannable(lv_obj_t* o){for(auto*p=lv_obj_get_parent(o);p&&p!=g.body;p=lv_obj_get_parent(p))if(lv_obj_has_flag(p,LV_OBJ_FLAG_SCROLLABLE))return true;return false;}
bool action(lv_obj_t* o){if(lv_obj_get_style_border_width(o,0)!=1)return false;for(unsigned i=0;i<lv_obj_get_event_count(o);++i)if(lv_event_dsc_get_cb(lv_obj_get_event_dsc(o,i))==event)return true;return false;}
void collect(lv_obj_t* o,std::vector<lv_obj_t*>&out){if(action(o)){const auto r=visible(o);if(r.x1<=r.x2&&r.y1<=r.y2)out.push_back(o);}for(unsigned i=0;i<lv_obj_get_child_count(o);++i)collect(lv_obj_get_child(o,i),out);}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);UiHooks h{};unsigned checked=0,issues=0;
 for(unsigned which=0;which<=unsigned(Panel::SpellDecision);++which){for(unsigned page=0;page<8;++page){hw_ui_init(&s,h);g.panel=Panel(which);g.noticeOpen=which==unsigned(Panel::Dialogue);std::strcpy(g.noticeText,"A test conversation.");render();if(page){if(g.panel==Panel::Settings){if(page>=3)break;g.settingsPage=page;}else if(g.panel==Panel::Monster){if(page>=3)break;g.monsterInfoPage=page;}else{if(page>=g.contentPages)break;g.bodyScroll=page*g.contentStride;g.body=nullptr;}render();}lv_obj_update_layout(g.root);std::vector<lv_obj_t*> objects;collect(g.root,objects);
 for(auto* o:objects){const auto a=visible(o);const int w=lv_obj_get_width(o),ht=lv_obj_get_height(o);if(!pannable(o)&&(a.y2-a.y1+1<ht-4||a.x2-a.x1+1<w-4)){std::printf("CLIP panel%u at %d,%d size%d,%d visible%d,%d\n",which,int(lv_obj_get_x(o)),int(lv_obj_get_y(o)),w,ht,a.x2-a.x1+1,a.y2-a.y1+1);++issues;}++checked;}
 for(unsigned i=0;i<objects.size();++i)for(unsigned j=i+1;j<objects.size();++j){if(lv_obj_get_parent(objects[i])!=lv_obj_get_parent(objects[j]))continue;const auto a=visible(objects[i]),b=visible(objects[j]);const int x=std::min(a.x2,b.x2)-std::max(a.x1,b.x1)+1,y=std::min(a.y2,b.y2)-std::max(a.y1,b.y1)+1;if(x>2&&y>2){std::printf("OVERLAP panel%u: %d,%d\n",which,x,y);++issues;}}
 }}
 std::printf("AUDITED %u panels, %u visible actions, %u geometry issues\n",unsigned(Panel::SpellDecision)+1,checked,issues);assert(!issues);
}
