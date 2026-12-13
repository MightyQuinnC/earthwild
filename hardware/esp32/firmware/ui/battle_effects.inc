enum class BattleArt { Strike, Fire, Magic, Ice, Heal };
BattleArt spell_effect(unsigned spell){
 if(spell==1||spell==7||spell==13||spell==19)return BattleArt::Fire;
 // The existing wind spells use icy-blue shards and gusts; rules stay unchanged.
 if(spell==4||spell==10||spell==16)return BattleArt::Ice;
 if(spell<kSpellCount){const auto effect=spellDefinition(spell).effect;if(effect==SpellEffect::Heal||effect==SpellEffect::PartyHeal)return BattleArt::Heal;if(spell!=0&&spell!=6&&spell!=12)return BattleArt::Magic;}
 return BattleArt::Strike;
}
void fx_animate(lv_obj_t* obj,int from,int to,unsigned duration,lv_anim_exec_xcb_t callback){
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,obj);lv_anim_set_values(&a,from,to);lv_anim_set_duration(&a,duration);lv_anim_set_exec_cb(&a,callback);lv_anim_set_path_cb(&a,lv_anim_path_ease_out);lv_anim_start(&a);
}
void draw_battle_effects(lv_obj_t* stage){
 if(!g.battleFxUntil||lv_tick_get()>=g.battleFxUntil||needsReplacement(*g.s))return;
 const unsigned remaining=g.battleFxUntil-lv_tick_get();
 auto* layer=box(stage,0,92,W,213,0);g.battleFxLayer=layer;lv_obj_set_style_bg_opa(layer,LV_OPA_TRANSP,0);lv_obj_remove_flag(layer,LV_OBJ_FLAG_CLICKABLE);
 lv_obj_t* veil=nullptr;
 const auto kind=(g.battleFx&4)?spell_effect(g.battleFxSpell):BattleArt::Strike;
 const unsigned color=kind==BattleArt::Fire?0xffae57:kind==BattleArt::Ice?0xa8e9ff:kind==BattleArt::Heal?0xb5f2b0:kind==BattleArt::Magic?0xcba9ff:0xffe6b8;
 const bool sameEnemy=g.battleFxSpecies==g.s->battle.enemySpecies;
 if((g.battleFx&1)&&sameEnemy&&g.enemySprite){
  lv_anim_t shake;lv_anim_init(&shake);lv_anim_set_var(&shake,g.enemySprite);lv_anim_set_values(&shake,0,9);lv_anim_set_duration(&shake,45);lv_anim_set_playback_duration(&shake,45);lv_anim_set_repeat_count(&shake,2);lv_anim_set_exec_cb(&shake,[](void* p,int32_t v){lv_obj_set_style_translate_x(static_cast<lv_obj_t*>(p),v,0);});lv_anim_start(&shake);
  lv_obj_set_style_image_recolor(g.enemySprite,lv_color_hex(0xffffff),0);
  fx_animate(g.enemySprite,160,0,std::min(remaining,240u),[](void* p,int32_t v){lv_obj_set_style_image_recolor_opa(static_cast<lv_obj_t*>(p),v,0);});
 }
 if(g.battleFx&4){
  veil=box(layer,0,0,W,213,color);lv_obj_set_style_bg_opa(veil,35,0);lv_obj_remove_flag(veil,LV_OBJ_FLAG_CLICKABLE);
  fx_animate(veil,35,0,remaining,[](void* p,int32_t v){lv_obj_set_style_bg_opa(static_cast<lv_obj_t*>(p),v,0);});
 }
 const int centerY=kind==BattleArt::Heal?175:96;
 for(int i=0;i<((g.battleFx&5)?(kind==BattleArt::Strike?5:15):0);++i){
  const int x=68+(i*47)%240,y=centerY+(i%3)*17;
  auto* mote=box(layer,x,y,kind==BattleArt::Ice?9:kind==BattleArt::Fire?8:5,kind==BattleArt::Fire?22:kind==BattleArt::Strike?3:9,color,kind==BattleArt::Magic?5:1);
  lv_obj_remove_flag(mote,LV_OBJ_FLAG_CLICKABLE);
  if(kind==BattleArt::Ice){box(mote,3,-5,3,19,0xe0f9ff);box(mote,-5,3,19,3,0xe0f9ff);lv_obj_add_flag(mote,LV_OBJ_FLAG_OVERFLOW_VISIBLE);}
  if(kind==BattleArt::Fire)box(mote,2,8,4,14,0xffefab,2);
  fx_animate(mote,y,y-(kind==BattleArt::Fire?85:kind==BattleArt::Heal?100:45),remaining,[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});
  fx_animate(mote,255,0,remaining,[](void* p,int32_t v){lv_obj_set_style_opa(static_cast<lv_obj_t*>(p),v,0);});
 }
 if((g.battleFx&1)&&sameEnemy){char damage[24];std::snprintf(damage,sizeof(damage),"-%u",g.battleDamage);auto* n=label(layer,damage,144,32,100,Cream);lv_obj_set_style_text_align(n,LV_TEXT_ALIGN_CENTER,0);fx_animate(n,32,2,remaining,[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});}
 if(g.battleFx&2){auto* edge=box(layer,0,0,W,213,0);lv_obj_set_style_bg_opa(edge,LV_OPA_TRANSP,0);lv_obj_set_style_border_color(edge,lv_color_hex(0xe18587),0);lv_obj_set_style_border_width(edge,5,0);lv_obj_remove_flag(edge,LV_OBJ_FLAG_CLICKABLE);fx_animate(edge,150,0,remaining,[](void* p,int32_t v){lv_obj_set_style_opa(static_cast<lv_obj_t*>(p),v,0);});}
}
