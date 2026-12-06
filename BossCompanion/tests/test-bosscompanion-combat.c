/* Independent async-combat contract: a selected lock is not a running AI.
 * Captured game exposes CutToBattle, IsInBattle and BehaviourTreeOwner.isRunning. */
#define main recall_fixture_main
#include "test-bosscompanion-lifecycle.c"
#undef main
#undef assert
#define assert(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static CabbirdIl2CppTypeV1 t_ai={BW ".NodeCanvas.BehaviourTrees.BehaviourTreeOwner"},t_prop={BW ".AIProperty"};
static CabbirdIl2CppTypeV1 t_system={BW ".ISystem"},t_systems={"System.Collections.Generic.List<" BW ".ISystem>"};
static Method em[]={
 {"get_IsInBattle",&tb,0,0,{NULL},20},{"CutToBattle",&tv,0,0,{NULL},21},
 {"get_ai",&t_ai,0,0,{NULL},22},{"ResumeAI",&tv,0,0,{NULL},23},
 {"get_m_systems",&t_systems,0,0,{NULL},39},{"RemoveSystem",&tv,0,1,{&t_system},42}
};
/* Native system membership is independent of Context.initialized. The battle
 * transition can put a remote system back; readiness must inspect this list again. */
static Method system_list_methods[]={
 {"get_Count",&ti,0,0,{NULL},40},{"get_Item",&t_system,0,1,{&ti},41}
};
static Cls system_list_class={{"System.Collections.Generic.List<" BW ".ISystem>"},system_list_methods,COUNT(system_list_methods)};
static Cls local_skill_class={{BW ".AliveSkillSystem"},NULL,0},local_graph_class={{BW ".AliveGraphSystem"},NULL,0},remote_skill_class={{BW ".RemoteAliveSkillSystem"},NULL,0};
static Obj system_list={&system_list_class,NULL,0},local_skill={&local_skill_class,NULL,0},local_graph={&local_graph_class,NULL,0},remote_skill={&remote_skill_class,NULL,0};
static int remote_present,systems_unavailable,system_reads,remote_removals;
static CabbirdIl2CppTypeV1 t_awaiter={"Cysharp.Threading.Tasks.UniTask.Awaiter"};
static Method tm[]={ {"GetAwaiter",&t_awaiter,0,0,{NULL},30} };
static Method wm[]={ {"get_IsCompleted",&tb,0,0,{NULL},31},{"GetResult",&tv,0,0,{NULL},32} };
static Method rm[]={ {"get_isReady",&tb,0,0,{NULL},29} };
static Cls tc={{"Cysharp.Threading.Tasks.UniTask"},tm,COUNT(tm)},wc={{"Cysharp.Threading.Tasks.UniTask.Awaiter"},wm,COUNT(wm)};
static Obj task={&tc,NULL,0},awaiter={&wc,NULL,0};
static int native_ready,task_done,task_fault,task_results;
static Method am[]={ {"get_isRunning",&tb,0,0,{NULL},24},{"ManualStart",&tv,0,0,{NULL},33},{"StartGraph",&tv,0,0,{NULL},34} };
static Method pm[]={ {"SetTargetEntity",&tv,0,1,{&th},25},{"SetBehaviorTreeTarget",&tv,0,1,{&th},26} };
static Method cm[]={ {"get_aiProperty",&t_prop,0,0,{NULL},27},{"SetLockTarget",&tv,0,1,{&th},28},{"SetTauntTarget",&tv,0,1,{&th},38} };
static Cls ac={{BW ".NodeCanvas.BehaviourTrees.BehaviourTreeOwner"},am,COUNT(am)},pc={{BW ".AIProperty"},pm,COUNT(pm)};
static Obj ai={&ac,NULL,0},prop={&pc,NULL,0};
static int in_battle,has_ai,running,cuts,resumes,sets,manual_starts,graph_starts;
static Obj *lock_target,*ai_target,*tree_target,*taunt_target;
static Obj *bool_box(int n){static Cls bc={{"System.Boolean"},NULL,0};Obj *b=boxed(n);b->klass=&bc;return b;}
static CabbirdIl2CppTypeV1 ts={"System.String"},to={"System.Object"},tf={"System.Reflection.FieldInfo"},tflags={"System.Reflection.BindingFlags"};
static Method ipm[]={{"Parse",&ti,1,1,{&ts},35}};
static Method ftm[]={{"GetField",&tf,0,2,{&ts,&tflags},36}};
static Method fsm[]={{"SetValue",&tv,0,2,{&to,&to},37}};
static Cls string_class={{"System.String"},NULL,0},type_class={{"System.RuntimeType"},ftm,COUNT(ftm)},field_class={{"System.Reflection.RuntimeFieldInfo"},fsm,COUNT(fsm)};
static Obj string_object={&string_class,NULL,0},type_object={&type_class,NULL,0},field_object={&field_class,NULL,0};
static Field tree_id_field={"behaviorTreeTargetEntityId",&ti};
static int native_null_calls,tree_clears;
static CabbirdIl2CppDomainV1 *CABBIRD_CALL test_domain(void){return (void*)&mc;}
static const CabbirdIl2CppAssemblyV1 **CABBIRD_CALL test_assemblies(const CabbirdIl2CppDomainV1 *d,size_t *n){static const CabbirdIl2CppAssemblyV1 *v[1];(void)d;v[0]=(void*)&mc;*n=1;return v;}
static CabbirdIl2CppImageV1 *CABBIRD_CALL test_image(const CabbirdIl2CppAssemblyV1 *a){return (void*)a;}
static Cls *CABBIRD_CALL test_class(const CabbirdIl2CppImageV1 *im,const char *ns,const char *name){(void)im;return !strcmp(ns,"System")&&!strcmp(name,"Int32")?&ic:NULL;}
static Obj *CABBIRD_CALL test_string(const char *text){string_object.link=(Obj*)text;return &string_object;}
static Obj *CABBIRD_CALL test_type_object(const CabbirdIl2CppTypeV1 *type){assert(type==&pc.type);return &type_object;}
static Field *CABBIRD_CALL test_field(Cls *cls,const char *name){return cls==&pc&&!strcmp(name,"behaviorTreeTargetEntityId")?&tree_id_field:find_field(cls,name);}
static Obj *CABBIRD_CALL combat_call(const Method *m,void *self,void **args,Obj **ex){
 *ex=NULL;
 switch(m->op){
 case 20:assert(self==&ent);return bool_box(in_battle);
 case 21:assert(self==&ent);cuts++;return NULL;
 case 22:assert(self==&ent);return has_ai?&ai:NULL;
 case 23:assert(self==&ent);resumes++;return NULL; /* Observed native no-op. */
 case 33:assert(self==&ai);manual_starts++;return NULL;
 case 34:assert(self==&ai);assert(manual_starts);graph_starts++;running=1;return NULL;
 case 24:assert(self==&ai);return bool_box(running);
 case 25:assert(self==&prop);ai_target=args[0];sets++;return NULL;
 case 26:assert(self==&prop);if(!args[0]){native_null_calls++;*ex=&prop;return NULL;}tree_target=args[0];sets++;return NULL;
 case 27:assert(self==&data);return &prop;
 case 28:assert(self==&data);lock_target=args[0];sets++;return NULL;
 case 38:assert(self==&data);taunt_target=args[0];sets++;return NULL;
 case 29:assert(self==&ent);return bool_box(native_ready);
 case 30:assert(self==&task);return &awaiter;
 case 31:assert(self==&awaiter);return bool_box(task_done);
 case 32:assert(self==&awaiter);task_results++;if(task_fault)*ex=&prop;return NULL;
 case 35:assert(!strcmp((const char*)((Obj*)args[0])->link,"0"));return boxed(0);
 case 36:assert(self==&type_object);assert(!strcmp((const char*)((Obj*)args[0])->link,"behaviorTreeTargetEntityId"));return &field_object;
 case 37:assert(self==&field_object&&args[0]==&prop&&((Obj*)args[1])->number==0);tree_target=NULL;tree_clears++;sets++;return NULL;
 case 39:assert(self==&ent);system_reads++;return systems_unavailable?NULL:&system_list;
 case 40:assert(self==&system_list);return boxed(2+remote_present);
 case 41:{assert(self==&system_list);int i=*(int*)args[0];assert(i>=0&&i<2+remote_present);return i==0?&local_skill:i==1?&local_graph:&remote_skill;}
 case 42:assert(self==&ent&&args[0]==&remote_skill&&remote_present);remote_present=0;remote_removals++;return NULL;
 default:return call(m,self,args,ex);
 }
}
int main(void){
 CabbirdIl2CppApiV1 a=api();a.il2cpp_runtime_invoke=combat_call;
  ic.methods=ipm;ic.count=COUNT(ipm);a.il2cpp_domain_get=test_domain;a.il2cpp_domain_get_assemblies=test_assemblies;
  a.il2cpp_assembly_get_image=test_image;a.il2cpp_class_from_name=test_class;a.il2cpp_string_new=test_string;
  a.il2cpp_type_get_object=test_type_object;a.il2cpp_class_get_field_from_name=test_field;ec.methods=em;ec.count=COUNT(em);
 Context c={0};Work w={0};w.a=&a;w.c=&c;w.manager=&mc;
 assert(!combat_ready(&w,&handle));assert(cuts==1&&c.combat_requested&&w.m.state==ST_LOADING&&!w.error[0]);
 release_to(&w,0);assert(!combat_ready(&w,&handle));assert(cuts==1);
 assert(!c.initialized&&c.system_stage==0&&manual_starts==0&&graph_starts==0);
  in_battle=1;c.initialized=1;release_to(&w,0);assert(!combat_ready(&w,&handle));assert(cuts==1&&resumes==0);
 has_ai=1;release_to(&w,0);assert(combat_ready(&w,&handle));assert(running&&resumes==0&&manual_starts==1&&graph_starts==1&&!w.error[0]);
 release_to(&w,0);assert(combat_ready(&w,&handle));assert(cuts==1&&resumes==0&&manual_starts==1&&graph_starts==1);
 /* Resumed combat must retry once per second, never every game frame. */
  in_battle=0;running=0;release_to(&w,0);
  assert(!combat_ready(&w,&handle)&&cuts==2&&w.m.state==ST_LOADING&&!w.error[0]);
  release_to(&w,0);assert(!combat_ready(&w,&handle)&&cuts==2);
  Sleep(1020);release_to(&w,0);assert(!combat_ready(&w,&handle)&&cuts==3&&!w.error[0]);
   release_to(&w,0);assert(!combat_ready(&w,&handle)&&cuts==3);
   in_battle=1;release_to(&w,0);assert(combat_ready(&w,&handle));
  assert(cuts==3&&manual_starts==2&&graph_starts==2&&running&&!w.error[0]);
  int reads_before=system_reads;remote_present=1;release_to(&w,0);
 assert(combat_ready(&w,&handle));assert(system_reads>reads_before&&remote_removals==1&&!remote_present&&c.initialized&&c.system_stage==4);
 assert(cuts==3&&resumes==0&&manual_starts==2&&graph_starts==2&&!w.error[0]);
 systems_unavailable=1;release_to(&w,0);assert(!combat_ready(&w,&handle));assert(strstr(w.error,"entity system collection unavailable"));
 systems_unavailable=0;w.error[0]=0;
 has_ai=0;c.deadline=GetTickCount64()-1;release_to(&w,0);assert(!combat_ready(&w,&handle));assert(w.error[0]);
 w.error[0]=0;release_to(&w,0);dc.methods=cm;dc.count=COUNT(cm);
 assert(combat_target(&w,&data,&handle));assert(sets==4&&taunt_target==&handle&&lock_target==&handle&&ai_target==&handle&&tree_target==&handle);
 release_to(&w,0);assert(combat_target(&w,&data,NULL));assert(sets==8&&!taunt_target&&!lock_target&&!ai_target&&!tree_target&&tree_clears==1&&native_null_calls==0&&!w.error[0]);
 release_to(&w,0);ec.methods=rm;ec.count=COUNT(rm);
 assert(!summon_initialization_ready(&w,&handle)&&!w.error[0]);
 native_ready=1;assert(summon_initialization_ready(&w,&handle));release_to(&w,0);
 c.system_task=&task;assert(!finish_system_task(&w)&&c.system_task==&task&&task_results==0&&!w.error[0]);
 assert(w.root_count==0);task_done=1;assert(finish_system_task(&w)&&!c.system_task&&task_results==1);assert(w.root_count==0);
 c.system_task=&task;task_fault=1;assert(!finish_system_task(&w)&&!c.system_task&&w.error[0]&&task_results==2);assert(w.root_count==0);
 w.error[0]=0;task_fault=0;task_done=0;c.system_task=&task;c.requested=1;c.entity_id=100732;c.owned=&handle;dc.methods=dm;dc.count=COUNT(dm);
 assert(cancel_owned(&w)&&c.removing&&c.removal_pending&&removals==0);release_to(&w,0);
 assert(settle_removal(&w,&handle)&&removals==0);task_done=1;
 assert(settle_removal(&w,&handle)&&removals==1&&!c.removal_pending&&c.removing);release_to(&w,0);
 puts("combat readiness, single activation, actual graph start, no-op resume avoidance, timeout, target propagation, safe null-target clearing, native readiness, async task completion/fault and pending recall passed");return 0;
}
