/* Run the production tracker with observable native targets and skill requests. */
#define main feature_fixture_main
#include "test-bosscompanion-features.c"
#undef main
#undef assert
#define assert(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(43);} } while(0)

static CabbirdIl2CppTypeV1 tai={BW ".AIProperty"},tgraph={BW ".NodeCanvas.BehaviourTrees.BehaviourTreeOwner"};
static CabbirdIl2CppTypeV1 tsystem={BW ".ISystem"},tsystems={"System.Collections.Generic.List<" BW ".ISystem>"};
static CabbirdIl2CppTypeV1 tskillplayer={BW ".SkillPlayer"},tskillproperty={BW ".SkillProperty"};
static CabbirdIl2CppTypeV1 tskill={BW ".SkillProperty.Skill"},tskills={"System.Collections.Generic.List<" BW ".SkillProperty.Skill>"},talivedata={BW ".AliveData"};
static Method tactics_data[COUNT(dm)+5];
static Method tactics_alive[COUNT(am)+1];
static Method tactics_entity[]={
  {"get_IsInBattle",&tb,0,0,{NULL},100},{"get_ai",&tgraph,0,0,{NULL},101},
  {"get_m_systems",&tsystems,0,0,{NULL},102}
};
static Method tactics_graph[]={{"get_isRunning",&tb,0,0,{NULL},103}};
static Method tactics_systems[]={{"get_Count",&ti,0,0,{NULL},104},{"get_Item",&tsystem,0,1,{&ti},105}};
static Method tactics_system[]={{"GetCurrentSkillPlayer",&tskillplayer,0,0,{NULL},106}};
static Method tactics_player[]={{"IsInSkill",&tb,0,0,{NULL},107}};
static Method tactics_property[]={{"get_skills",&tskills,0,0,{NULL},108}};
static Method tactics_skills[]={{"get_Count",&ti,0,0,{NULL},109},{"get_Item",&tskill,0,1,{&ti},110}};
static Method tactics_skill[]={
  {"get_id",&ti,0,0,{NULL},111},{"get_aiCastPriority",&ti,0,0,{NULL},112},
  {"get_isPassive",&tb,0,0,{NULL},113},{"Ready",&tb,0,0,{NULL},114}
};
static Method tactics_utility[]={
  {"CanReleaseSkill",&tb,1,2,{&tskill,&talivedata},115},
  {"CastSkill",&tv,1,3,{&th,&ti,&tb},116}
};
static Method tactics_ai[]={
  {"SetTargetEntity",&tv,0,1,{&th},117},{"SetBehaviorTreeTarget",&tv,0,1,{&th},118}
};
static Cls graph_class={{BW ".NodeCanvas.BehaviourTrees.BehaviourTreeOwner"},tactics_graph,COUNT(tactics_graph)};
static Cls systems_class={{"System.Collections.Generic.List<" BW ".ISystem>"},tactics_systems,COUNT(tactics_systems)};
static Cls system_class={{BW ".AliveSkillSystem"},tactics_system,COUNT(tactics_system)},graph_system_class={{BW ".AliveGraphSystem"},NULL,0};
static Cls player_class={{BW ".SkillPlayer"},tactics_player,COUNT(tactics_player)};
static Cls skill_property_class={{BW ".SkillProperty"},tactics_property,COUNT(tactics_property)};
static Cls skills_class={{"System.Collections.Generic.List<" BW ".SkillProperty.Skill>"},tactics_skills,COUNT(tactics_skills)};
static Cls skill_class={{BW ".SkillProperty.Skill"},tactics_skill,COUNT(tactics_skill)},utility_class={{BW ".SkillUtility"},tactics_utility,COUNT(tactics_utility)};
static Cls ai_class={{BW ".AIProperty"},tactics_ai,COUNT(tactics_ai)};
static Obj graph_obj={&graph_class,NULL,0},systems_obj={&systems_class,NULL,0},system_obj={&system_class,NULL,0},graph_system_obj={&graph_system_class,NULL,0};
static Obj player_obj={&player_class,NULL,0},skill_property_obj={&skill_property_class,NULL,0},skills_obj={&skills_class,NULL,0},ai_obj={&ai_class,NULL,0};
static Obj skill_obj[8];
static int skill_ids[8],skill_priorities[8],skill_passive[8],skill_ready[8],skill_allowed[8],skills_count;
static int owner_lock,skill_busy,skill_reads,cast_count,cast_id,list_reads,target_writes,lock_error,skill_error,unavailable_list;
static int inactive[MAXE],deleting[MAXE];
static Obj *observed_target,*observed_ai_target,*observed_tree_target;
static Obj *CABBIRD_CALL tactics_call(const Method *m,void *self,void **args,Obj **ex){
  *ex=NULL;
  switch(m->op){
  case 1:{int s=slot_of(self);return s<0||!e_present[s]?NULL:&entity_obj[s];}
  case 4:return self==&data_obj[0]?&handle_obj[1]:NULL;
  case 10:return boxed_bool(!inactive[slot_of(self)]);
  case 11:return boxed_bool(deleting[slot_of(self)]);
  case 17:++list_reads;return unavailable_list?NULL:&list_object;
  case 100:case 103:case 119:case 120:return boxed_bool(1);
  case 101:return &graph_obj;
  case 102:return &systems_obj;
  case 104:return boxed(2);
  case 105:return *(int*)args[0]?&graph_system_obj:&system_obj;
  case 106:return skill_busy?&player_obj:NULL;
  case 107:return boxed_bool(skill_busy);
  case 108:return &skills_obj;
  case 109:return boxed(skills_count);
  case 110:++skill_reads;return &skill_obj[*(int*)args[0]];
  case 111:return boxed(skill_ids[((Obj*)self)->number]);
  case 112:return boxed(skill_priorities[((Obj*)self)->number]);
  case 113:if(skill_error==2){*ex=&skills_obj;return NULL;}return boxed_bool(skill_passive[((Obj*)self)->number]);
  case 114:return boxed_bool(skill_ready[((Obj*)self)->number]);
  case 115:if(skill_error){*ex=&skills_obj;return NULL;}return boxed_bool(skill_allowed[((Obj*)args[0])->number]);
  case 116:assert(args[0]==&handle_obj[0]&&*(unsigned char*)args[2]==0);++cast_count;cast_id=*(int*)args[1];return NULL;
  case 117:observed_ai_target=args[0];return NULL;
  case 118:assert(args[0]);observed_tree_target=args[0];return NULL;
  case 121:if(lock_error){*ex=&data_obj[1];return NULL;}return owner_lock>=0?&handle_obj[owner_lock]:NULL;
  case 122:return &ai_obj;
  case 123:observed_target=args[0];++target_writes;return NULL;
  case 124:return &skill_property_obj;
  case 125:return boxed_float(100.0f);
  default:return call(m,self,args,ex);
  }
}
static Cls *CABBIRD_CALL tactics_from_name(const CabbirdIl2CppImageV1 *im,const char *ns,const char *name){
  if(!strcmp(ns,BW)&&!strcmp(name,"SkillUtility"))return &utility_class;
  return from_name(im,ns,name);
}
static void setup(Context *c,Work *w,CabbirdIl2CppApiV1 *a){
  reset_world();box_count=0;memset(inactive,0,sizeof(inactive));memset(deleting,0,sizeof(deleting));
  add_entity(900,1,100,20,0);add_entity(100,1,100,0,0);
  add_entity(501,2,100,2,0);add_entity(502,2,100,22,0);
  memset(c,0,sizeof(*c));InitializeSRWLock(&c->lock);InitializeSRWLock(&c->save_lock);use_core(c);
  c->requested=c->summon_initialized=c->initialized=1;c->system_stage=4;c->entity_id=900;
  c->wanted_config=400070;c->wanted_level=110;c->wanted_owner_id=100;c->attack_scale=1;
  c->owner=&handle_obj[1];c->owned=&handle_obj[0];
  *a=api();a->il2cpp_runtime_invoke=tactics_call;a->il2cpp_class_from_name=tactics_from_name;
  *w=(Work){0};w->c=c;w->a=a;w->manager=&mc;
  owner_lock=-1;skill_busy=skill_reads=cast_count=cast_id=list_reads=target_writes=lock_error=skill_error=unavailable_list=0;
  observed_target=observed_ai_target=observed_tree_target=NULL;skills_count=0;
  for(int i=0;i<8;i++){skill_obj[i]=(Obj){&skill_class,NULL,i};skill_ids[i]=700+i;skill_priorities[i]=1;skill_passive[i]=0;skill_ready[i]=skill_allowed[i]=1;}
}
static void assert_track(Work *w,int target){
  assert(track(w,&handle_obj[1],&data_obj[1]));assert(!w->error[0]&&w->m.state==ST_ACTIVE);
  assert(w->m.target==e_id[target]&&observed_target==&handle_obj[target]&&observed_ai_target==observed_target&&observed_tree_target==observed_target);
  assert(target_writes>0);release_to(w,0);box_count=0;
}
static int cases;
static void check_targets(void){
  Context c;Work w;CabbirdIl2CppApiV1 a;
  setup(&c,&w,&a);assert_track(&w,3);assert(list_reads==1);++cases;
  /* A slightly nearer enemy no longer steals a valid ongoing fight. */
  e_x[2]=21;assert_track(&w,3);assert(list_reads==1);++cases;
  /* The player's explicit lock overrides target retention. */
  owner_lock=2;assert_track(&w,2);assert(list_reads==1);++cases;
  /* Dead, inactive and retiring locks all fall back to a live enemy. */
  e_hp[2]=0;assert_track(&w,3);assert(list_reads==2);++cases;
  e_hp[2]=100;inactive[2]=1;assert_track(&w,3);inactive[2]=0;++cases;
  deleting[2]=1;assert_track(&w,3);deleting[2]=0;++cases;
  e_camp[2]=1;assert_track(&w,3);e_camp[2]=2;++cases;
  /* Keep an existing target through the 35m boundary, but not past 45m. */
  owner_lock=-1;e_x[3]=40;assert_track(&w,3);assert(list_reads==2);++cases;
  e_x[3]=46;assert_track(&w,2);assert(list_reads==3);++cases;
  /* Signed ids remain valid for subsequent lookups. */
  e_id[2]=-501;w.m.target=-501;assert_track(&w,2);++cases;
  /* A vanished target is re-resolved, not kept through a cached handle. */
  e_present[2]=0;e_x[3]=22;assert_track(&w,3);++cases;
  setup(&c,&w,&a);dc.count=COUNT(tactics_data);assert_track(&w,3);dc.count=COUNT(tactics_data)+1;++cases;
  setup(&c,&w,&a);unavailable_list=1;assert(!track(&w,&handle_obj[1],&data_obj[1])&&strstr(w.error,"monster collection unavailable")&&!target_writes);release_to(&w,0);++cases;
  setup(&c,&w,&a);lock_error=1;assert(!track(&w,&handle_obj[1],&data_obj[1])&&strstr(w.error,"get_lockTarget")&&!cast_count);release_to(&w,0);++cases;
}
static void check_skills(void){
  Context c;Work w;CabbirdIl2CppApiV1 a;setup(&c,&w,&a);
  skills_count=4;skill_priorities[0]=1;skill_priorities[1]=3;skill_priorities[2]=3;skill_priorities[3]=9;skill_allowed[3]=0;
  ULONGLONG before=GetTickCount64();assert_track(&w,3);
  assert(cast_count==1&&cast_id==701&&c.skill_cursor==2&&c.next_cast>=before+1000&&c.next_cast<=GetTickCount64()+1000);++cases;
  int reads=skill_reads;assert_track(&w,3);assert(cast_count==1&&skill_reads==reads);++cases;
  c.next_cast=0;assert_track(&w,3);assert(cast_count==2&&cast_id==702&&c.skill_cursor==3);++cases;
  c.next_cast=0;skill_busy=1;reads=skill_reads;before=GetTickCount64();assert_track(&w,3);
  assert(cast_count==2&&skill_reads==reads&&c.next_cast>=before+500&&c.next_cast<=GetTickCount64()+500);++cases;
  c.next_cast=0;skill_busy=0;for(int i=0;i<skills_count;i++)skill_ready[i]=0;before=GetTickCount64();assert_track(&w,3);
  assert(cast_count==2&&c.next_cast>=before+500&&c.next_cast<=GetTickCount64()+500);++cases;
  c.next_cast=0;skill_ready[0]=1;skill_passive[0]=1;assert_track(&w,3);assert(cast_count==2);++cases;
  c.next_cast=0;skill_passive[0]=0;skill_ready[1]=1;skill_allowed[1]=0;assert_track(&w,3);assert(cast_count==3&&cast_id==700);++cases;
  c.next_cast=0;skill_error=1;assert(!track(&w,&handle_obj[1],&data_obj[1])&&strstr(w.error,"CanReleaseSkill")&&cast_count==3);release_to(&w,0);++cases;
  w.error[0]=0;box_count=0;c.next_cast=0;skill_error=2;
  assert(!track(&w,&handle_obj[1],&data_obj[1])&&strstr(w.error,"get_isPassive")&&cast_count==3);release_to(&w,0);++cases;
}
int main(void){
  memcpy(tactics_data,dm,sizeof(dm));
  tactics_data[COUNT(dm)]=(Method){"get_isLocalLogic",&tb,0,0,{NULL},119};
  tactics_data[COUNT(dm)+1]=(Method){"get_isMainControl",&tb,0,0,{NULL},120};
  tactics_data[COUNT(dm)+2]=(Method){"get_aiProperty",&tai,0,0,{NULL},122};
  tactics_data[COUNT(dm)+3]=(Method){"SetLockTarget",&tv,0,1,{&th},123};
  tactics_data[COUNT(dm)+4]=(Method){"get_lockTarget",&th,0,0,{NULL},121};
  /* Separate skill-property getter to retain optional-lock coverage by count. */
  static Method data_methods[COUNT(tactics_data)+1];memcpy(data_methods,tactics_data,sizeof(tactics_data));
  data_methods[COUNT(tactics_data)-1]=(Method){"get_skillProperty",&tskillproperty,0,0,{NULL},124};
  data_methods[COUNT(tactics_data)]=tactics_data[COUNT(tactics_data)-1];
  memcpy(tactics_alive,am,sizeof(am));tactics_alive[COUNT(am)]=(Method){"get_maxHp",&tf,0,0,{NULL},125};
  dc.methods=data_methods;dc.count=COUNT(data_methods);ec.methods=tactics_entity;ec.count=COUNT(tactics_entity);alive_class.methods=tactics_alive;alive_class.count=COUNT(tactics_alive);
  check_targets();check_skills();
  printf("production track targeting / skill cadence: %d cases passed\n",cases);return 0;
}
