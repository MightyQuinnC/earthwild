enum class BattleArt { Strike, Fire, Magic, Ice, Heal, Zap, Poison, Shield };
BattleArt spell_effect(unsigned spell){
 if(spell==1)return BattleArt::Zap;
 if(spell==26)return BattleArt::Poison;
 if(spell==27)return BattleArt::Ice;
 if(spell<kSpellCount&&spellDefinition(spell).effect==SpellEffect::Shield)return BattleArt::Shield;
 if(spell==7||spell==13||spell==19)return BattleArt::Fire;

 if(spell<kSpellCount){const auto effect=spellDefinition(spell).effect;if(effect==SpellEffect::Heal||effect==SpellEffect::PartyHeal)return BattleArt::Heal;if(spell!=0&&spell!=6&&spell!=12)return BattleArt::Magic;}
 return BattleArt::Strike;
}
void fx_animate(lv_obj_t* obj,int from,int to,unsigned duration,lv_anim_exec_xcb_t callback){
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,obj);lv_anim_set_values(&a,from,to);lv_anim_set_duration(&a,duration);lv_anim_set_exec_cb(&a,callback);lv_anim_set_path_cb(&a,lv_anim_path_linear);lv_anim_start(&a);
}
void draw_battle_effects(lv_obj_t* stage){
 if(!g.battleFxUntil||lv_tick_get()>=g.battleFxUntil||needsReplacement(*g.s))return;
 const unsigned remaining=g.battleFxUntil-lv_tick_get(),elapsed=480-std::min(480u,remaining);
 auto* layer=box(stage,0,92,W,213,0);g.battleFxLayer=layer;lv_obj_set_style_bg_opa(layer,LV_OPA_TRANSP,0);lv_obj_remove_flag(layer,LV_OBJ_FLAG_CLICKABLE);
 lv_obj_t* veil=nullptr;
 const auto kind=(g.battleFx&4)?spell_effect(g.battleFxSpell):BattleArt::Strike;
 const unsigned color=kind==BattleArt::Zap?0xffec6e:kind==BattleArt::Poison?0xa4df65:kind==BattleArt::Shield?0x9dbdff:kind==BattleArt::Fire?0xffae57:kind==BattleArt::Ice?0xa8e9ff:kind==BattleArt::Heal?0xb5f2b0:kind==BattleArt::Magic?0xcba9ff:0xffe6b8;
 const bool sameEnemy=(g.panel==Panel::Nearby||g.battleFxSpecies==g.s->battle.enemySpecies);
 if((g.battleFx&1)&&sameEnemy&&g.enemySprite){
  if(elapsed<260){fx_animate(g.enemySprite,elapsed,260,260-elapsed,[](void* p,int32_t t){lv_obj_set_style_translate_x(static_cast<lv_obj_t*>(p),static_cast<int>(std::sin(t*.095)*8*(260-t)/260),0);});}
  lv_obj_set_style_image_recolor(g.enemySprite,lv_color_hex(0xffffff),0);
  if(elapsed<180)fx_animate(g.enemySprite,160*(180-elapsed)/180,0,180-elapsed,[](void* p,int32_t v){lv_obj_set_style_image_recolor_opa(static_cast<lv_obj_t*>(p),v,0);});
 }
 if(g.battleFx&4){
  veil=box(layer,86,12,196,188,color);lv_obj_set_style_bg_opa(veil,35*remaining/480,0);lv_obj_remove_flag(veil,LV_OBJ_FLAG_CLICKABLE);
  fx_animate(veil,35*remaining/480,0,remaining,[](void* p,int32_t v){lv_obj_set_style_bg_opa(static_cast<lv_obj_t*>(p),v,0);});
 }
 if(g.battleFx&4){
  const unsigned effect=kind==BattleArt::Fire?0:kind==BattleArt::Zap?1:kind==BattleArt::Ice?2:kind==BattleArt::Poison?3:kind==BattleArt::Shield?5:4;
  const unsigned frame=std::min(3u,elapsed/120);
  auto* sprite=landscape_picture(layer,art::spell_fx_image(effect,frame),84,8,200);
  if(kind==BattleArt::Magic){lv_obj_set_style_image_recolor(sprite,lv_color_hex(0xc399ff),0);lv_obj_set_style_image_recolor_opa(sprite,100,0);}
  lv_obj_set_user_data(sprite,reinterpret_cast<void*>(std::uintptr_t(effect+1)));
  fx_animate(sprite,elapsed,480,remaining,[](void* object,int32_t age){auto* image=static_cast<lv_obj_t*>(object);const unsigned kind=std::uintptr_t(lv_obj_get_user_data(image))-1;const auto* next=art::spell_fx_image(kind,std::min(3u,unsigned(age)/120));if(lv_image_get_src(image)!=next)lv_image_set_src(image,next);});
 }
 const int centerY=kind==BattleArt::Heal?175:96;
 for(int i=0;i<((g.battleFx&5)?(kind==BattleArt::Strike?3:7):0);++i){
  const int x=92+(i*37)%185,initialY=centerY+(i%3)*17;const int travel=kind==BattleArt::Fire?85:kind==BattleArt::Heal?100:45;const int y=initialY-travel*elapsed/480;
  auto* mote=box(layer,x,y,kind==BattleArt::Ice?9:kind==BattleArt::Fire?8:5,kind==BattleArt::Fire?22:kind==BattleArt::Strike?3:9,color,kind==BattleArt::Magic?5:1);
  lv_obj_remove_flag(mote,LV_OBJ_FLAG_CLICKABLE);
  if(kind==BattleArt::Ice){box(mote,3,-5,3,19,0xe0f9ff);box(mote,-5,3,19,3,0xe0f9ff);lv_obj_add_flag(mote,LV_OBJ_FLAG_OVERFLOW_VISIBLE);}
  if(kind==BattleArt::Fire)box(mote,2,8,4,14,0xffefab,2);
  fx_animate(mote,y,initialY-travel,remaining,[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});
  fx_animate(mote,255*remaining/480,0,remaining,[](void* p,int32_t v){lv_obj_set_style_opa(static_cast<lv_obj_t*>(p),v,0);});
 }
 if((g.battleFx&8)&&sameEnemy){auto* miss=label(layer,"Miss!",134,24,120,Mint);lv_obj_set_style_text_align(miss,LV_TEXT_ALIGN_CENTER,0);}
 if((g.battleFx&1)&&sameEnemy){char damage[24];std::snprintf(damage,sizeof(damage),"-%u",g.battleDamage);const int damageY=32-30*elapsed/480;auto* n=label(layer,damage,144,damageY,100,Cream);lv_obj_set_style_text_align(n,LV_TEXT_ALIGN_CENTER,0);fx_animate(n,damageY,2,remaining,[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});}
 if(g.battleFx&2){auto* edge=box(g.root,8,8,172,82,0);g.battleHurtFrame=edge;lv_obj_set_style_bg_opa(edge,LV_OPA_TRANSP,0);lv_obj_set_style_border_color(edge,lv_color_hex(0xe18587),0);lv_obj_set_style_border_width(edge,5,0);lv_obj_remove_flag(edge,LV_OBJ_FLAG_CLICKABLE);fx_animate(edge,elapsed,480,remaining,[](void* p,int32_t t){const int alpha=t<280?0:t<330?150*(t-280)/50:t<530?150*(530-t)/200:0;lv_obj_set_style_opa(static_cast<lv_obj_t*>(p),alpha,0);});}
}
