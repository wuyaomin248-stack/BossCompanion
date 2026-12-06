/* Exercise the production tracking path, not a second health policy.
 * Native initialization may be pending and combat may be false after death. */
#define main feature_fixture_main
#include "test-bosscompanion-features.c"
#undef main
#undef assert
#define assert(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(42);} } while(0)

static Method tracking_methods[COUNT(dm)+2];
static Method health_methods[COUNT(am)+1];
static CabbirdIl2CppTypeV1 preload_type={BW ".PreloadComponent"};
static Method health_manager_methods[COUNT(em)];
static Method entity_health_methods[]={
  {"get_IsInBattle",&tb,0,0,{NULL},100},
  {"CutToBattle",&tv,0,0,{NULL},101},
  {"get_isReady",&tb,0,0,{NULL},102}
};
static float observed_hp;
static int health_reads,health_error,native_ready,battle_reads,battle_requests,health_removals;
static Obj *CABBIRD_CALL health_call(const Method *m,void *self,void **args,Obj **exception){
  *exception=NULL;
  switch(m->op){
  case 4:return self==&data_obj[0]?&handle_obj[1]:NULL;
  case 7:assert(*(int*)args[0]==900);++health_removals;return NULL;
  case 26:++health_reads;if(health_error){*exception=&data_obj[0];return NULL;}return boxed_float(observed_hp);
  case 100:++battle_reads;return boxed_bool(0);
  case 101:++battle_requests;return NULL;
  case 102:return boxed_bool(native_ready);
  case 103:case 104:return boxed_bool(1);
  case 105:return boxed_float(100.0f);
  default:return call(m,self,args,exception);
  }
}
static void setup_health(Context *c,Work *w,CabbirdIl2CppApiV1 *a){
  reset_world();box_count=0;
  add_entity(900,1,100,0,0);add_entity(100,1,100,0,0);
  health_reads=health_error=battle_reads=battle_requests=health_removals=0;native_ready=1;observed_hp=100;
  memset(c,0,sizeof(*c));InitializeSRWLock(&c->lock);InitializeSRWLock(&c->save_lock);use_core(c);
  c->requested=1;c->entity_id=900;c->wanted_config=400070;c->wanted_level=110;c->wanted_owner_id=100;
  c->owned=&handle_obj[0];c->owner=&handle_obj[1];c->summon_initialized=1;c->deadline=GetTickCount64()+15000;
  *a=api();a->il2cpp_runtime_invoke=health_call;
  *w=(Work){0};w->c=c;w->a=a;w->manager=&mc;
}
static void check_health_dead(float hp){
  Context c;Work w;CabbirdIl2CppApiV1 a;setup_health(&c,&w,&a);observed_hp=hp;
  assert(track(&w,&handle_obj[1],&data_obj[1]));
  assert(!w.error[0]&&c.requested&&c.removing&&w.m.state==ST_REMOVING);
  assert(health_removals==1&&health_reads==1&&battle_reads==0&&battle_requests==0);
  release_to(&w,0);
  /* Removal remains owned until GetEntity confirms it has disappeared. */
  e_present[0]=0;
  assert(track(&w,&handle_obj[1],&data_obj[1]));
  assert(!c.requested&&!c.owned&&!c.owner&&companion_count(&c)==0);
  release_to(&w,0);
}
static void check_health_transition(void){
  Context c;Work w;CabbirdIl2CppApiV1 a;setup_health(&c,&w,&a);
  assert(track(&w,&handle_obj[1],&data_obj[1]));
  assert(!w.error[0]&&c.requested&&!c.removing&&w.m.state==ST_LOADING);
  assert(health_removals==0&&battle_requests==1&&health_reads==1&&w.m.hp==100);
  release_to(&w,0);observed_hp=0;
  assert(track(&w,&handle_obj[1],&data_obj[1]));
  assert(!w.error[0]&&c.removing&&health_removals==1&&battle_requests==1&&health_reads==2);
  release_to(&w,0);
}
static void check_health_read_error(void){
  Context c;Work w;CabbirdIl2CppApiV1 a;setup_health(&c,&w,&a);health_error=1;
  assert(!track(&w,&handle_obj[1],&data_obj[1]));
  assert(strstr(w.error,"managed exception in get_hp")&&c.requested&&!c.removing);
  assert(health_removals==0&&battle_reads==0&&battle_requests==0);
  release_to(&w,0);
}
static void check_health_preload(void){
  Context c;Work w;CabbirdIl2CppApiV1 a;setup_health(&c,&w,&a);
  c.summon_initialized=0;native_ready=0;observed_hp=0;
  assert(track(&w,&handle_obj[1],&data_obj[1]));
  assert(!w.error[0]&&c.requested&&!c.removing&&w.m.state==ST_LOADING);
  assert(health_reads==0&&health_removals==0&&battle_reads==0&&battle_requests==0);
  release_to(&w,0);
}
int main(int argc,char **argv){
  memcpy(tracking_methods,dm,sizeof(dm));
  tracking_methods[COUNT(dm)]=(Method){"get_isLocalLogic",&tb,0,0,{NULL},103};
  tracking_methods[COUNT(dm)+1]=(Method){"get_isMainControl",&tb,0,0,{NULL},104};
  dc.methods=tracking_methods;dc.count=COUNT(tracking_methods);
  memcpy(health_methods,am,sizeof(am));
  health_methods[COUNT(am)]=(Method){"get_maxHp",&tf,0,0,{NULL},105};
  alive_class.methods=health_methods;alive_class.count=COUNT(health_methods);
  ec.methods=entity_health_methods;ec.count=COUNT(entity_health_methods);
  memcpy(health_manager_methods,em,sizeof(em));
  for(size_t i=0;i<COUNT(health_manager_methods);i++)
    if(!strcmp(health_manager_methods[i].name,"GetPreloadComponent"))health_manager_methods[i].ret=&preload_type;
  mc.methods=health_manager_methods;mc.count=COUNT(health_manager_methods);
  const char *only=argc>1?argv[1]:"";int cases=0;
  if(!only[0]||!strcmp(only,"dead")){check_health_dead(0);++cases;}
  if(!only[0]||!strcmp(only,"negative")){check_health_dead(-1);++cases;}
  if(!only[0]||!strcmp(only,"transition")){check_health_transition();++cases;}
  if(!only[0]||!strcmp(only,"read-error")){check_health_read_error();++cases;}
  if(!only[0]||!strcmp(only,"preload")){check_health_preload();++cases;}
  assert(cases>0);
  printf("production track health-before-combat: %d cases passed\n",cases);
  return 0;
}
