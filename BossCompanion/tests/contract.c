/* Executes production code against the public ABI; this is not a game simulation. */
#include "production-under-test.h"
#include <assert.h>
#include "public-services.h"

static int allocations, frees, reject_handles;
static Root CABBIRD_CALL fake_new(Obj *o,bool pinned) {
    (void)pinned;if(reject_handles)return NULL;++allocations;return (Root)o;
}
static Obj *CABBIRD_CALL fake_target(Root h) { return (Obj*)h; }
static void CABBIRD_CALL fake_free(Root h) { assert(h);++frees; }
static CabbirdStatusV1 CABBIRD_CALL missing_service(void *user,CabbirdStringViewV1 id,uint32_t v,const void **out) {
    (void)user;(void)id;(void)v;*out=NULL;return status(CABBIRD_STATUS_V1_NOT_FOUND,NULL);
}
static uint32_t tiny_table[]={4,1};
static CabbirdStatusV1 CABBIRD_CALL truncated_service(void *user,CabbirdStringViewV1 id,uint32_t v,const void **out) {
    (void)user;(void)id;(void)v;*out=tiny_table;return status(0,NULL);
}
int main(void) {
    int groups=0;
    assert(!OK(CabbirdPluginEntryV1(NULL)));
    CabbirdPluginDescriptorV1 d={0};assert(!OK(CabbirdPluginEntryV1(&d)));
    d.struct_size=sizeof(d);d.api_major=2;assert(!OK(CabbirdPluginEntryV1(&d)));
    d.api_major=1;assert(OK(CabbirdPluginEntryV1(&d)));
    assert(d.id.size==strlen("local.boss-companion")&&!memcmp(d.id.data,"local.boss-companion",d.id.size));
    assert(d.on_load&&d.on_start&&d.on_stop&&d.on_unload&&d.on_update&&d.on_draw);++groups;

    void *out=(void*)1;assert(!OK(d.on_load(NULL,&out)));
    CabbirdHostApiV1 host={0};host.struct_size=sizeof(host);host.api_major=1;host.query_service=missing_service;
    assert(!OK(d.on_load(&host,&out))&&out==NULL);
    host.query_service=truncated_service;assert(!OK(d.on_load(&host,&out))&&out==NULL);++groups;

    assert(choose_index(0)==-1);
    for(int i=0;i<200;i++){assert(choose_index(1)==0);int x=choose_index(CAPACITY);assert(x>=0&&x<CAPACITY);}++groups;

    Context c={0};Work w={0};w.c=&c;
    assert(cancel_owned(&w)==1);assert(OK(cleanup(&c)));++groups;
    c.next_aggro=UINT64_MAX;c.started=1;c.bindings_ready=1;d.on_update(&c,0.016);assert(!c.requested&&!c.count&&!c.model.error[0]);++groups;

    w.command=CMD_RANDOM;assert(!spawn(&w,-1,NULL,NULL));assert(strstr(w.error,"scan a loaded world boss"));
    assert(!c.requested&&!c.owner&&!c.owned);++groups;
    memset(w.error,0,sizeof(w.error));c.count=1;assert(!spawn(&w,0,NULL,NULL));assert(strstr(w.error,"level has not been read"));
    assert(!c.requested&&!c.owner&&!c.owned);++groups;
    memset(w.error,0,sizeof(w.error));c.requested=1;assert(!spawn(&w,0,NULL,NULL));assert(strstr(w.error,"recall"));c.requested=0;++groups;

    CabbirdIl2CppApiV1 api={0};api.struct_size=sizeof(api);api.api_version=1;assert(!api_ready(NULL)&&!api_ready(&api));
    assert(!OK(run_game(&w,&api)));assert(!c.requested);++groups;

    api.il2cpp_gchandle_new=fake_new;api.il2cpp_gchandle_get_target=fake_target;api.il2cpp_gchandle_free=fake_free;
    w.a=&api;memset(w.error,0,sizeof(w.error));Obj *token=(Obj*)&api;
    for(int i=0;i<256;i++)assert(root(&w,token)==token);
    assert(w.root_count==256&&allocations==256&&!frees);
    assert(!root(&w,token)&&strstr(w.error,"capacity"));assert(w.root_count==256&&allocations==256);
    release_to(&w,4);assert(w.root_count==4&&frees==252);release_to(&w,0);assert(frees==256);++groups;

    reject_handles=1;memset(w.error,0,sizeof(w.error));assert(!root(&w,token));assert(!w.root_count&&strstr(w.error,"allocation failed"));++groups;

    c.count=3;c.sources[0].row.config=17;c.sources[1].row.config=29;c.sources[2].row.config=38;
    assert(source_index(&c,29)==1&&source_index(&c,100)==-1);++groups;
    c.count=0;c.requested=1;assert(!OK(stop(&c,1000)));assert(c.started==0);c.requested=0;
    assert(OK(stop(&c,1000)));++groups;
    printf("BossCompanion public ABI and command/resource contracts: %d groups passed\n",groups);
    assert(service_contracts(&d)==8);
    return 0;
}
