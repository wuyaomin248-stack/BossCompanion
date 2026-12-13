/* Observed startup failure: game-ready ran before gameplay metadata arrived.
 * Recovery must run without a click, remain read-only, and preserve real errors. */
#define main lifecycle_fixture_main
#include "test-bosscompanion-lifecycle.c"
#undef main
#undef assert
#define assert(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static int metadata_loaded, runtime_calls, logged;
static CabbirdIl2CppApiV1 live_api;
static CabbirdIl2CppDomainV1 *CABBIRD_CALL domain(void){return (void*)&mc;}
static const CabbirdIl2CppAssemblyV1 **CABBIRD_CALL assemblies(const CabbirdIl2CppDomainV1 *d,size_t *n){
    static const CabbirdIl2CppAssemblyV1 *images[1];(void)d;images[0]=(void*)&mc;*n=1;return images;
}
static CabbirdIl2CppImageV1 *CABBIRD_CALL image(const CabbirdIl2CppAssemblyV1 *a){return (void*)a;}
static Cls *CABBIRD_CALL from_name(const CabbirdIl2CppImageV1 *im,const char *ns,const char *name){
    (void)im;return metadata_loaded&&!strcmp(ns,BW)&&!strcmp(name,"EntityManager")?&mc:NULL;
}
static Obj *CABBIRD_CALL type_object(const CabbirdIl2CppTypeV1 *t){(void)t;abort();}
static Obj *CABBIRD_CALL new_string(const char *s){(void)s;abort();}
static int32_t CABBIRD_CALL string_length(Obj *s){(void)s;abort();}
static CabbirdIl2CppCharV1 *CABBIRD_CALL string_chars(Obj *s){(void)s;abort();}
static void CABBIRD_CALL static_field(Field *f,void *out){(void)f;(void)out;abort();}
static bool CABBIRD_CALL assignable(Cls *a,Cls *b){return a==b;}
static void CABBIRD_CALL log_line(void *user,uint32_t level,CabbirdStringViewV1 message){
    (void)user;(void)level;assert(message.data&&message.size);++logged;
}
static CabbirdStatusV1 CABBIRD_CALL runtime(void *user,CabbirdIl2CppCallbackV1 cb,void *raw){
    (void)user;++runtime_calls;return cb(raw,&live_api);
}
static CabbirdIl2CppTypeV1 awaiter_type={"Cysharp.Threading.Tasks.UniTask.Awaiter"};
static Method task_methods[]={{"GetAwaiter",&awaiter_type,0,0,{NULL},40}};
static Method awaiter_methods[]={{"get_IsCompleted",&tb,0,0,{NULL},41},{"GetResult",&tv,0,0,{NULL},42}};
static Method cleanup_data_methods[]={{"get_entityId",&ti,0,0,{NULL},2},{"get_isWaitDelete",&tb,0,0,{NULL},43}};
static Cls task_class={{"Cysharp.Threading.Tasks.UniTask"},task_methods,COUNT(task_methods)};
static Cls awaiter_class={{"Cysharp.Threading.Tasks.UniTask.Awaiter"},awaiter_methods,COUNT(awaiter_methods)};
static Cls bool_class={{"System.Boolean"},NULL,0};
static Obj system_task={&task_class,NULL,0},system_awaiter={&awaiter_class,NULL,0};
static int task_complete,task_results;
static Method scan_manager_methods[]={{"get_ControllingHeroEntity",&th,1,0,{NULL},44}};
/* Native PreloadComponent.Cancel only cancels token sources. The public setter
 * sets cancelPreload and propagates cancellation; the manager can retain the
 * cancelled component until its own asynchronous cleanup finishes. */
static Method preload_methods[]={
    {"Cancel",&tv,0,0,{NULL},45},
    {"get_cancelPreload",&tb,0,0,{NULL},46},
    {"set_cancelPreload",&tv,0,1,{&tb},47}
};
static Cls preload_class={{BW ".PreloadComponent"},preload_methods,COUNT(preload_methods)};
static Obj preload={&preload_class,NULL,0};
static int preload_present,cancel_flag,private_cancels,public_cancels,reject_cancel;
static Obj *CABBIRD_CALL cleanup_call(const Method *m,void *self,void **args,Obj **ex){
    *ex=NULL;
    if(m->op==40){assert(self==&system_task);return &system_awaiter;}
    if(m->op==41||m->op==43){Obj *b=boxed(m->op==43?1:task_complete);b->klass=&bool_class;return b;}
    if(m->op==42){assert(self==&system_awaiter);++task_results;return NULL;}
    if(m->op==44){assert(!self);return &handle;}
    if(m->op==6){assert(!self&&*(int*)args[0]==100732);return preload_present?&preload:NULL;}
    if(m->op==45){assert(self==&preload);++private_cancels;return NULL;}
    if(m->op==46){assert(self==&preload);Obj *b=boxed(cancel_flag);b->klass=&bool_class;return b;}
    if(m->op==47){assert(self==&preload&&*(unsigned char*)args[0]==1);++public_cancels;if(!reject_cancel)cancel_flag=1;return NULL;}
    return call(m,self,args,ex);
}
int main(void){
    live_api=api();live_api.struct_size=sizeof(live_api);live_api.api_version=1;
    live_api.il2cpp_domain_get=domain;live_api.il2cpp_domain_get_assemblies=assemblies;
    live_api.il2cpp_assembly_get_image=image;live_api.il2cpp_class_from_name=from_name;
    live_api.il2cpp_type_get_object=type_object;live_api.il2cpp_string_new=new_string;
    live_api.il2cpp_string_length=string_length;live_api.il2cpp_string_chars=string_chars;
    live_api.il2cpp_field_static_get_value=static_field;live_api.il2cpp_class_is_assignable_from=assignable;
    assert(api_ready(&live_api));
    CabbirdCoreServiceV1 core={0};core.log=log_line;
    CabbirdIl2CppServiceV1 service={0};service.with_runtime=runtime;
    Context c={0};c.core=&core;c.runtime=&service;c.started=1;c.command=CMD_AUDIT;
    /* This fixture counts binding attempts, not the independent aggro cadence. */
    c.next_aggro=UINT64_MAX;
    update(&c,0.016);
    assert(runtime_calls==1&&c.model.state==ST_NO_WORLD&&!c.model.error[0]);
    c.next=0;update(&c,0.016);
    assert(runtime_calls==2&&c.model.state==ST_NO_WORLD&&logged==1);
    /* Gameplay type appears, but an incompatible method must become a precise,
     * stable error rather than an infinite retry or an entity creation. */
    metadata_loaded=1;c.next=0;update(&c,0.016);
    assert(runtime_calls==3&&c.model.state==ST_ERROR);
    assert(strstr(c.model.error,"binding: CreateMonsterEntity"));
    c.next=0;update(&c,0.016);assert(runtime_calls==3);
    Work w={0};w.c=&c;
    publish(&c,&w,status(CABBIRD_STATUS_V1_UNAVAILABLE,"fixture runtime unavailable"));
    assert(strstr(c.model.error,"fixture runtime unavailable"));
    /* Missing gameplay metadata during cleanup must retain ownership. */
    metadata_loaded=0;c.requested=1;c.system_task=&handle;c.entity_id=100732;
    w=(Work){0};w.c=&c;w.cleanup=1;
    CabbirdStatusV1 r=run_game(&w,&live_api);
    assert(!OK(r)&&c.requested&&c.system_task==&handle);
    /* A deleting entity does not imply its asynchronous AddSystem task has ended. */
    metadata_loaded=1;live_api.il2cpp_runtime_invoke=cleanup_call;
    dc.methods=cleanup_data_methods;dc.count=COUNT(cleanup_data_methods);
    c.owned=&handle;c.owner=&ent;c.system_task=&system_task;
    w=(Work){0};w.c=&c;w.cleanup=1;
    r=run_game(&w,&live_api);
    assert(!OK(r)&&c.requested&&c.system_task==&system_task&&task_results==0&&removals==0);
    assert(strstr(w.error,"initialization is pending"));
    task_complete=1;w=(Work){0};w.c=&c;w.cleanup=1;
    r=run_game(&w,&live_api);
    assert(OK(r)&&!c.requested&&!c.owned&&!c.owner&&!c.system_task&&task_results==1&&removals==1);
    /* A failed user-requested scan must publish its cause in the same update;
     * no later idle poll runs to copy the separate scan-error buffer. */
    mc.methods=scan_manager_methods;mc.count=COUNT(scan_manager_methods);
    c.started=1;c.bindings_ready=1;c.requested=0;c.scan_error[0]=0;
    c.model.state=ST_SCANNED;c.model.error[0]=0;c.model.scan_error[0]=0;c.next=0;
    update_one(&c,0,CMD_SCAN);
    assert(c.model.scan_error[0]&&strstr(c.model.scan_error,"required method shape")&&!c.model.error[0]);
    /* The captured failure retained a cancelled preload in GetPreloadComponent.
     * Recall and the one-shot host stop callback must use native acknowledgement,
     * not dictionary removal, while preserving ownership on a refused cancel. */
    mc.methods=mm;mc.count=COUNT(mm);dc.methods=dm;dc.count=COUNT(dm);
    present=0;preload_present=1;removals=0;
    Context pending={0};pending.core=&core;pending.runtime=&service;
    pending.requested=1;pending.entity_id=100732;pending.owner=&ent;
    w=(Work){0};w.c=&pending;w.a=&live_api;w.manager=&mc;
    assert(cancel_owned(&w)&&cancel_flag&&public_cancels==1&&private_cancels==0);
    assert(pending.requested&&pending.removing&&pending.owner==&ent&&preload_present);
    release_to(&w,0);
    assert(settle_removal(&w,NULL)&&!pending.requested&&!pending.owner&&preload_present);
    release_to(&w,0);
    cancel_flag=0;pending.requested=1;pending.entity_id=100732;pending.owner=&ent;
    assert(OK(cleanup_one(&pending))&&cancel_flag&&!pending.requested&&!pending.owner&&preload_present);
    Context group={0};group.core=&core;group.runtime=&service;group.count=9;
    for(int i=0;i<COMPANIONS;i++){
        Context *v=prepare_companion(&group,i);assert(v);
        v->requested=1;v->entity_id=100732;v->owner=&ent;
    }
    int before=public_cancels;assert(OK(cleanup(&group)));
    assert(public_cancels==before+COMPANIONS&&companion_count(&group)==0&&group.count==9&&removals==0&&private_cancels==0);
    for(int i=1;i<COMPANIONS;i++)HeapFree(GetProcessHeap(),0,companion_at(&group,i));
    reject_cancel=1;cancel_flag=0;
    pending.requested=1;pending.entity_id=100732;pending.owner=&ent;
    assert(!OK(cleanup_one(&pending))&&pending.requested&&pending.owner==&ent&&!cancel_flag);
    reject_cancel=0;preload_class.count=1;
    assert(!OK(cleanup_one(&pending))&&pending.requested&&pending.owner==&ent);
    preload_class.count=COUNT(preload_methods);
    assert(OK(cleanup_one(&pending))&&!pending.requested&&!pending.owner);
    puts("startup recovery, exact errors, async-system ownership, scan errors, preload recall, one-shot/eight-slot stop and rejected cancellation passed");return 0;
}
