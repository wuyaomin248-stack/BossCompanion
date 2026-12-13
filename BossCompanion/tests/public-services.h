/* Typed public-service doubles. JSON inputs below map to independent host DOM
 * observations; these checks exercise the plugin consumer, not a JSON parser. */
#include <stdlib.h>
static CabbirdCoreServiceV1 public_core;
static CabbirdUiServiceV1 public_ui;
static CabbirdWindowServiceV1 public_windows;
static CabbirdLocalizationServiceV1 public_locale;
static CabbirdIl2CppServiceV1 public_runtime;
static CabbirdGameLifecycleServiceV1 public_lifecycle;
static CabbirdConfigServiceV1 public_config;
static CabbirdJsonServiceV1 public_json;
static CabbirdSchedulerServiceV1 public_scheduler;
static int schema_calls,schema_failure,settings_reads,library_reads,write_attempts,commits,write_failure;
static int json_live,json_parses,input_calls,checkbox_calls,button_calls,window_ends,visible=1,ui_change;
static uint32_t desired_count,desired_scale,settings_version=1,library_version=1;
static int desired_aggro,scheduled;
static const char *settings_document,*library_document;
static char schema_documents[2][4096],persisted[512];
static CabbirdTaskCallbackV1 pending_callback;
static void *pending_user;
static int view_is(CabbirdStringViewV1 v,const char *s){return v.size==strlen(s)&&!memcmp(v.data,s,v.size);}
static void CABBIRD_CALL public_log(void *u,uint32_t level,CabbirdStringViewV1 v){(void)u;(void)level;assert(v.data&&v.size);}
static CabbirdStatusV1 CABBIRD_CALL public_schema(void *u,CabbirdStringViewV1 key,uint32_t version,CabbirdByteSpanV1 doc,CabbirdGenerationHandleV1 *h){
    (void)u;int i=schema_calls++;assert(i<2&&version==1&&doc.data&&doc.size>0&&doc.size<sizeof(schema_documents[i]));
    assert(view_is(key,i?"summon-settings":"boss-library"));memcpy(schema_documents[i],doc.data,doc.size);schema_documents[i][doc.size]=0;
    if(schema_failure==i+1)return status(5,"fixture schema registration failure");
    *h=(CabbirdGenerationHandleV1){(uint64_t)i+1,1};return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL public_read(void *u,CabbirdStringViewV1 key,uint32_t *version,CabbirdMutableByteSpanV1 dest,size_t *n){
    (void)u;assert(schema_calls==2);const char *doc;
    if(view_is(key,"summon-settings")){++settings_reads;doc=settings_document;*version=settings_version;}
    else {assert(view_is(key,"boss-library"));++library_reads;doc=library_document;*version=library_version;}
    if(!doc)return status(CABBIRD_STATUS_V1_NOT_FOUND,NULL);
    size_t size=strlen(doc);if(!dest.data||dest.size<size||*n<size){*n=size;return status(CABBIRD_STATUS_V1_BUFFER_TOO_SMALL,NULL);}
    memcpy(dest.data,doc,size);*n=size;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL public_write(void *u,CabbirdStringViewV1 key,uint32_t version,CabbirdByteSpanV1 doc){
    (void)u;assert(view_is(key,"summon-settings")&&version==1&&doc.data&&doc.size<sizeof(persisted));++write_attempts;
    if(write_failure)return status(5,"fixture atomic write failure");
    memcpy(persisted,doc.data,doc.size);persisted[doc.size]=0;++commits;return status(0,NULL);
}
/* The host JSON service, not plugin code, owns parsing and token lifetimes. */
typedef struct SettingsDocument {const char *text;double values[3];unsigned members;} SettingsDocument;
static const SettingsDocument settings_documents[]={
    {"{\"count\":3,\"attackScale\":25,\"drawAggro\":0}",{3,25,0},7},
    {"{\"count\":8,\"attackScale\":1,\"drawAggro\":0}",{8,1,0},7},
    {"{\"count\":1,\"attackScale\":100,\"drawAggro\":1}",{1,100,1},7},
    {"{\"count\":4,\"attackScale\":50,\"drawAggro\":1}",{4,50,1},7},
    {"{\"count\":5,\"attackScale\":10,\"drawAggro\":1}",{5,10,1},7},
    {"{\"count\":0,\"attackScale\":10,\"drawAggro\":1}",{0,10,1},7},
    {"{\"count\":9,\"attackScale\":10,\"drawAggro\":1}",{9,10,1},7},
    {"{\"count\":1,\"attackScale\":0,\"drawAggro\":1}",{1,0,1},7},
    {"{\"count\":1,\"attackScale\":101,\"drawAggro\":1}",{1,101,1},7},
    {"{\"count\":1,\"attackScale\":10,\"drawAggro\":2}",{1,10,2},7},
    {"{\"count\":1.5,\"attackScale\":10,\"drawAggro\":1}",{1.5,10,1},7},
    {"{\"count\":3,\"attackScale\":25}",{3,25,0},3}
};
static const SettingsDocument *selected_document;
static CabbirdStatusV1 CABBIRD_CALL public_parse(void *u,CabbirdStringViewV1 text,CabbirdGenerationHandleV1 *h){
    (void)u;++json_parses;assert(json_live==0);selected_document=NULL;
    for(size_t i=0;i<COUNT(settings_documents);++i)if(view_is(text,settings_documents[i].text))selected_document=&settings_documents[i];
    if(selected_document)*h=(CabbirdGenerationHandleV1){1,1};
    else if(view_is(text,"{\"bosses\":[]}"))*h=(CabbirdGenerationHandleV1){5,1};
    else return status(1,"fixture host rejected malformed/unsupported JSON");
    ++json_live;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL public_release(void *u,CabbirdGenerationHandleV1 h){(void)u;assert(h.id&&h.generation==1&&json_live>0);--json_live;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_find(void *u,CabbirdGenerationHandleV1 h,CabbirdStringViewV1 key,CabbirdGenerationHandleV1 *out){
    (void)u;uint64_t id=0;
    if(h.id==5){if(view_is(key,"bosses"))id=6;}
    else {assert(h.id==1&&selected_document);const char *keys[]={"count","attackScale","drawAggro"};for(size_t i=0;i<COUNT(keys);i++)if(view_is(key,keys[i])&&(selected_document->members&(1u<<i)))id=i+2;}
    if(!id)return status(CABBIRD_STATUS_V1_NOT_FOUND,NULL);
    *out=(CabbirdGenerationHandleV1){id,1};++json_live;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL public_number(void *u,CabbirdGenerationHandleV1 h,double *out){(void)u;assert(h.id>=2&&h.id<=4&&selected_document);*out=selected_document->values[h.id-2];return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_string(void *u,CabbirdGenerationHandleV1 h,char *out,size_t *n){(void)u;(void)h;(void)out;(void)n;abort();}
static CabbirdStatusV1 CABBIRD_CALL public_array_size(void *u,CabbirdGenerationHandleV1 h,size_t *n){(void)u;assert(h.id==6);*n=0;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_array_item(void *u,CabbirdGenerationHandleV1 h,size_t i,CabbirdGenerationHandleV1 *out){(void)u;(void)h;(void)i;(void)out;abort();}
static void CABBIRD_CALL public_text(void *u,CabbirdStringViewV1 text){(void)u;assert(text.data&&text.size);}
static int CABBIRD_CALL public_button(void *u,CabbirdStringViewV1 text,float width,float height){(void)u;(void)width;(void)height;assert(text.data&&text.size);++button_calls;return 0;}
static void CABBIRD_CALL public_separator(void *u){(void)u;}
static int CABBIRD_CALL public_input(void *u,CabbirdStringViewV1 text,uint32_t *value,uint32_t step,uint32_t fast){
    (void)u;++input_calls;assert(value&&step==1);
    if(view_is(text,"Summons per click (1-8)")){assert(fast==1);if(ui_change)*value=desired_count;}
    else {assert(view_is(text,"Companion ATK multiplier (1-100)")&&fast==10);if(ui_change)*value=desired_scale;}
    return ui_change;
}
static int CABBIRD_CALL public_checkbox(void *u,CabbirdStringViewV1 text,int *value){(void)u;++checkbox_calls;assert(view_is(text,"Enemies prioritize companions")&&value);if(ui_change)*value=desired_aggro;return ui_change;}
static CabbirdStatusV1 CABBIRD_CALL public_translate(void *u,CabbirdStringViewV1 key,CabbirdStringViewV1 fallback,const CabbirdStringViewV1 *args,size_t count,char *out,size_t *n){
    (void)u;(void)key;(void)args;(void)count;assert(*n>fallback.size);memcpy(out,fallback.data,fallback.size);out[fallback.size]=0;*n=fallback.size+1;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL public_window(void *u,const CabbirdWindowSpecV1 *spec,CabbirdGenerationHandleV1 *h){(void)u;assert(spec->struct_size==sizeof(*spec)&&view_is(spec->id,"boss-companion"));*h=(CabbirdGenerationHandleV1){20,1};return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_window_begin(void *u,CabbirdGenerationHandleV1 h,uint32_t flags,int32_t *out){(void)u;(void)flags;assert(h.id==20);*out=visible;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_window_end(void *u,CabbirdGenerationHandleV1 h){(void)u;assert(h.id==20);++window_ends;return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_handle_release(void *u,CabbirdGenerationHandleV1 h){(void)u;assert(h.id);return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_cleanup_registration(void *u,CabbirdGameStopCleanupV1 fn,void *raw,CabbirdGenerationHandleV1 *h){(void)u;assert(fn&&raw);*h=(CabbirdGenerationHandleV1){21,1};return status(0,NULL);}
static CabbirdStatusV1 CABBIRD_CALL public_with_runtime(void *u,CabbirdIl2CppCallbackV1 fn,void *raw){(void)u;(void)fn;(void)raw;abort();}
static CabbirdStatusV1 CABBIRD_CALL public_schedule(void *u,uint32_t delay,CabbirdTaskCallbackV1 callback,void *raw,CabbirdGenerationHandleV1 *h){
    (void)u;assert(delay==500&&callback&&raw&&!pending_callback);pending_callback=callback;pending_user=raw;++scheduled;*h=(CabbirdGenerationHandleV1){22,1};return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL public_query(void *u,CabbirdStringViewV1 id,uint32_t version,const void **out){
    (void)u;assert(version==1);*out=NULL;
#define SERVICE(key,table) if(view_is(id,key))*out=&table
    SERVICE(CABBIRD_CORE_SERVICE_V1_ID,public_core);else SERVICE(CABBIRD_UI_SERVICE_V1_ID,public_ui);else SERVICE(CABBIRD_WINDOW_SERVICE_V1_ID,public_windows);
    else SERVICE(CABBIRD_LOCALIZATION_SERVICE_V1_ID,public_locale);else SERVICE(CABBIRD_IL2CPP_SERVICE_V1_ID,public_runtime);else SERVICE(CABBIRD_GAME_LIFECYCLE_SERVICE_V1_ID,public_lifecycle);
    else SERVICE(CABBIRD_CONFIG_SERVICE_V1_ID,public_config);else SERVICE(CABBIRD_JSON_SERVICE_V1_ID,public_json);else SERVICE(CABBIRD_SCHEDULER_SERVICE_V1_ID,public_scheduler);
#undef SERVICE
    return status(*out?0:CABBIRD_STATUS_V1_NOT_FOUND,NULL);
}
static void reset_public(void){
#define TABLE(table) do{memset(&table,0,sizeof(table));table.struct_size=sizeof(table);table.service_version=1;}while(0)
    TABLE(public_core);TABLE(public_ui);TABLE(public_windows);TABLE(public_locale);TABLE(public_runtime);TABLE(public_lifecycle);TABLE(public_config);TABLE(public_json);TABLE(public_scheduler);
#undef TABLE
    public_core.log=public_log;public_ui.text=public_text;public_ui.button=public_button;public_ui.separator=public_separator;public_ui.input_uint32=public_input;public_ui.checkbox=public_checkbox;
    public_windows.register_window=public_window;public_windows.release_window=public_handle_release;public_windows.begin=public_window_begin;public_windows.end=public_window_end;
    public_locale.translate=public_translate;public_runtime.with_runtime=public_with_runtime;public_lifecycle.register_stop_cleanup=public_cleanup_registration;public_lifecycle.unregister_stop_cleanup=public_handle_release;
    public_config.register_schema=public_schema;public_config.read=public_read;public_config.write_atomic=public_write;
    public_json.parse=public_parse;public_json.release=public_release;public_json.object_find=public_find;public_json.number_value=public_number;public_json.string_value=public_string;public_json.array_size=public_array_size;public_json.array_item=public_array_item;
    public_scheduler.schedule=public_schedule;
    schema_calls=schema_failure=settings_reads=library_reads=write_attempts=commits=write_failure=0;
    json_live=json_parses=input_calls=checkbox_calls=button_calls=window_ends=ui_change=scheduled=0;visible=1;
    settings_document=library_document=NULL;settings_version=library_version=1;persisted[0]=0;pending_callback=NULL;pending_user=NULL;
}
static void run_public_worker(void){CabbirdTaskCallbackV1 callback=pending_callback;void *raw=pending_user;assert(callback);pending_callback=NULL;pending_user=NULL;callback(raw,(CabbirdGenerationHandleV1){22,1});}
static int service_contracts(CabbirdPluginDescriptorV1 *d){
    int groups=0;CabbirdHostApiV1 host={0};host.struct_size=sizeof(host);host.api_major=1;host.query_service=public_query;void *raw;
    reset_public();raw=(void*)1;assert(OK(d->on_load(&host,&raw))&&raw);Context *c=raw;
    assert(schema_calls==2&&settings_reads==1&&library_reads==1&&!json_live&&!write_attempts);
    assert(c->batch_count==1&&c->attack_scale==10&&c->draw_aggro==1&&c->settings_revision==1);
    printf("SCHEMA boss-library %s\nSCHEMA summon-settings %s\n",schema_documents[0],schema_documents[1]);d->on_unload(c);++groups;
    /* Both newly consumed UI callbacks remain mandatory: no dummy function casts. */
    reset_public();public_ui.input_uint32=NULL;raw=(void*)1;assert(!OK(d->on_load(&host,&raw))&&!raw&&!schema_calls);
    reset_public();public_ui.checkbox=NULL;raw=(void*)1;assert(!OK(d->on_load(&host,&raw))&&!raw&&!schema_calls);++groups;
    for(int failure=1;failure<=2;failure++){reset_public();schema_failure=failure;raw=(void*)1;CabbirdStatusV1 r=d->on_load(&host,&raw);assert(r.code==5&&!raw&&schema_calls==failure&&!settings_reads&&!library_reads&&!write_attempts);}++groups;
    reset_public();settings_document=settings_documents[0].text;library_document="{\"bosses\":[]}";raw=NULL;
    assert(OK(d->on_load(&host,&raw))&&raw);c=raw;
    assert(c->batch_count==3&&c->attack_scale==25&&c->draw_aggro==0&&settings_reads==1&&library_reads==2&&json_parses==2&&!json_live&&!write_attempts);d->on_unload(c);++groups;
    /* Old four-companion settings and the new eight-companion maximum load
     * without writing, so upgrading preserves the player's existing values. */
    assert(strstr(schema_documents[1],"\"maximum\":8"));
    for(size_t i=1;i<5;i++){
        reset_public();settings_document=settings_documents[i].text;raw=NULL;
        assert(OK(d->on_load(&host,&raw))&&raw);c=raw;
        assert(c->batch_count==(int)settings_documents[i].values[0]&&c->attack_scale==(int)settings_documents[i].values[1]&&c->draw_aggro==(int)settings_documents[i].values[2]&&!write_attempts&&!json_live);d->on_unload(c);
    }
    /* Parsing, missing-member, integer, range, version and buffer failures must
     * retain the existing file; Load must never write a replacement/default. */
    for(size_t i=5;i<COUNT(settings_documents);i++){reset_public();settings_document=settings_documents[i].text;raw=(void*)1;CabbirdStatusV1 r=d->on_load(&host,&raw);assert(!OK(r)&&!raw&&view_is(r.message,"saved summon settings are invalid; existing file retained")&&!json_live&&!library_reads&&!write_attempts);}
    reset_public();settings_document="{";raw=(void*)1;assert(!OK(d->on_load(&host,&raw))&&!raw&&!write_attempts&&!json_live);
    reset_public();settings_document=settings_documents[0].text;settings_version=2;raw=(void*)1;assert(!OK(d->on_load(&host,&raw))&&!raw&&!json_parses&&!write_attempts);
    char oversized[514];memset(oversized,' ',sizeof(oversized)-1);oversized[sizeof(oversized)-1]=0;
    reset_public();settings_document=oversized;raw=(void*)1;assert(!OK(d->on_load(&host,&raw))&&!raw&&!json_parses&&!write_attempts);++groups;
    reset_public();library_document="{\"bosses\":[]}";library_version=2;raw=(void*)1;CabbirdStatusV1 invalid=d->on_load(&host,&raw);
    assert(!OK(invalid)&&!raw&&view_is(invalid.message,"saved boss library is invalid; existing file retained")&&!write_attempts&&!json_live);++groups;
    reset_public();raw=NULL;assert(OK(d->on_load(&host,&raw)));c=raw;assert(OK(d->on_start(c)));uint64_t revision=c->settings_revision;
    d->on_draw(c,&public_ui);assert(input_calls==2&&checkbox_calls==1&&button_calls==3&&window_ends==1&&c->settings_revision==revision&&!write_attempts&&!scheduled);
    visible=0;d->on_draw(c,&public_ui);assert(input_calls==2&&checkbox_calls==1&&window_ends==2);visible=1;
    ui_change=1;desired_count=0;desired_scale=UINT32_MAX;desired_aggro=-9;d->on_draw(c,&public_ui);
    assert(c->batch_count==1&&c->attack_scale==100&&c->draw_aggro==1&&c->settings_revision==revision+1&&!write_attempts);
    desired_count=UINT32_MAX;desired_scale=0;desired_aggro=0;d->on_draw(c,&public_ui);
    assert(c->batch_count==8&&c->attack_scale==1&&c->draw_aggro==0&&c->settings_revision==revision+2&&!write_attempts);++groups;
    /* A render change is persisted by Worker, with a failing atomic write kept dirty. */
    queue_save(c);assert(scheduled==1&&pending_callback&&c->save_queued&&!write_attempts);queue_save(c);assert(scheduled==1);
    write_failure=1;run_public_worker();assert(write_attempts==1&&!commits&&c->save_failed&&!c->save_queued&&c->saved_settings_revision!=c->settings_revision&&!persisted[0]);
    write_failure=0;c->save_retry=0;queue_save(c);assert(scheduled==2);run_public_worker();
    assert(write_attempts==2&&commits==1&&!c->save_failed&&c->saved_settings_revision==c->settings_revision);
    assert(!strcmp(persisted,"{\"count\":8,\"attackScale\":1,\"drawAggro\":0}"));queue_save(c);assert(scheduled==2);
    assert(OK(d->on_stop(c,1000)));d->on_unload(c);
    settings_document=persisted;raw=NULL;schema_calls=0;assert(OK(d->on_load(&host,&raw)));c=raw;assert(c->batch_count==8&&c->attack_scale==1&&c->draw_aggro==0&&!json_live);d->on_unload(c);++groups;
    printf("BossCompanion typed public UI / two schemas / settings contracts: %d groups passed\n",groups);return groups;
}
