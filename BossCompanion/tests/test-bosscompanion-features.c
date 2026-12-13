/* 0.1.8 feature contracts: batch dispatch, ATK scaling, aggro targeting.
 * Observations are values the game would return: the dispatch table, the
 * native ATK property read-back and the native taunt setter. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "production-under-test.h"

struct CabbirdIl2CppTypeV1 { const char *name; };
struct CabbirdMethodInfoV1 { const char *name; const CabbirdIl2CppTypeV1 *ret; unsigned stat,argc; const CabbirdIl2CppTypeV1 *params[3]; int op; };
struct CabbirdFieldInfoV1 { const char *name; CabbirdIl2CppTypeV1 *type; unsigned flags; };
struct CabbirdIl2CppClassV1 { CabbirdIl2CppTypeV1 type; const Method *methods; size_t count; };
struct CabbirdIl2CppObjectV1 { Cls *klass; Obj *link; int number; };
static CabbirdIl2CppTypeV1 ti={"System.Int32"},tv={"System.Void"},th={HANDLE},tb={"System.Boolean"},tf={"System.Single"};
static CabbirdIl2CppTypeV1 te={BW ".Entity"},tbase={BW ".BaseData"},tcamp={BW ".ECampType"},tpos={"UnityEngine.Vector3"};
static CabbirdIl2CppTypeV1 tprop={BW ".BattlePropertyData"},tatk={BW ".EBattlePropertyType"},talive={BW ".AliveProperty"};
static CabbirdIl2CppTypeV1 tlist={"System.Collections.Generic.List<" HANDLE ">"};
static Method hm[]={ {"get_entity",&te,0,0,{NULL},1} };
static Method dm[]={
  {"get_entityId",&ti,0,0,{NULL},2},{"get_configId",&ti,0,0,{NULL},3},{"get_level",&ti,0,0,{NULL},8},
  {"get_owner",&th,0,0,{NULL},4},{"get_IsWorldMonster",&tb,0,0,{NULL},9},
  {"get_active",&tb,0,0,{NULL},10},{"get_isWaitDelete",&tb,0,0,{NULL},11},
  {"get_tauntTarget",&th,0,0,{NULL},12},{"SetTauntTarget",&tv,0,1,{&th},13},
  {"GetPosition",&tpos,0,0,{NULL},14},{"get_campType",&tcamp,0,0,{NULL},15},{"get_aliveProperty",&talive,0,0,{NULL},16}
};
static Method em[]={
  {"GetEntity",&th,1,1,{&ti},5},{"GetPreloadComponent",&th,1,1,{&ti},6},
  {"RemoveEntityWithEntityId",&tv,1,1,{&ti},7},{"GetAllMonsters",&tlist,1,0,{NULL},17}
};
static Method pm[]={
  {"get_baseValue",&tf,0,0,{NULL},20},{"get_externalExtraValue",&tf,0,0,{NULL},21},
  {"SetExternalExtraValue",&tv,0,1,{&tf},22}
};
static Method lm[]={ {"get_Count",&ti,0,0,{NULL},23},{"get_Item",&th,0,1,{&ti},24} };
static Method am[]={ {"GetBattlePropertyData",&tprop,0,1,{&ti},25},{"get_hp",&tf,0,0,{NULL},26} };
static Method enm[]={ {"IsEnemy",&tb,1,2,{&tcamp,&tcamp},27} };
static Cls hc={{HANDLE},hm,COUNT(hm)},dc={{BW ".MonsterData"},dm,COUNT(dm)},ec={{BW ".Entity"},NULL,0};
static Cls ic={{"System.Int32"},NULL,0},mc={{BW ".EntityManager"},em,COUNT(em)};
static Cls prop_class={{BW ".BattlePropertyData"},pm,COUNT(pm)};
static Cls list_class={{"System.Collections.Generic.List<" HANDLE ">"},lm,COUNT(lm)};
static Cls alive_class={{BW ".AliveProperty"},am,COUNT(am)};
static Cls atk_class={{BW ".EBattlePropertyType"},NULL,0};
static Cls camp_class={{BW ".ECampType"},NULL,0};
static Cls lock_class={{BW ".LockUtility"},enm,COUNT(enm)};
static Cls pos_class={{"UnityEngine.Vector3"},NULL,0};
static Cls value_class={{"System.ValueType"},NULL,0};

#define MAXE 8
static Obj handle_obj[MAXE],entity_obj[MAXE],data_obj[MAXE],alive_obj[MAXE],pos_obj[MAXE];
static int e_id[MAXE],e_hp[MAXE],e_camp[MAXE],e_present[MAXE],e_x[MAXE],e_z[MAXE],e_taunt[MAXE];
static int e_count,e_taunt_set,e_taunt_set_id;
static float atk_template=100.0f,atk_extra=0.0f;
static int atk_writes;
static Obj boxes[512];
static int box_count;
static Field data_field={"data",&tbase,0};
static Field pos_fields[3]={{"x",&tf,0},{"y",&tf,0},{"z",&tf,0}};
static Field atk_field={"ATK",&tatk,0x40};
static Obj prop_object={&prop_class,NULL,0};
static Obj list_object={&list_class,NULL,0};

static Obj *boxed(int n){assert(box_count<(int)COUNT(boxes));Obj *b=&boxes[box_count++];*b=(Obj){&ic,NULL,n};return b;}
static Obj *boxed_bool(int n){static Cls bc={{"System.Boolean"},NULL,0};Obj *b=boxed(n);b->klass=&bc;return b;}
static Obj *boxed_float(float v){static Cls fc={{"System.Single"},NULL,0};Obj *b=boxed(0);b->klass=&fc;memcpy(&b->number,&v,4);return b;}
static Obj *boxed_camp(int v){Obj *b=boxed(v);b->klass=&camp_class;return b;}
static int slot_of(Obj *o){for(int i=0;i<e_count;i++)if(o==&handle_obj[i]||o==&entity_obj[i]||o==&data_obj[i]||o==&alive_obj[i]||o==&pos_obj[i])return i;return -1;}
static int slot_of_id(int id){for(int i=0;i<e_count;i++)if(e_id[i]==id)return i;return -1;}

static Cls *CABBIRD_CALL object_class(Obj *o){return o->klass;}
static Cls *CABBIRD_CALL parent(Cls *k){return k==&camp_class?&value_class:NULL;}
static CabbirdIl2CppTypeV1 *CABBIRD_CALL class_type(Cls *k){return &k->type;}
static const char *CABBIRD_CALL type_name(const CabbirdIl2CppTypeV1 *t){return t->name;}
static void CABBIRD_CALL no_free(void *p){(void)p;}
static void *CABBIRD_CALL unbox(Obj *o){return &o->number;}
static Root CABBIRD_CALL keep_object(Obj *o,bool pin){(void)pin;return o;}
static Obj *CABBIRD_CALL get_object(Root r){return (Obj*)r;}
static void CABBIRD_CALL free_object(Root r){(void)r;}
static const Method *CABBIRD_CALL next_method(Cls *k,void **it){size_t i=(size_t)*it;if(i>=k->count)return NULL;*it=(void*)(i+1);return &k->methods[i];}
static const char *CABBIRD_CALL method_name(const Method *m){return m->name;}
static uint32_t CABBIRD_CALL method_count(const Method *m){return m->argc;}
static uint32_t CABBIRD_CALL method_flags(const Method *m,uint32_t *impl){*impl=0;return m->stat?0x10:0;}
static const CabbirdIl2CppTypeV1 *CABBIRD_CALL method_return(const Method *m){return m->ret;}
static const CabbirdIl2CppTypeV1 *CABBIRD_CALL method_param(const Method *m,uint32_t i){assert(i<m->argc);return m->params[i];}
static Field *CABBIRD_CALL find_field(Cls *k,const char *name){
  if(k==&ec&&!strcmp(name,"data"))return &data_field;
  if(k==&atk_class&&!strcmp(name,"ATK"))return &atk_field;
  if(k==&pos_class)for(int i=0;i<3;i++)if(!strcmp(pos_fields[i].name,name))return &pos_fields[i];
  return NULL;
}
static uint32_t CABBIRD_CALL field_flags(Field *f){return f->flags;}
static CabbirdIl2CppTypeV1 *CABBIRD_CALL field_type(Field *f){return f->type;}
static void CABBIRD_CALL field_value(Obj *o,Field *f,void *out){
  if(f==&data_field){*(Obj**)out=o->link;return;}
  int s=slot_of(o);
  for(int i=0;i<3;i++)if(f==&pos_fields[i]){float v=0;if(i==0)v=(float)e_x[s];else if(i==2)v=(float)e_z[s];*(float*)out=v;return;}
  abort();
}
static void CABBIRD_CALL static_value(Field *f,void *out){assert(f==&atk_field);*(int*)out=7;}
static Obj *CABBIRD_CALL call(const Method *m,void *self,void **args,Obj **exception){
  *exception=NULL;
  switch(m->op){
  case 1:{int s=slot_of(self);return s<0?NULL:&entity_obj[s];}
  case 2:return boxed(e_id[slot_of(self)]);
  case 3:return boxed(400070);
  case 4:return NULL;
  case 5:{int id=*(int*)args[0];int s=slot_of_id(id);return s<0||!e_present[s]?NULL:&handle_obj[s];}
  case 6:return NULL;
  case 7:return NULL;
  case 8:return boxed(110);
  case 9:return boxed_bool(0);
  case 10:return boxed_bool(1);
  case 11:return boxed_bool(0);
  case 12:{int s=slot_of(self);return e_taunt[s]>=0?&handle_obj[e_taunt[s]]:NULL;}
  case 13:{int s=slot_of(self);e_taunt_set=1;e_taunt_set_id=args[0]?e_id[slot_of((Obj*)args[0])]:0;e_taunt[s]=args[0]?slot_of((Obj*)args[0]):-1;return NULL;}
  case 14:{int s=slot_of(self);return &pos_obj[s];}
  case 15:return boxed_camp(e_camp[slot_of(self)]);
  case 16:{int s=slot_of(self);return &alive_obj[s];}
  case 17:return &list_object;
  case 20:return boxed_float(atk_template+atk_extra);
  case 21:return boxed_float(atk_extra);
  case 22:memcpy(&atk_extra,args[0],4);++atk_writes;return NULL;
  case 23:return boxed(e_count);
  case 24:{int i=*(int*)args[0];assert(i>=0&&i<e_count);return &handle_obj[i];}
  case 25:return &prop_object;
  case 26:return boxed_float((float)e_hp[slot_of(self)]);
  case 27:{int a=*(int*)args[0],b=*(int*)args[1];return boxed_bool(a!=b);}
  default:abort();
  }
}
static CabbirdIl2CppDomainV1 *CABBIRD_CALL domain(void){return (void*)&mc;}
static const CabbirdIl2CppAssemblyV1 **CABBIRD_CALL assemblies(const CabbirdIl2CppDomainV1 *d,size_t *n){static const CabbirdIl2CppAssemblyV1 *v[1];(void)d;v[0]=(void*)&mc;*n=1;return v;}
static CabbirdIl2CppImageV1 *CABBIRD_CALL image(const CabbirdIl2CppAssemblyV1 *a){return (void*)a;}
static Cls *CABBIRD_CALL from_name(const CabbirdIl2CppImageV1 *im,const char *ns,const char *name){
  (void)im;if(strcmp(ns,BW))return NULL;
  if(!strcmp(name,"EntityManager"))return &mc;
  if(!strcmp(name,"EBattlePropertyType"))return &atk_class;
  if(!strcmp(name,"LockUtility"))return &lock_class;
  return NULL;
}
static CabbirdIl2CppApiV1 api(void){
  CabbirdIl2CppApiV1 a={0};a.il2cpp_object_get_class=object_class;a.il2cpp_class_get_parent=parent;a.il2cpp_class_get_type=class_type;
  a.il2cpp_type_get_name=type_name;a.il2cpp_free=no_free;a.il2cpp_object_unbox=unbox;
  a.il2cpp_gchandle_new=keep_object;a.il2cpp_gchandle_get_target=get_object;a.il2cpp_gchandle_free=free_object;
  a.il2cpp_class_get_methods=next_method;a.il2cpp_method_get_name=method_name;a.il2cpp_method_get_param_count=method_count;
  a.il2cpp_method_get_flags=method_flags;a.il2cpp_method_get_return_type=method_return;a.il2cpp_method_get_param=method_param;
  a.il2cpp_class_get_field_from_name=find_field;a.il2cpp_field_get_flags=field_flags;a.il2cpp_field_get_type=field_type;
  a.il2cpp_field_get_value=field_value;a.il2cpp_field_static_get_value=static_value;a.il2cpp_runtime_invoke=call;
  a.il2cpp_domain_get=domain;a.il2cpp_domain_get_assemblies=assemblies;a.il2cpp_assembly_get_image=image;a.il2cpp_class_from_name=from_name;
  return a;
}

static int groups;
static int logged;
static void CABBIRD_CALL fake_log(void *user,uint32_t level,CabbirdStringViewV1 message){(void)user;(void)level;(void)message;++logged;}
static CabbirdCoreServiceV1 core_service;
static void use_core(Context *c){core_service.log=fake_log;c->core=&core_service;}
static void reset_world(void){
  e_count=0;e_taunt_set=0;e_taunt_set_id=0;
  for(int i=0;i<MAXE;i++){
    handle_obj[i]=(Obj){&hc,&entity_obj[i],i};entity_obj[i]=(Obj){&ec,&data_obj[i],i};data_obj[i]=(Obj){&dc,NULL,i};
    alive_obj[i]=(Obj){&alive_class,NULL,i};pos_obj[i]=(Obj){&pos_class,NULL,i};
    e_id[i]=0;e_hp[i]=0;e_camp[i]=0;e_present[i]=0;e_x[i]=0;e_z[i]=0;e_taunt[i]=-1;
  }
}
static int add_entity(int id,int camp,int hp,int x,int z){
  int i=e_count++;e_id[i]=id;e_camp[i]=camp;e_hp[i]=hp;e_present[i]=1;e_x[i]=x;e_z[i]=z;e_taunt[i]=-1;return i;
}
static void check_batch(void){
  Context c={0};InitializeSRWLock(&c.lock);InitializeSRWLock(&c.save_lock);
  c.started=1;c.bindings_ready=1;c.batch_count=2;c.count=1;c.sources[0].row.config=400070;
  Context *first=prepare_companion(&c,0),*second=prepare_companion(&c,1);
  assert(first==&c&&second!=&c&&second->parent==&c);
  second->requested=1;second->entity_id=555;
  assert(companion_at(&c,0)==&c&&companion_at(&c,1)==second);
  assert(companion_count(&c)==1);
  assert(first->entity_id==0&&second->entity_id==555);
  assert(&first->owned!=&second->owned&&&first->system_task!=&second->system_task);
  assert(first->sources[0].row.config==400070&&second->sources[0].row.config==400070);
  Context *third=prepare_companion(&c,2),*fourth=prepare_companion(&c,3);
  assert(third&&fourth&&third!=fourth&&third!=second);
  second->requested=1;third->requested=1;fourth->requested=1;first->requested=1;
  assert(companion_count(&c)==4);
  for(int slot=4;slot<8;slot++){
    Context *next=prepare_companion(&c,slot);assert(next&&next->parent==&c&&next->slot==slot);
    assert(next->sources[0].row.config==400070&&!next->owned&&!next->system_task);next->requested=1;
  }
  assert(companion_count(&c)==8&&!prepare_companion(&c,8)&&!prepare_companion(&c,-1));
  for(int slot=1;slot<8;slot++)HeapFree(GetProcessHeap(),0,companion_at(&c,slot));
  ++groups;
}
static void check_attack_scale(void){
  reset_world();
  add_entity(900,1,100,0,0);
  Context c={0};InitializeSRWLock(&c.lock);InitializeSRWLock(&c.save_lock);
  c.attack_scale=10;c.entity_id=900;use_core(&c);
  CabbirdIl2CppApiV1 a=api();Work w={0};w.a=&a;w.c=&c;w.manager=&mc;
  atk_template=100.0f;atk_extra=0.0f;atk_writes=0;
  assert(apply_attack_scale(&w,&alive_obj[0]));
  /* A 10x multiplier leaves the external extra at nine times the template. */
  assert(atk_writes==1&&atk_extra==900.0f);
  assert(apply_attack_scale(&w,&alive_obj[0]));
  /* The native base already contains that extra, so the next tick must not
   * compound it a second time. */
  assert(atk_writes==1&&atk_extra==900.0f);
  c.attack_scale=2;assert(apply_attack_scale(&w,&alive_obj[0]));
  assert(atk_writes==2&&atk_extra==100.0f);
  c.attack_scale=1;assert(apply_attack_scale(&w,&alive_obj[0]));
  assert(atk_writes==3&&atk_extra==0.0f);
  c.attack_scale=0;w.error[0]=0;
  assert(!apply_attack_scale(&w,&alive_obj[0])&&strstr(w.error,"1..100"));
  /* The native template attribute is finalized after the summon; the
   * multiplier must follow the finalized value without compounding. */
  atk_template=2041.7f;atk_extra=0.0f;c.attack_scale=10;w.error[0]=0;
  assert(apply_attack_scale(&w,&alive_obj[0]));
  float stale=atk_extra;
  assert(stale>2041.7f*8.9f&&stale<2041.7f*9.1f);
  atk_template=20417.0f;w.error[0]=0;
  assert(apply_attack_scale(&w,&alive_obj[0]));
  assert(atk_extra>stale*9.9f&&atk_extra<20417.0f*9.1f);
  ++groups;
}
static void check_aggro_restore(void){
  reset_world();
  int enemy=add_entity(500,2,100,0,0),boss=add_entity(900,1,100,0,0),player=add_entity(100,1,100,0,0);
  Context c={0};InitializeSRWLock(&c.lock);InitializeSRWLock(&c.save_lock);
  CabbirdIl2CppApiV1 a=api();Work w={0};w.a=&a;w.c=&c;w.manager=&mc;
  e_taunt[enemy]=player;
  Threat t={0};t.handle=keep_object(&handle_obj[enemy],false);t.previous=keep_object(&handle_obj[player],false);
  t.entity=e_id[enemy];t.boss=e_id[boss];
  c.threats[0]=t;
  e_taunt[enemy]=boss;
  assert(release_threat(&w,&c.threats[0]));
  assert(e_taunt_set&&e_taunt_set_id==e_id[player]);
  assert(!c.threats[0].handle&&!c.threats[0].previous);
  e_taunt_set=0;e_taunt[enemy]=player;
  Threat t2={0};t2.handle=keep_object(&handle_obj[enemy],false);t2.previous=keep_object(&handle_obj[player],false);
  t2.entity=e_id[enemy];t2.boss=e_id[boss];
  c.threats[0]=t2;
  assert(release_threat(&w,&c.threats[0]));
  assert(!e_taunt_set);
  e_taunt_set=0;e_taunt[enemy]=boss;e_present[player]=0;
  Threat t3={0};t3.handle=keep_object(&handle_obj[enemy],false);t3.previous=keep_object(&handle_obj[player],false);
  t3.entity=e_id[enemy];t3.boss=e_id[boss];
  c.threats[0]=t3;
  assert(release_threat(&w,&c.threats[0]));
  assert(e_taunt_set&&e_taunt_set_id==0);
   /* Entity ids are signed in this runtime; a live negative-id previous target
    * must be restored just like a positive one, rather than silently cleared. */
   e_present[player]=1;e_id[player]=-101;e_taunt[enemy]=boss;e_taunt_set=0;
   Threat t4={0};t4.handle=keep_object(&handle_obj[enemy],false);t4.previous=keep_object(&handle_obj[player],false);
   t4.entity=e_id[enemy];t4.boss=e_id[boss];c.threats[0]=t4;
   assert(release_threat(&w,&c.threats[0]));
   assert(e_taunt_set&&e_taunt_set_id==-101);
   e_id[player]=100;
  ++groups;
}
static void check_aggro_choice(void){
  reset_world();
  add_entity(500,2,100,10,0);
  int close_boss=add_entity(900,1,100,12,0);
  int distant_boss=add_entity(901,1,100,40,0);
  Context c={0};InitializeSRWLock(&c.lock);InitializeSRWLock(&c.save_lock);
  c.draw_aggro=1;
  Context *boss=prepare_companion(&c,1);
  boss->requested=1;boss->initialized=1;boss->entity_id=e_id[close_boss];
  Context *boss2=prepare_companion(&c,2);
  boss2->requested=1;boss2->initialized=1;boss2->entity_id=e_id[distant_boss];
  CabbirdIl2CppApiV1 a=api();Work w={0};w.a=&a;w.c=&c;w.manager=&mc;
  CabbirdStatusV1 r=update_aggro(&w,&a);
  assert(OK(r)&&!w.error[0]);
  /* The nearest living companion inside 35m receives the taunt. */
  assert(e_taunt_set&&e_taunt_set_id==e_id[close_boss]);
  assert(has_threats(&c)&&c.threats[0].boss==e_id[close_boss]);
  /* A dead companion must not receive the taunt. */
  e_taunt_set=0;e_hp[close_boss]=0;
  r=update_aggro(&w,&a);
  assert(OK(r)&&!w.error[0]);
  assert(e_taunt_set&&e_taunt_set_id==e_id[distant_boss]);
  ++groups;
}
int main(int argc,char **argv){
  const char *only=argc>1?argv[1]:"";
  if(!strcmp(only,"batch")||!only[0])check_batch();
  if(!strcmp(only,"scale")||!only[0])check_attack_scale();
  if(!strcmp(only,"restore")||!only[0])check_aggro_restore();
  if(!strcmp(only,"choice")||!only[0])check_aggro_choice();
  printf("0.1.8 feature contracts: %d groups passed\n",groups);
  return 0;
}
