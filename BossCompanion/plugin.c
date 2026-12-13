/* Standalone public C ABI consumer; all managed work runs in the Game domain. */
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include "cabbird/sdk/cabbird_sdk.h"
#include "cabbird/sdk/services/game_lifecycle.h"

#define BW "Lens.Gameplay.Modules.BigWorld"
#define AZ "Lens.Gameplay.Modules.Azur"
#define TB "Azur.Gameplay.Table"
#define NET "Gameplay.Modules.BigWorld.Core.Enum.EPlayerNetworkState"
#define HANDLE BW ".EntityHandle"
#define MONSTERS "System.Collections.Generic.List<" HANDLE ">"
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
#define OK(x) ((x).code == CABBIRD_STATUS_V1_OK)
#define CAPACITY 48
#define COMPANIONS 8
#define THREATS 128

typedef CabbirdIl2CppObjectV1 Obj;
typedef CabbirdIl2CppClassV1 Cls;
typedef CabbirdMethodInfoV1 Method;
typedef CabbirdFieldInfoV1 Field;
typedef CabbirdIl2CppGCHandleV1 Root;
enum { CMD_SCAN=1, CMD_RANDOM=2, CMD_RECALL=3, CMD_AUDIT=4, CMD_FIXED=100 };
enum { ST_IDLE, ST_SCANNED, ST_LOADING, ST_ACTIVE, ST_ERROR, ST_NO_WORLD, ST_REMOVING };
typedef struct Row { int config, level; char name[160]; } Row;
typedef struct CompanionView { int entity,level,target,state; float hp,max_hp; char error[256]; } CompanionView;
typedef struct Threat { int entity,boss,seen; Root handle,previous; } Threat;
typedef struct Model {
    int state, count, ceiling, entity, level, target, checked;
    float hp, max_hp;
    char scan_error[256];
    CompanionView companions[COMPANIONS];
    int active,aggro_failed;
    Row rows[CAPACITY];
    char error[256];
} Model;
#define LIBRARY "boss-library"
#define SKILL_CAPACITY 64
#define LIBRARY_BYTES 131072
/* Only stable creation data crosses generations; no managed identities. */
typedef struct Recipe { int values[11],corpse_bits,skill_count,skills[SKILL_CAPACITY]; } Recipe;
typedef struct Saved { Row row;Recipe recipe; } Saved;
typedef struct Source { Row row;Root data;Recipe recipe; } Source;
static const struct {const char *name,*type;} recipe_fields[]={
    {"aiId","System.Int32"},{"blueprintId","System.Int32"},{"worldFsmId","System.Int32"},
    {"enemyPackId","System.Int32"},{"fightType","Protocal.Cs.FightObjType"},
    {"specialTypeParam","System.Int32"},{"specialColorParam","System.Int32"},
    {"colorfulId","System.Int32"},{"uncatchableType","System.Int32"},
    {"defaultScene",BW ".EEntityScene"},{"hideViewSource",BW ".EntityVisibleData.EEntityVisibleSourceType"}
};
static const char library_schema[]=
    "{\"type\":\"object\",\"additionalProperties\":false,\"required\":[\"bosses\"],\"properties\":{\"bosses\":{\"type\":\"array\",\"maxItems\":48,\"items\":{"
    "\"type\":\"object\",\"additionalProperties\":false,\"required\":[\"config\",\"level\",\"name\",\"values\",\"corpseBits\",\"skills\"],\"properties\":{"
    "\"config\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":2147483647},\"level\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":2147483647},"
    "\"name\":{\"type\":\"string\",\"minLength\":1,\"maxLength\":159},\"values\":{\"type\":\"array\",\"minItems\":11,\"maxItems\":11,\"items\":{\"type\":\"integer\",\"minimum\":-2147483648,\"maximum\":2147483647}},"
    "\"corpseBits\":{\"type\":\"integer\",\"minimum\":-2147483648,\"maximum\":2147483647},\"skills\":{\"type\":\"array\",\"maxItems\":64,\"items\":{\"type\":\"integer\",\"minimum\":-2147483648,\"maximum\":2147483647}}}}}}}";

typedef struct Context {
    const CabbirdCoreServiceV1 *core;
    const CabbirdUiServiceV1 *ui;
    const CabbirdWindowServiceV1 *windows;
    const CabbirdLocalizationServiceV1 *locale;
    const CabbirdIl2CppServiceV1 *runtime;
    const CabbirdUnityPlayerServiceV1 *player;
    const CabbirdGameLifecycleServiceV1 *lifecycle;
    const CabbirdConfigServiceV1 *config;
    const CabbirdJsonServiceV1 *json;
    const CabbirdSchedulerServiceV1 *scheduler;
    SRWLOCK save_lock;
    struct Context *parent,*companions[COMPANIONS-1];
    int batch_count,attack_scale,draw_aggro,slot;
    uint64_t settings_revision,saved_settings_revision;
    Threat threats[THREATS];
    ULONGLONG next_aggro,next_cast,next_battle_request;
    int skill_cursor,applied_attack_scale;
    float attack_base,attack_extra;
    int action_error,render_action_error;
    char aggro_error[256],scan_error[256];
    uint64_t library_revision,saved_revision;
    int save_queued,save_failed,render_save_failed;
    ULONGLONG save_retry;
    CabbirdGenerationHandleV1 window, cleanup;
    SRWLOCK lock;
    volatile LONG command;
    Model model, render;
    Source sources[CAPACITY];
    int count, ceiling, started, bindings_ready, requested, entity_id, wanted_config, wanted_level, wanted_owner_id;
    int removing, summon_initialized, initialized, combat_requested, was_in_battle, system_stage, removal_pending;
    Root owned, owner, system_task;
    uint64_t epoch;
    ULONGLONG next, deadline;
} Context;
typedef struct Work {
    Context *c;
    const CabbirdIl2CppApiV1 *a;
    Cls *manager;
    Root roots[256];
    size_t root_count;
    int command, cleanup;
    Model m;
    char error[256];
} Work;

static CabbirdStringViewV1 sv(const char *s) { CabbirdStringViewV1 v={s,strlen(s)};return v; }
static CabbirdStatusV1 status(unsigned code,const char *s) {
    CabbirdStatusV1 r={code,0,{NULL,0}};if(s)r.message=sv(s);return r;
}
static void copy(char *out,size_t n,const char *s) { snprintf(out,n,"%s",s?s:""); }
static int fail(Work *w,const char *s) { if(!w->error[0])copy(w->error,sizeof(w->error),s);return 0; }
static int type_is(Work *w,const CabbirdIl2CppTypeV1 *t,const char *expected) {
    if(!t||!expected)return 0;
    const char *s=w->a->il2cpp_type_get_name(t);if(!s)return 0;
    int yes=!strcmp(s,expected);w->a->il2cpp_free((void*)s);return yes;
}
static Cls *klass(Work *w,const char *ns,const char *name) {
    size_t n=0;Cls *found=NULL;
    const CabbirdIl2CppAssemblyV1 **as=w->a->il2cpp_domain_get_assemblies(w->a->il2cpp_domain_get(),&n);
    if(!as||n>4096)return NULL;
    for(size_t i=0;i<n;i++) {
        CabbirdIl2CppImageV1 *im=w->a->il2cpp_assembly_get_image(as[i]);
        Cls *k=im?w->a->il2cpp_class_from_name(im,ns,name):NULL;
        if(k&&found&&k!=found)return NULL;
        if(k)found=k;
    }
    return found;
}
static const Method *method(Work *w,Cls *k,const char *name,const char *ret,int stat,unsigned n,const char *const *params) {
    for(;k;k=w->a->il2cpp_class_get_parent(k)) {
        const Method *found=NULL,*m;void *it=NULL;
        while((m=w->a->il2cpp_class_get_methods(k,&it))) {
            const char *s=w->a->il2cpp_method_get_name(m);unsigned flags=0;
            if(!s||strcmp(s,name)||w->a->il2cpp_method_get_param_count(m)!=n)continue;
            if(((w->a->il2cpp_method_get_flags(m,&flags)&0x10)!=0)!=stat)continue;
            if(ret&&!type_is(w,w->a->il2cpp_method_get_return_type(m),ret))continue;
            unsigned i=0;for(;i<n;i++)if(params&&params[i]&&!type_is(w,w->a->il2cpp_method_get_param(m,i),params[i]))break;
            if(i!=n)continue;
            if(found)return NULL;
            found=m;
        }
        if(found)return found;
    }
    return NULL;
}
static Root keep(Work *w,Obj *o) {
    Root h=o?w->a->il2cpp_gchandle_new(o,0):NULL;
    if(o&&!h)fail(w,"GC handle allocation failed");
    return h;
}
static Obj *root(Work *w,Obj *o) {
    if(!o)return NULL;
    if(w->root_count>=COUNT(w->roots)){fail(w,"temporary GC handle capacity exceeded");return NULL;}
    Root h=keep(w,o);if(!h)return NULL;
    w->roots[w->root_count++]=h;return w->a->il2cpp_gchandle_get_target(h);
}
static void release_to(Work *w,size_t n) { while(w->root_count>n)w->a->il2cpp_gchandle_free(w->roots[--w->root_count]); }
static void drop(Work *w,Root *h) { if(*h){w->a->il2cpp_gchandle_free(*h);*h=NULL;} }
static Obj *invoke(Work *w,const Method *m,void *self,void **args) {
    if(!m){fail(w,"required method shape is unavailable");return NULL;}
    Obj *ex=NULL,*r=w->a->il2cpp_runtime_invoke(m,self,args,&ex);
    if(ex){char s[256];snprintf(s,sizeof(s),"managed exception in %s",w->a->il2cpp_method_get_name(m));fail(w,s);return NULL;}
    return root(w,r);
}
static int value_object(Work *w,Obj *o) {
    if(!o)return 0;
    for(Cls *k=w->a->il2cpp_object_get_class(o);k;k=w->a->il2cpp_class_get_parent(k))
        if(type_is(w,w->a->il2cpp_class_get_type(k),"System.ValueType"))return 1;
    return 0;
}
static void *self_of(Work *w,Obj *o) { return value_object(w,o)?w->a->il2cpp_object_unbox(o):(void*)o; }
static void *argument(Work *w,Obj *o) { return o?self_of(w,o):NULL; }
static Obj *get(Work *w,Obj *o,const char *name,const char *ret) {
    return o?invoke(w,method(w,w->a->il2cpp_object_get_class(o),name,ret,0,0,NULL),self_of(w,o),NULL):NULL;
}
static int scalar(Work *w,Obj *o,const char *type,void *out,size_t size) {
    if(!o||!type_is(w,w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(o)),type))return fail(w,"unexpected boxed scalar type");
    void *p=w->a->il2cpp_object_unbox(o);if(!p)return fail(w,"boxed scalar has no payload");
    memcpy(out,p,size);return 1;
}
static int int_get(Work *w,Obj *o,const char *getter,int *out) { return scalar(w,get(w,o,getter,"System.Int32"),"System.Int32",out,4); }
static int bool_get(Work *w,Obj *o,const char *getter) {
    unsigned char b=0;return scalar(w,get(w,o,getter,"System.Boolean"),"System.Boolean",&b,1)&&b;
}
static Field *field_info(Work *w,Obj *o,const char *name,const char *type) {
    if(!o)return NULL;
    for(Cls *k=w->a->il2cpp_object_get_class(o);k;k=w->a->il2cpp_class_get_parent(k)) {
        Field *f=w->a->il2cpp_class_get_field_from_name(k,name);if(!f)continue;
        if((w->a->il2cpp_field_get_flags(f)&0x10)||!type_is(w,w->a->il2cpp_field_get_type(f),type))continue;
        return f;
    }
    return NULL;
}
static int read_field(Work *w,Obj *o,const char *name,const char *type,void *out) {
    Field *f=field_info(w,o,name,type);if(!f)return fail(w,name);
    w->a->il2cpp_field_get_value(o,f,out);return 1;
}
static Obj *parse(Work *w,const char *name,const char *text) {
    Obj *s=root(w,w->a->il2cpp_string_new(text));void *args[]={s};
    char type[80];snprintf(type,sizeof(type),"System.%s",name);
    const char *p[]={"System.String"};
    return invoke(w,method(w,klass(w,"System",name),"Parse",type,1,1,p),NULL,args);
}
static Obj *box_int(Work *w,int v) { char s[32];snprintf(s,sizeof(s),"%d",v);return parse(w,"Int32",s); }
static Obj *enum_value(Work *w,const CabbirdIl2CppTypeV1 *type,const char *name) {
    Obj *t=root(w,w->a->il2cpp_type_get_object(type)),*s=root(w,w->a->il2cpp_string_new(name));
    void *args[]={t,s};const char *p[]={"System.Type","System.String"};
    return invoke(w,method(w,klass(w,"System","Enum"),"Parse","System.Object",1,2,p),NULL,args);
}
static int set_field(Work *w,Obj *o,const char *name,const char *type,Obj *value) {
    Field *native=field_info(w,o,name,type);if(!native)return fail(w,name);
    if(value&&!type_is(w,w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(value)),type))return fail(w,"replacement field type mismatch");
    Obj *t=root(w,w->a->il2cpp_type_get_object(w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(o))));
    Obj *s=root(w,w->a->il2cpp_string_new(name));int flags=4|16|32;
    void *args[]={s,&flags};const char *p[]={"System.String","System.Reflection.BindingFlags"};
    Obj *f=invoke(w,method(w,w->a->il2cpp_object_get_class(t),"GetField","System.Reflection.FieldInfo",0,2,p),t,args);
    if(!f)return fail(w,"managed FieldInfo lookup failed");
    void *setargs[]={o,value};const char *sp[]={"System.Object","System.Object"};
    invoke(w,method(w,w->a->il2cpp_object_get_class(f),"SetValue","System.Void",0,2,sp),f,setargs);
    return !w->error[0];
}
static Obj *entity_data(Work *w,Obj *h) {
    Obj *e=get(w,h,"get_entity",BW ".Entity"),*d=NULL;
    if(e&&read_field(w,e,"data",BW ".BaseData",&d))return root(w,d);
    return NULL;
}
static int handle_entity_id(Work *w,Obj *h,int *id) {
    Obj *d=entity_data(w,h);
    return d&&int_get(w,d,"get_entityId",id);
}
static int same_entity(int expected,int actual) { return expected==actual; }
static int summon_matches(const Context *c,int config,int level,int camp,int owner_camp,int owner_id,int player_id) {
    return config==c->wanted_config&&level==c->wanted_level&&camp==owner_camp&&
           c->wanted_owner_id!=0&&same_entity(c->wanted_owner_id,owner_id)&&same_entity(c->wanted_owner_id,player_id);
}
static Obj *entity(Work *w,int id) {
    void *args[]={&id};const char *p[]={"System.Int32"};
    return invoke(w,method(w,w->manager,"GetEntity",HANDLE,1,1,p),NULL,args);
}
static Obj *all_monsters(Work *w,int *count) {
    Obj *list=invoke(w,method(w,w->manager,"GetAllMonsters",MONSTERS,1,0,NULL),NULL,NULL);
    if(!list||!int_get(w,list,"get_Count",count)||*count<0||*count>65536)return NULL;
    return list;
}
static Obj *item(Work *w,Obj *list,int i) {
    void *args[]={&i};const char *p[]={"System.Int32"};
    return invoke(w,method(w,w->a->il2cpp_object_get_class(list),"get_Item",HANDLE,0,1,p),list,args);
}
static int text(Work *w,Obj *o,char *out,size_t capacity) {
    if(!o||!type_is(w,w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(o)),"System.String"))return 0;
    int n=w->a->il2cpp_string_length(o);const WCHAR *s=(const WCHAR*)w->a->il2cpp_string_chars(o);
    if(n<0||n>4096||!s)return 0;
    while(n&&WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,n,NULL,0,NULL,NULL)>=(int)capacity){--n;if(n&&s[n-1]>=0xd800&&s[n-1]<=0xdbff)--n;}
    int bytes=n?WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,n,out,(int)capacity-1,NULL,NULL):0;
    out[bytes]=0;return bytes>0;
}
static int choose_index(unsigned count) {
    if(!count)return -1;
    ULONG x=0,threshold=(0u-count)%count;
    do { if(BCryptGenRandom(NULL,(PUCHAR)&x,sizeof(x),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)return -1; } while(x<threshold);
    return (int)(x%count);
}
static Obj *new_instance(Work *w,const CabbirdIl2CppTypeV1 *type) {
    Obj *t=root(w,w->a->il2cpp_type_get_object(type));const char *p[]={"System.Type"};void *args[]={t};
    return invoke(w,method(w,klass(w,"System","Activator"),"CreateInstance","System.Object",1,1,p),NULL,args);
}
static int capture_recipe(Work *w,Obj *data,Recipe *r) {
    for(size_t i=0;i<COUNT(recipe_fields);i++)if(!read_field(w,data,recipe_fields[i].name,recipe_fields[i].type,&r->values[i]))return 0;
    float corpse=0;if(!read_field(w,data,"corpseTime","System.Single",&corpse)||!isfinite(corpse))return fail(w,"boss corpse time is invalid");
    memcpy(&r->corpse_bits,&corpse,sizeof(corpse));
    Obj *skills=NULL;if(!read_field(w,data,"randPropSkills","System.Collections.Generic.List<System.Int32>",&skills))return 0;
    if(skills){
        root(w,skills);if(!int_get(w,skills,"get_Count",&r->skill_count))return 0;
        if(r->skill_count<0||r->skill_count>SKILL_CAPACITY)return fail(w,"boss skill list exceeds save capacity");
        const char *p[]={"System.Int32"};
        for(int i=0;i<r->skill_count;i++){void *args[]={&i};Obj *v=invoke(w,method(w,w->a->il2cpp_object_get_class(skills),"get_Item","System.Int32",0,1,p),skills,args);if(!scalar(w,v,"System.Int32",&r->skills[i],4))return 0;}
    }
    return !w->error[0];
}
static Obj *saved_template(Work *w,Source *s,const Method *create) {
    if(s->data){Obj *original=root(w,w->a->il2cpp_gchandle_get_target(s->data));return invoke(w,method(w,klass(w,"System","Object"),"MemberwiseClone","System.Object",0,0,NULL),original,NULL);}
    Obj *data=new_instance(w,w->a->il2cpp_method_get_param(create,0));if(!data)return NULL;
    if(!set_field(w,data,"configID","System.Int32",box_int(w,s->row.config)))return NULL;
    for(size_t i=0;i<COUNT(recipe_fields);i++){
        Obj *v=NULL;
        if(!strcmp(recipe_fields[i].type,"System.Int32"))v=box_int(w,s->recipe.values[i]);
        else {Field *f=field_info(w,data,recipe_fields[i].name,recipe_fields[i].type);char n[32];snprintf(n,sizeof(n),"%d",s->recipe.values[i]);if(f)v=enum_value(w,w->a->il2cpp_field_get_type(f),n);}
        if(!v||!set_field(w,data,recipe_fields[i].name,recipe_fields[i].type,v))return NULL;
    }
    const char *fp[]={"System.Int32"};void *fa[]={&s->recipe.corpse_bits};
    Obj *corpse=invoke(w,method(w,klass(w,"System","BitConverter"),"Int32BitsToSingle","System.Single",1,1,fp),NULL,fa);
    if(!corpse||!set_field(w,data,"corpseTime","System.Single",corpse))return NULL;
    if(s->recipe.skill_count){
        const char *type="System.Collections.Generic.List<System.Int32>";Field *f=field_info(w,data,"randPropSkills",type);
        Obj *list=f?new_instance(w,w->a->il2cpp_field_get_type(f)):NULL;if(!list)return NULL;
        const char *p[]={"System.Int32"};
        for(int i=0;i<s->recipe.skill_count;i++){void *args[]={&s->recipe.skills[i]};invoke(w,method(w,w->a->il2cpp_object_get_class(list),"Add","System.Void",0,1,p),list,args);if(w->error[0])return NULL;}
        if(!set_field(w,data,"randPropSkills",type,list))return NULL;
    }
    return data;
}
static int rooted_sources(Context *c){for(int i=0;i<c->count;i++)if(c->sources[i].data)return 1;return 0;}
static int source_index(Context *c,int config) { for(int i=0;i<c->count;i++)if(c->sources[i].row.config==config)return i;return -1; }
static void clear_sources(Work *w) { for(int i=0;i<w->c->count;i++)drop(w,&w->c->sources[i].data);w->c->ceiling=0; }

/* ponytail: this proven table supplies the highest configured WORLD monster level;
 * upgrade to a verified per-boss cap before claiming a universal boss level cap. */
static int level_ceiling(Work *w) {
    Cls *table=klass(w,TB,"TDWorldDifficultyObjLevelTable");unsigned char yes=1;
    const char *p[]={"System.Boolean"};void *args[]={&yes};
    Obj *t=invoke(w,method(w,table,"GetInstance",TB ".TDWorldDifficultyObjLevelTable",1,1,p),NULL,args);
    Obj *en=get(w,t,"System.Collections.IEnumerable.GetEnumerator","System.Collections.IEnumerator");
    if(!en)return fail(w,"world difficulty table enumeration unavailable");
    int best=0,ended=0;
    for(int i=0;i<32768;i++) {
        size_t mark=w->root_count;
        int more=bool_get(w,en,"MoveNext");
        if(w->error[0]){release_to(w,mark);return 0;}
        if(!more){ended=1;release_to(w,mark);break;}
        Obj *pair=get(w,en,"System.Collections.IEnumerator.get_Current","System.Object");
        Obj *row=get(w,pair,"get_Value",TB ".TDWorldDifficultyObjLevel");int level=0;
        if(!int_get(w,row,"get_monsterLevel",&level)){release_to(w,mark);return 0;}
        if(level>best)best=level;
        release_to(w,mark);
    }
    get(w,en,"Dispose","System.Void");
    if(!ended||best<=0)return fail(w,"no finite positive configured monster level");
    w->c->ceiling=best;return 1;
}
static int scan(Work *w) {
    Context *c=w->c;
    if(!level_ceiling(w))return 0;
    Cls *boss_enum=klass(w,BW,"EMonsterType");Field *f=boss_enum?w->a->il2cpp_class_get_field_from_name(boss_enum,"BOSS"):NULL;
    if(!f||!(w->a->il2cpp_field_get_flags(f)&0x40)||!type_is(w,w->a->il2cpp_field_get_type(f),BW ".EMonsterType"))return fail(w,"BOSS enum constant unavailable");
    int boss=-1;w->a->il2cpp_field_static_get_value(f,&boss);
    int n=0;Obj *list=all_monsters(w,&n);if(!list)return fail(w,"monster collection unavailable");
    Cls *monster=klass(w,BW,"MonsterData");if(!monster)return fail(w,"MonsterData unavailable");
    for(int i=0;i<n;i++) {
        size_t mark=w->root_count;Obj *h=item(w,list,i),*d=entity_data(w,h);
        if(w->error[0])return 0;
        if(!d||!w->a->il2cpp_class_is_assignable_from(monster,w->a->il2cpp_object_get_class(d))){release_to(w,mark);continue;}
        int kind=0,config=0;
        Obj *bt=get(w,d,"get_monsterType",BW ".EMonsterType");
        if(!scalar(w,bt,BW ".EMonsterType",&kind,4))return 0;
        if(kind!=boss||!bool_get(w,d,"get_IsWorldMonster")||!bool_get(w,d,"get_active")||bool_get(w,d,"get_isWaitDelete")){release_to(w,mark);continue;}
        if(!int_get(w,d,"get_configId",&config))return 0;
        int index=source_index(c,config);
        if((index>=0&&c->sources[index].data)||(index<0&&c->count==CAPACITY)){release_to(w,mark);continue;}
        Obj *unit=get(w,d,"get_BelongUnit",AZ ".EnemyUnit");
        Obj *data=get(w,unit,"GetMonsterCreateData",BW ".EntityManager.CreateMonsterData");
        if(!data){if(!w->error[0])fail(w,"boss has no reusable world creation record");return 0;}
        int actual=0;if(!read_field(w,data,"configID","System.Int32",&actual)||actual!=config)return fail(w,"boss creation record identity mismatch");
        /* Keep a sanitized VALUE copy, never the live boss or its server-owned group. */
        if(!set_field(w,data,"belongUnit",AZ ".EnemyUnit",NULL)||!set_field(w,data,"owner",HANDLE,NULL))return 0;
        Source learned={0};learned.row.config=config;
        if(!int_get(w,d,"get_level",&learned.row.level)||learned.row.level<=0)return fail(w,"boss level is invalid");
        text(w,get(w,d,"GetMonsterNameString","System.String"),learned.row.name,sizeof(learned.row.name));
        if(!learned.row.name[0])snprintf(learned.row.name,sizeof(learned.row.name),"#%d",config);
        if(w->error[0]||!capture_recipe(w,data,&learned.recipe))return 0;
        learned.data=keep(w,data);if(!learned.data)return 0;
        AcquireSRWLockExclusive(&c->lock);
        if(index<0)index=c->count++;
        c->sources[index]=learned;++c->library_revision;
        ReleaseSRWLockExclusive(&c->lock);release_to(w,mark);
    }
    return !w->error[0];
}
static int finish_system_task(Work *w);
static int release_threats(Work *w,int boss);
static int cancel_owned(Work *w);
static void forget_summon(Work *w) {
    Context *c=w->c;
    c->requested=0;c->removing=0;c->removal_pending=0;c->summon_initialized=0;c->initialized=0;c->combat_requested=0;c->was_in_battle=0;c->system_stage=0;c->entity_id=0;c->next_battle_request=0;
    c->wanted_config=0;c->wanted_level=0;c->wanted_owner_id=0;
    drop(w,&c->owned);drop(w,&c->owner);drop(w,&c->system_task);
    c->applied_attack_scale=0;c->next_cast=0;c->skill_cursor=0;
    w->m.entity=0;w->m.level=0;w->m.target=0;w->m.checked=0;w->m.hp=0;w->m.max_hp=0;
    w->m.state=c->count?ST_SCANNED:ST_IDLE;
}
static int settle_removal(Work *w,Obj *h) {
    Context *c=w->c;if(!c->requested||!c->removing)return 1;
    w->m.state=ST_REMOVING;
    if(c->removal_pending){
        if(c->system_task&&!finish_system_task(w))return !w->error[0];
        c->removal_pending=0;c->removing=0;
        return cancel_owned(w);
    }
    if(h)return 1;
    const char *p[]={"System.Int32"};void *args[]={&c->entity_id};
    Obj *pre=invoke(w,method(w,w->manager,"GetPreloadComponent",BW ".PreloadComponent",1,1,p),NULL,args);
    if(w->error[0])return 0;
    /* Native cancellation is acknowledged before the manager retires its entry. */
    if(pre&&!bool_get(w,pre,"get_cancelPreload"))return !w->error[0];
    forget_summon(w);return 1;
}
static int cancel_owned(Work *w) {
    Context *c=w->c;if(!c->requested)return 1;
    const char *p[]={"System.Int32"};void *args[]={&c->entity_id};
    Obj *h=entity(w,c->entity_id);
    if(w->error[0])return 0;
    if(h&&c->owned) {
        int owned_id=0,current_id=0;
        if(!handle_entity_id(w,w->a->il2cpp_gchandle_get_target(c->owned),&owned_id)||
           !handle_entity_id(w,h,&current_id)||!same_entity(c->entity_id,owned_id)||!same_entity(owned_id,current_id))
            return fail(w,"entity identity changed; refusing unrelated removal");
    }
    if(h&&!c->owned) {
        Obj *d=entity_data(w,h);int id=0,config=0,level=0;
        /* Native creation can leave owner unset; Recall still owns its returned ID.
         * Match the request and reject real world entities before removing it. */
        if(!d||!int_get(w,d,"get_entityId",&id)||!int_get(w,d,"get_configId",&config)||
           !int_get(w,d,"get_level",&level)||id!=c->entity_id||config!=c->wanted_config||level!=c->wanted_level||
           bool_get(w,d,"get_IsWorldMonster")||w->error[0])return fail(w,"pending summon identity mismatch");
    }
    if(!release_threats(w,c->entity_id))return 0;
    if(c->system_task&&!finish_system_task(w)){
        if(w->error[0])return 0;
        c->removing=1;c->removal_pending=1;w->m.state=ST_REMOVING;return 1;
    }
    if(!h) {
        Obj *pre=invoke(w,method(w,w->manager,"GetPreloadComponent",BW ".PreloadComponent",1,1,p),NULL,args);
        if(w->error[0])return 0;
        if(pre){
            /* The private Cancel only disposes token sources. The public setter
             * also marks the request cancelled and propagates to child preloads. */
            const char *bp[]={"System.Boolean"};unsigned char yes=1;void *ba[]={&yes};
            invoke(w,method(w,w->a->il2cpp_object_get_class(pre),"set_cancelPreload","System.Void",0,1,bp),pre,ba);
            if(w->error[0])return 0;
            if(!bool_get(w,pre,"get_cancelPreload"))return fail(w,"native preload cancellation was not acknowledged");
        }
    } else {
        invoke(w,method(w,w->manager,"RemoveEntityWithEntityId","System.Void",1,1,p),NULL,args);
        if(w->error[0])return 0;
    }
    /* A retained request blocks replacement until cancellation/removal is observed. */
    c->removing=1;w->m.state=ST_REMOVING;return 1;
}
static Obj *table_row(Work *w,const char *name,int id) {
    char type[128],table[128];snprintf(type,sizeof(type),TB ".%s",name);snprintf(table,sizeof(table),"%sTable",name);
    const char *p[]={"System.Int32"};void *args[]={&id};
    return invoke(w,method(w,klass(w,TB,table),"GetData",type,1,1,p),NULL,args);
}
static int boss_level(Work *w,const Source *source) {
    int kind=0,property_id=0,base_id=0,actual=0;
    Obj *enemy=table_row(w,"TDEnemy",source->row.config);
    Obj *pack=source->recipe.values[3]>0?table_row(w,"TDEnemyPack",source->recipe.values[3]):NULL;
    if(w->error[0]||!enemy)return 0;
    if(pack&&(!int_get(w,pack,"get_templateID",&kind)||!int_get(w,pack,"get_propertyId",&property_id)))return 0;
    if(!kind&&!int_get(w,enemy,"get_enemyType",&kind))return 0;
    if(!property_id&&!int_get(w,enemy,"get_propertyId",&property_id))return 0;
    Obj *property=table_row(w,"TDUnitProperty",property_id);
    if(!property||!int_get(w,property,"get_baseAttributeId",&base_id))return 0;
    Obj *base=table_row(w,"TDTemplateValue",base_id);
    if(!base||!int_get(w,base,"get_id",&actual)||actual!=base_id)return fail(w,"boss base attribute template is unavailable");
    int64_t family=((int64_t)kind+3000)*1000;
    if(kind<=0||family<=0||family>INT32_MAX||w->c->ceiling<=0||w->c->ceiling>=1000)return fail(w,"boss growth template range is invalid");
    /* The world ceiling can exceed this boss family's shipped growth rows. */
    for(int level=w->c->ceiling;level>0;--level){
        size_t mark=w->root_count;int64_t id=family+level;
        if(id>INT32_MAX)return fail(w,"boss growth template id overflow");
        Obj *growth=table_row(w,"TDTemplateValue",(int)id);
        int valid=growth&&int_get(w,growth,"get_id",&actual)&&actual==(int)id;
        release_to(w,mark);if(w->error[0])return 0;
        if(valid)return level;
    }
    return fail(w,"no configured boss growth level is available");
}
static int spawn(Work *w,int index,Obj *owner,Obj *owner_data) {
    Context *c=w->c;
    if(c->requested)return fail(w,"recall the existing summon before creating another");
    if(index<0||index>=c->count)return fail(w,"scan a loaded world boss before summoning");
    if(c->ceiling<=0)return fail(w,"configured monster level has not been read");
    int owner_id=0;if(!int_get(w,owner_data,"get_entityId",&owner_id))return 0;
    const char *create_params[]={BW ".EntityManager.CreateMonsterData","System.Action<" HANDLE ">",BW ".ExternalManager.ELoadMode","System.Action<" BW ".MonsterData>","YooAsset.LoadPriority"};
    const Method *create=method(w,w->manager,"CreateMonsterEntity","System.Int32",1,5,create_params);
    if(!create)return fail(w,"CreateMonsterEntity signature unavailable");
    int level=boss_level(w,&c->sources[index]);if(level<=0)return 0;
    Obj *data=saved_template(w,&c->sources[index],create);
    if(!data)return 0;
    Obj *zero=box_int(w,0),*lv=box_int(w,level),*yes=parse(w,"Boolean","True"),*no=parse(w,"Boolean","False");
    Obj *camp=get(w,owner_data,"get_campType",BW ".ECampType");
    Obj *pos=get(w,owner_data,"GetPosition","UnityEngine.Vector3"),*rot=get(w,owner_data,"GetRotation","UnityEngine.Quaternion");
    float x=0,z=0;
    if(!read_field(w,pos,"x","System.Single",&x)||!read_field(w,pos,"z","System.Single",&z)||!isfinite(x)||!isfinite(z))return fail(w,"player position unavailable");
    char xs[48],zs[48];snprintf(xs,sizeof(xs),"%.9g",(double)x+5.0+6.0*(c->slot%2));snprintf(zs,sizeof(zs),"%.9g",(double)z+6.0*(c->slot/2));
    Obj *new_x=parse(w,"Single",xs),*new_z=parse(w,"Single",zs);
    if(!set_field(w,pos,"x","System.Single",new_x)||!set_field(w,pos,"z","System.Single",new_z))return 0;
    Field *network=field_info(w,data,"networkState",NET);if(!network)return fail(w,"networkState field unavailable");
    Obj *local_ai=enum_value(w,w->a->il2cpp_field_get_type(network),"LocalControlled");
    if(!zero||!lv||!yes||!no||!camp||!pos||!rot||!local_ai||w->error[0])return 0;
    if(!set_field(w,data,"lv","System.Int32",lv)||!set_field(w,data,"campType",BW ".ECampType",camp)||
       !set_field(w,data,"owner",HANDLE,owner)||!set_field(w,data,"position","UnityEngine.Vector3",pos)||
       !set_field(w,data,"rotation","UnityEngine.Quaternion",rot)||!set_field(w,data,"networkState",NET,local_ai)||
       !set_field(w,data,"isSummon","System.Boolean",yes)||!set_field(w,data,"isAOIManaged","System.Boolean",no)||
       !set_field(w,data,"isWorldMonster","System.Boolean",no)||!set_field(w,data,"isPreloadCreate","System.Boolean",no)||
       !set_field(w,data,"hideViewWhenCreate","System.Boolean",no)||!set_field(w,data,"createWithEffect","System.Boolean",yes)||
       !set_field(w,data,"guid","System.Int32",zero)||!set_field(w,data,"spawnerId","System.Int32",zero)||
       !set_field(w,data,"waveId","System.Int32",zero)||!set_field(w,data,"subWaveId","System.Int32",zero)||
       !set_field(w,data,"injectAttrs","System.Collections.Generic.List<" BW ".AttrInfo>",NULL)||
       !set_field(w,data,"attScale","System.Collections.Generic.List<" BW ".AttScale>",NULL))return 0;
    int actual=0;if(!read_field(w,data,"lv","System.Int32",&actual)||actual!=level)return fail(w,"level mutation was not retained");
    Obj *actual_owner=NULL;if(!read_field(w,data,"owner",HANDLE,&actual_owner)||actual_owner!=owner)return fail(w,"owner mutation was not retained");
    Obj *mode=enum_value(w,w->a->il2cpp_method_get_param(create,2),"Async");
    Obj *priority=enum_value(w,w->a->il2cpp_method_get_param(create,4),"Mid");
    if(!mode||!priority||w->error[0])return 0;
    c->owner=keep(w,owner);if(!c->owner)return 0;
    void *args[]={w->a->il2cpp_object_unbox(data),NULL,w->a->il2cpp_object_unbox(mode),NULL,w->a->il2cpp_object_unbox(priority)};
    Obj *result=invoke(w,create,NULL,args);int id=0;
    if(!scalar(w,result,"System.Int32",&id,4)||!id){drop(w,&c->owner);return fail(w,"native creation returned no entity id");}
    c->entity_id=id;c->wanted_config=c->sources[index].row.config;c->wanted_level=level;c->wanted_owner_id=owner_id;
    c->requested=1;c->removing=0;c->summon_initialized=0;c->initialized=0;c->combat_requested=0;c->was_in_battle=0;c->system_stage=0;c->removal_pending=0;c->next_battle_request=0;c->deadline=GetTickCount64()+15000;
    w->m.entity=id;w->m.level=0;w->m.target=0;w->m.hp=0;w->m.max_hp=0;
    w->m.state=ST_LOADING;return 1;
}
static int vector(Work *w,Obj *data,float out[3]) {
    Obj *p=get(w,data,"GetPosition","UnityEngine.Vector3");
    return read_field(w,p,"x","System.Single",&out[0])&&read_field(w,p,"y","System.Single",&out[1])&&read_field(w,p,"z","System.Single",&out[2])&&isfinite(out[0])&&isfinite(out[1])&&isfinite(out[2]);
}
static int initialize_summon(Work *w,Obj *d,Obj *owner) {
    const char *hp[]={HANDLE},*bp[]={"System.Boolean"},*np[]={NET};
    Cls *k=w->a->il2cpp_object_get_class(d);
    const Method *set_owner=method(w,k,"SetOwner","System.Void",0,1,hp);
    const Method *set_local=method(w,k,"SetIsLocalLogic","System.Void",0,1,bp);
    const Method *set_network=method(w,k,"SetPlayerNetworkState","System.Void",0,1,np);
    if(!set_owner||!set_local||!set_network)return fail(w,"summon initialization signature unavailable");
    Obj *network=enum_value(w,w->a->il2cpp_method_get_param(set_network,0),"LocalControlled");
    if(!network||w->error[0])return 0;
    void *ha[]={argument(w,owner)},*na[]={argument(w,network)};unsigned char yes=1;void *ba[]={&yes};
    invoke(w,set_owner,d,ha);if(w->error[0])return 0;
    invoke(w,set_network,d,na);if(w->error[0])return 0;
    invoke(w,set_local,d,ba);if(w->error[0])return 0;
    /* Skill behaviors require main control as well as local numerical logic. */
    return bool_get(w,d,"get_isMainControl")?1:fail(w,"summon did not retain local main control");
}
static int summon_initialization_ready(Work *w,Obj *h) {
    Obj *e=get(w,h,"get_entity",BW ".Entity");
    return e?bool_get(w,e,"get_isReady"):fail(w,"summon entity unavailable before native initialization");
}
static Obj *find_system(Work *w,Obj *e,const char *name) {
    Obj *list=get(w,e,"get_m_systems","System.Collections.Generic.List<" BW ".ISystem>");int n=0;
    if(!list||!int_get(w,list,"get_Count",&n)||n<0||n>256){fail(w,"entity system collection unavailable");return NULL;}
    for(int i=0;i<n;i++){
        size_t mark=w->root_count;const char *p[]={"System.Int32"};void *args[]={&i};
        Obj *s=invoke(w,method(w,w->a->il2cpp_object_get_class(list),"get_Item",BW ".ISystem",0,1,p),list,args);
        if(s&&type_is(w,w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(s)),name))return s;
        release_to(w,mark);if(w->error[0])return NULL;
    }
    return NULL;
}
static int finish_system_task(Work *w) {
    Context *c=w->c;if(!c->system_task)return 1;
    size_t mark=w->root_count;
    Obj *task=root(w,w->a->il2cpp_gchandle_get_target(c->system_task));
    Obj *awaiter=get(w,task,"GetAwaiter","Cysharp.Threading.Tasks.UniTask.Awaiter");
    if(!awaiter){if(w->error[0])drop(w,&c->system_task);release_to(w,mark);return 0;}
    int done=bool_get(w,awaiter,"get_IsCompleted");
    if(w->error[0]){drop(w,&c->system_task);release_to(w,mark);return 0;}
    if(!done){release_to(w,mark);return 0;}
    get(w,awaiter,"GetResult","System.Void");
    drop(w,&c->system_task);release_to(w,mark);return !w->error[0];
}
static int add_local_system(Work *w,Obj *e,const char *name) {
    const char *native_p[]={BW ".ISystem","System.Nullable<System.Threading.CancellationToken>","System.Boolean"};
    if(!method(w,w->a->il2cpp_object_get_class(e),"AddSystem","Cysharp.Threading.Tasks.UniTask",0,3,native_p))return fail(w,"Entity.AddSystem signature unavailable");
    Cls *k=klass(w,BW,name);if(!k)return fail(w,"native local system class unavailable");
    Obj *type=root(w,w->a->il2cpp_type_get_object(w->a->il2cpp_class_get_type(k)));
    const char *cp[]={"System.Type"};void *ca[]={type};
    Obj *system=invoke(w,method(w,klass(w,"System","Activator"),"CreateInstance","System.Object",1,1,cp),NULL,ca);
    if(!system||!w->a->il2cpp_class_is_assignable_from(klass(w,BW,"ISystem"),w->a->il2cpp_object_get_class(system)))return fail(w,"native system construction failed");
    Obj *et=root(w,w->a->il2cpp_type_get_object(w->a->il2cpp_class_get_type(w->a->il2cpp_object_get_class(e))));
    Obj *s=root(w,w->a->il2cpp_string_new("AddSystem"));int flags=4|16;
    const char *mp[]={"System.String","System.Reflection.BindingFlags"};void *ma[]={s,&flags};
    Obj *m=invoke(w,method(w,w->a->il2cpp_object_get_class(et),"GetMethod","System.Reflection.MethodInfo",0,2,mp),et,ma);
    if(!m)return fail(w,"managed AddSystem lookup failed");
    Obj *ot=root(w,w->a->il2cpp_type_get_object(w->a->il2cpp_class_get_type(klass(w,"System","Object"))));int n=3;
    const char *ap[]={"System.Type","System.Int32"};void *aa[]={ot,&n};
    Obj *args=invoke(w,method(w,klass(w,"System","Array"),"CreateInstance","System.Array",1,2,ap),NULL,aa);
    if(!args)return fail(w,"managed system arguments unavailable");
    /* execute=false skips registration AND Initialize in the native AddSystemInit. */
    Obj *values[]={system,NULL,parse(w,"Boolean","True")};if(w->error[0])return -1;
    const char *sp[]={"System.Object","System.Int32"};
    for(int i=0;i<3;i++){void *sa[]={values[i],&i};invoke(w,method(w,w->a->il2cpp_object_get_class(args),"SetValue","System.Void",0,2,sp),args,sa);if(w->error[0])return 0;}
    /* Reflection supplies default Nullable<CancellationToken>; Entity.AddSystem
     * owns initialization, update registration and teardown of the native system. */
    const char *ip[]={"System.Object","System.Object[]"};void *ia[]={e,args};
    Obj *task=invoke(w,method(w,w->a->il2cpp_object_get_class(m),"Invoke","System.Object",0,2,ip),m,ia);
    if(!task)return -1;
    w->c->system_task=keep(w,task);if(!w->c->system_task)return -1;
    if(finish_system_task(w))return 1;
    return w->error[0]?-1:0;
}
static int initialize_local_systems(Work *w,Obj *h) {
    Context *c=w->c;Obj *e=get(w,h,"get_entity",BW ".Entity");
    if(!e)return fail(w,"summon entity unavailable for system initialization");
    if(c->system_task){
        if(!finish_system_task(w))return 0;
        ++c->system_stage;
    }
    if(c->system_stage==0){
        Obj *remote=find_system(w,e,BW ".RemoteAliveSkillSystem");if(w->error[0])return 0;
        if(remote){
            const char *p[]={BW ".ISystem"};void *args[]={remote};
            invoke(w,method(w,w->a->il2cpp_object_get_class(e),"RemoveSystem","System.Void",0,1,p),e,args);
            if(w->error[0])return 0;
        }
        c->system_stage=1;
    }
    if(c->system_stage==1){
        Obj *skill=find_system(w,e,BW ".AliveSkillSystem");if(w->error[0])return 0;
        if(!skill){int added=add_local_system(w,e,"AliveSkillSystem");if(added<0)return 0;if(!added)return 0;}
        c->system_stage=2;
    }
    if(c->system_stage==2){
        Obj *skill=find_system(w,e,BW ".AliveSkillSystem");if(w->error[0])return 0;
        if(!skill)return fail(w,"local skill system did not register");
        Obj *graph=find_system(w,e,BW ".AliveGraphSystem");if(w->error[0])return 0;
        if(!graph){int added=add_local_system(w,e,"AliveGraphSystem");if(added<0)return 0;if(!added)return 0;}
        c->system_stage=3;
    }
    if(c->system_stage==3){
        Obj *skill=find_system(w,e,BW ".AliveSkillSystem"),*graph=find_system(w,e,BW ".AliveGraphSystem");
        if(w->error[0])return 0;
        if(!skill||!graph)return fail(w,"native local combat systems did not register");
        Obj *remote=find_system(w,e,BW ".RemoteAliveSkillSystem");if(w->error[0])return 0;
        if(remote)return fail(w,"remote skill system remained after local initialization");
        c->system_stage=4;
    }
    return c->system_stage==4;
}
static int combat_ready(Work *w,Obj *h) {
    Context *c=w->c;Obj *e=get(w,h,"get_entity",BW ".Entity");
    if(!e)return fail(w,"summon entity unavailable for combat");
    int battle=bool_get(w,e,"get_IsInBattle");if(w->error[0])return 0;
    ULONGLONG now=GetTickCount64();
    if(!battle){
        if(c->was_in_battle){c->was_in_battle=0;c->deadline=now+15000;c->next_battle_request=0;}
        if(!c->combat_requested){c->combat_requested=1;c->deadline=now+15000;c->next_battle_request=0;}
        /* A battle can end when the current target dies. Retry the native
         * transition at a bounded cadence so a later nearby target can be found. */
        if(now>=c->next_battle_request){
            c->next_battle_request=now+1000;
            get(w,e,"CutToBattle","System.Void");if(w->error[0])return 0;
        }
        w->m.state=ST_LOADING;
        if(now>c->deadline){c->deadline=now+15000;return fail(w,"native combat did not enter battle within 15 seconds; the summon stays active");}
        return 0;
    }
    c->was_in_battle=1;c->next_battle_request=0;
    if(!c->combat_requested){c->combat_requested=1;c->deadline=now+15000;}
    /* Battle transition can replace native systems; initialize only after it. */
    if(battle){
        if(c->initialized){
            Obj *skill=find_system(w,e,BW ".AliveSkillSystem"),*graph=find_system(w,e,BW ".AliveGraphSystem"),*remote=find_system(w,e,BW ".RemoteAliveSkillSystem");
            if(w->error[0])return 0;
            if(!skill||!graph||remote){c->initialized=0;c->system_stage=0;c->deadline=GetTickCount64()+15000;}
        }
        if(c->initialized||initialize_local_systems(w,h))c->initialized=1;
        else if(w->error[0])return 0;
    }
    Obj *ai=battle&&c->initialized?get(w,e,"get_ai",BW ".NodeCanvas.BehaviourTrees.BehaviourTreeOwner"):NULL;
    if(ai&&!bool_get(w,ai,"get_isRunning")){
        /* AliveEntity.ResumeAI is a no-op in the observed client. Start the
         * actual graph owner as native AliveGraphSystem.ChangeAI does. */
        get(w,ai,"ManualStart","System.Void");
        if(!w->error[0])get(w,ai,"StartGraph","System.Void");
    }
    if(w->error[0])return 0;
    if(ai&&bool_get(w,ai,"get_isRunning"))return 1;
    w->m.state=ST_LOADING;
    if(GetTickCount64()>c->deadline){
        /* The graph can still start once the entity settles into battle, so the
         * wait is renewed instead of ending the request for good. */
        c->deadline=GetTickCount64()+15000;
        return fail(w,"native combat AI is not running yet; the summon stays active");
    }
    return 0;
}
static int combat_target(Work *w,Obj *d,Obj *target) {
    Obj *ai=get(w,d,"get_aiProperty",BW ".AIProperty");
    if(!ai)return fail(w,"summon AI property unavailable");
    const char *p[]={HANDLE};void *args[]={argument(w,target)};
    /* EnemyTargetSelector rewrites its blackboard result from taunt/threat
     * selection every frame; a lock/AI-property write alone does not bind it. */
    invoke(w,method(w,w->a->il2cpp_object_get_class(d),"SetTauntTarget","System.Void",0,1,p),d,args);
    if(w->error[0])return 0;
    invoke(w,method(w,w->a->il2cpp_object_get_class(d),"SetLockTarget","System.Void",0,1,p),d,args);
    if(w->error[0])return 0;
    invoke(w,method(w,w->a->il2cpp_object_get_class(ai),"SetTargetEntity","System.Void",0,1,p),ai,args);
    if(w->error[0])return 0;
    /* Native SetBehaviorTreeTarget dereferences a live handle and throws for
     * null; its getter resolves this metadata-defined entity-id field. */
    if(!target)return set_field(w,ai,"behaviorTreeTargetEntityId","System.Int32",box_int(w,0));
    invoke(w,method(w,w->a->il2cpp_object_get_class(ai),"SetBehaviorTreeTarget","System.Void",0,1,p),ai,args);
    return !w->error[0];
}

static Context *coordinator(Context *c){return c->parent?c->parent:c;}
static Context *companion_at(Context *c,int i){return i?c->companions[i-1]:c;}
static int companion_count(Context *c){int n=0;for(int i=0;i<COMPANIONS;i++){Context *v=companion_at(c,i);if(v&&v->requested)++n;}return n;}
static int has_threats(Context *c){for(int i=0;i<THREATS;i++)if(c->threats[i].handle)return 1;return 0;}
/* A recorded taunt target is only restorable while its entity still exists;
 * a vanished target must clear the assignment rather than revive a stale handle. */
static int previous_target(Work *w,Obj *stored,Obj **out) {
    if(!stored)return 0;
    int id=0;
    if(!handle_entity_id(w,stored,&id)||id==0)return 0;
    Obj *live=entity(w,id);
    if(w->error[0])return 0;
    if(!live)return 0;
    *out=stored;return 1;
}
static int release_threat(Work *w,Threat *t){
    if(!t->handle)return 1;
    Obj *h=entity(w,t->entity);if(w->error[0])return 0;
    if(h){
        int original=0;if(!handle_entity_id(w,w->a->il2cpp_gchandle_get_target(t->handle),&original)||original!=t->entity)return fail(w,"enemy identity changed before restoring taunt");
        Obj *d=entity_data(w,h),*current=get(w,d,"get_tauntTarget",HANDLE);int target=0;
        if(current&&!handle_entity_id(w,current,&target))return 0;
        if(target==t->boss){
            /* Restore the original taunt target only while that entity still
             * exists; a destroyed target must clear the assignment instead of
             * resurrecting a stale handle. */
            Obj *previous=NULL;
            if(t->previous)previous_target(w,w->a->il2cpp_gchandle_get_target(t->previous),&previous);
            const char *p[]={HANDLE};void *a[]={argument(w,previous)};
            invoke(w,method(w,w->a->il2cpp_object_get_class(d),"SetTauntTarget","System.Void",0,1,p),d,a);
            if(w->error[0])return 0;
        }
    }
    drop(w,&t->handle);drop(w,&t->previous);memset(t,0,sizeof(*t));return 1;
}
static int release_threats(Work *w,int boss){
    Context *c=coordinator(w->c);
    for(int i=0;i<THREATS;i++)if(c->threats[i].handle&&(!boss||c->threats[i].boss==boss)){
        size_t mark=w->root_count;int ok=release_threat(w,&c->threats[i]);release_to(w,mark);if(!ok)return 0;
    }
    return 1;
}
static int apply_attack_scale(Work *w,Obj *alive){
    Context *c=w->c,*shared=coordinator(c);int scale=0;
    AcquireSRWLockShared(&shared->lock);scale=shared->attack_scale;ReleaseSRWLockShared(&shared->lock);
    if(scale<1||scale>100)return fail(w,"summon attack scale must be 1..100");
    Cls *k=klass(w,BW,"EBattlePropertyType");Field *f=k?w->a->il2cpp_class_get_field_from_name(k,"ATK"):NULL;int id=0;
    if(!f||!(w->a->il2cpp_field_get_flags(f)&0x40)||!type_is(w,w->a->il2cpp_field_get_type(f),BW ".EBattlePropertyType"))return fail(w,"native ATK property identifier unavailable");
    w->a->il2cpp_field_static_get_value(f,&id);const char *p[]={"System.Int32"};void *a[]={&id};
    Obj *prop=invoke(w,method(w,w->a->il2cpp_object_get_class(alive),"GetBattlePropertyData",BW ".BattlePropertyData",0,1,p),alive,a);
    if(!prop)return fail(w,"summon ATK property unavailable");
    float base=0,extra=0;
    if(!scalar(w,get(w,prop,"get_baseValue","System.Single"),"System.Single",&base,4)||
       !scalar(w,get(w,prop,"get_externalExtraValue","System.Single"),"System.Single",&extra,4))return 0;
    if(!isfinite(base)||base<=0||!isfinite(extra)||extra<0)return fail(w,"summon ATK property is invalid");
    /* The native base value already contains the external extra this plugin
     * wrote, so the multiplier must be applied to the template part only.
     * Using the inflated base would compound the bonus on every tick. */
    float template=base-extra;
    if(!(template>0))template=base;
    float desired=template*(float)(scale-1);
    if(c->applied_attack_scale==scale&&extra==desired)return 1;
    const char *sp[]={"System.Single"};void *sa[]={&desired};
    invoke(w,method(w,w->a->il2cpp_object_get_class(prop),"SetExternalExtraValue","System.Void",0,1,sp),prop,sa);
    if(w->error[0])return 0;
    float actual=0;if(!scalar(w,get(w,prop,"get_externalExtraValue","System.Single"),"System.Single",&actual,4)||actual!=desired)return fail(w,"summon ATK scale read-back failed");
    c->attack_base=base;c->attack_extra=extra;c->applied_attack_scale=scale;
    char line[256];snprintf(line,sizeof(line),"BossCompanion entity=%d ATK template=%.5g current_base=%.5g original_extra=%.5g scale=%d applied_extra=%.5g",c->entity_id,(double)template,(double)base,(double)extra,scale,(double)actual);c->core->log(c->core->user,1,sv(line));return 1;
}
static int assist_skill(Work *w,Obj *h,Obj *d,Obj *target){
    Context *c=w->c;ULONGLONG now=GetTickCount64();if(!target||now<c->next_cast)return 1;
    Obj *e=get(w,h,"get_entity",BW ".Entity"),*system=find_system(w,e,BW ".AliveSkillSystem");
    if(!system)return fail(w,"local skill system unavailable for skill selection");
    Obj *current=get(w,system,"GetCurrentSkillPlayer",BW ".SkillPlayer");
    int busy=current&&bool_get(w,current,"IsInSkill");if(w->error[0])return 0;
    if(busy){c->next_cast=now+500;return 1;}
    Obj *property=get(w,d,"get_skillProperty",BW ".SkillProperty"),*skills=get(w,property,"get_skills","System.Collections.Generic.List<" BW ".SkillProperty.Skill>");int n=0;
    if(!skills||!int_get(w,skills,"get_Count",&n)||n<0||n>256)return fail(w,"native summon skill list unavailable");
    /* An unavailable skill should be reconsidered on the next tracking tick. */
    c->next_cast=now+500;
    const char *ip[]={"System.Int32"},*cp[]={BW ".SkillProperty.Skill",BW ".AliveData"},*castp[]={HANDLE,"System.Int32","System.Boolean"};
    Cls *utility=klass(w,BW,"SkillUtility");int best_id=0,best_index=0,best_priority=0;
    for(int j=0;j<n;j++){
        size_t mark=w->root_count;int index=(c->skill_cursor+j)%n,id=0,priority=0;void *ia[]={&index};
        Obj *skill=invoke(w,method(w,w->a->il2cpp_object_get_class(skills),"get_Item",BW ".SkillProperty.Skill",0,1,ip),skills,ia);
        if(!skill||!int_get(w,skill,"get_id",&id)||!int_get(w,skill,"get_aiCastPriority",&priority))return 0;
        if(id<=0||priority<=best_priority||bool_get(w,skill,"get_isPassive")||!bool_get(w,skill,"Ready")){release_to(w,mark);if(w->error[0])return 0;continue;}
        if(w->error[0])return 0;
        void *ca[]={skill,d};unsigned char allowed=0;
        if(!scalar(w,invoke(w,method(w,utility,"CanReleaseSkill","System.Boolean",1,2,cp),NULL,ca),"System.Boolean",&allowed,1))return 0;
        if(allowed){best_id=id;best_index=index;best_priority=priority;}
        release_to(w,mark);
    }
    if(best_id){
        unsigned char no=0;void *args[]={argument(w,h),&best_id,&no};
        invoke(w,method(w,utility,"CastSkill","System.Void",1,3,castp),NULL,args);if(w->error[0])return 0;
        c->next_cast=now+1000;c->skill_cursor=(best_index+1)%n;
        char line[192];snprintf(line,sizeof(line),"BossCompanion skill request entity=%d skill=%d priority=%d native_conditions=passed",c->entity_id,best_id,best_priority);c->core->log(c->core->user,1,sv(line));
    }
    return !w->error[0];
}

static int target_candidate(Work *w,Obj *target,Obj *self,Obj *camp,const Method *is_enemy,const float owner_at[3],const float self_at[3],float radius,float *distance){
    if(!target||target==self)return 0;
    Obj *d=entity_data(w,target);if(!d||!bool_get(w,d,"get_active")||bool_get(w,d,"get_isWaitDelete"))return 0;
    float at[3];if(!vector(w,d,at))return 0;
    float dx=at[0]-owner_at[0],dy=at[1]-owner_at[1],dz=at[2]-owner_at[2];
    if(dx*dx+dy*dy+dz*dz>radius*radius)return 0;
    Obj *alive=get(w,d,"get_aliveProperty",BW ".AliveProperty");float hp=0;
    if(!alive||!scalar(w,get(w,alive,"get_hp","System.Single"),"System.Single",&hp,4)||!isfinite(hp)||hp<=0)return 0;
    Obj *tc=get(w,d,"get_campType",BW ".ECampType");if(!tc)return 0;
    void *args[]={argument(w,camp),argument(w,tc)};unsigned char hostile=0;
    if(!scalar(w,invoke(w,is_enemy,NULL,args),"System.Boolean",&hostile,1)||!hostile)return 0;
    dx=at[0]-self_at[0];dy=at[1]-self_at[1];dz=at[2]-self_at[2];*distance=dx*dx+dy*dy+dz*dz;
    return isfinite(*distance);
}
static Obj *choose_target(Work *w,Obj *h,Obj *d,Obj *owner_data){
    float owner_at[3],self_at[3],distance=0;
    if(!vector(w,owner_data,owner_at)||!vector(w,d,self_at)){fail(w,"combat positions unavailable");return NULL;}
    Obj *camp=get(w,d,"get_campType",BW ".ECampType");const char *ep[]={BW ".ECampType",BW ".ECampType"};
    const Method *is_enemy=method(w,klass(w,BW,"LockUtility"),"IsEnemy","System.Boolean",1,2,ep);
    if(!camp||!is_enemy){fail(w,"native hostility predicate unavailable");return NULL;}
    /* Optional on older clients; never dereference a cached player target id. */
    const Method *lock=method(w,w->a->il2cpp_object_get_class(owner_data),"get_lockTarget",HANDLE,0,0,NULL);
    Obj *preferred=lock?invoke(w,lock,owner_data,NULL):NULL;
    if(target_candidate(w,preferred,h,camp,is_enemy,owner_at,self_at,35.0f,&distance))return preferred;
    if(w->error[0])return NULL;
    /* Retaining a live target avoids oscillation and repeated full-list scans.
     * A 45m leash tolerates movement near the 35m acquisition boundary. */
    if(w->m.target){
        Obj *current=entity(w,w->m.target);
        if(target_candidate(w,current,h,camp,is_enemy,owner_at,self_at,45.0f,&distance))return current;
        if(w->error[0])return NULL;
    }
    int n=0;Obj *list=all_monsters(w,&n),*best=NULL;float best_dist=INFINITY;
    if(!list){fail(w,"monster collection unavailable for targeting");return NULL;}
    for(int i=0;i<n;i++){
        size_t mark=w->root_count;Obj *candidate=item(w,list,i);
        if(target_candidate(w,candidate,h,camp,is_enemy,owner_at,self_at,35.0f,&distance)&&distance<best_dist){best=candidate;best_dist=distance;}
        release_to(w,mark);if(w->error[0])return NULL;
    }
    /* EntityHandle references remain reachable through the rooted monster list. */
    return best;
}

static int track(Work *w,Obj *owner,Obj *owner_data) {
    Context *c=w->c;if(!c->requested)return 1;
    Obj *h=entity(w,c->entity_id);if(w->error[0])return 0;
    if(c->removing)return settle_removal(w,h);
    if(!h) {
        if(c->owned){forget_summon(w);return 1;}
        if(GetTickCount64()>c->deadline)return fail(w,"native entity was not observed within 15 seconds; use Recall");
        return 1;
    }
    Obj *d=entity_data(w,h);if(!d)return fail(w,"summon data unavailable");
    int config=0,level=0,actual_entity_id=0,current_owner_id=0,actual_owner_id=0;
    if(!int_get(w,d,"get_entityId",&actual_entity_id)||!int_get(w,d,"get_configId",&config)||
       !int_get(w,d,"get_level",&level)||!int_get(w,owner_data,"get_entityId",&current_owner_id))return 0;
    if(actual_entity_id!=c->entity_id||config!=c->wanted_config||level!=c->wanted_level||
       bool_get(w,d,"get_IsWorldMonster")||w->error[0])return fail(w,"summon creation identity mismatch; use Recall");
    if(c->owned){
        int owned_id=0;
        if(!handle_entity_id(w,w->a->il2cpp_gchandle_get_target(c->owned),&owned_id)||
           !same_entity(c->entity_id,owned_id)||!same_entity(owned_id,actual_entity_id))
            return fail(w,"summon entity identity was replaced; use Recall");
    }
    if(current_owner_id!=c->wanted_owner_id){
        if(!cancel_owned(w))return 0;
        w->m.state=ST_REMOVING;
        return 1;
    }
    if(!c->owned){c->owned=keep(w,h);if(!c->owned)return 0;c->deadline=GetTickCount64()+15000;}
    if(!c->summon_initialized){
        if(!summon_initialization_ready(w,h)){
            if(w->error[0])return 0;
            w->m.state=ST_LOADING;
            if(GetTickCount64()>c->deadline)return fail(w,"native summon initialization did not complete within 15 seconds; use Recall");
            return 1;
        }
        if(!initialize_summon(w,d,owner))return 0;
        c->summon_initialized=1;
    }
    Obj *actual_owner=get(w,d,"get_owner",HANDLE),*camp=get(w,d,"get_campType",BW ".ECampType");
    int actual_camp=0,owner_camp=0;
    if(!scalar(w,camp,BW ".ECampType",&actual_camp,4)||
       !scalar(w,get(w,owner_data,"get_campType",BW ".ECampType"),BW ".ECampType",&owner_camp,4))return 0;
    if(actual_owner&&!handle_entity_id(w,actual_owner,&actual_owner_id))return 0;
    if(!bool_get(w,d,"get_isLocalLogic")||!bool_get(w,d,"get_isMainControl")||!summon_matches(c,config,level,actual_camp,owner_camp,actual_owner_id,current_owner_id)){
        char detail[256];
        snprintf(detail,sizeof(detail),"BossCompanion readback mismatch config=%d/%d level=%d/%d camp=%d/%d owner=%d/%d player=%d",
                 config,c->wanted_config,level,c->wanted_level,actual_camp,owner_camp,actual_owner_id,c->wanted_owner_id,current_owner_id);
        c->core->log(c->core->user,2,sv(detail));
        return fail(w,"summon config/level/camp/owner read-back mismatch; use Recall");
    }
    Obj *alive=get(w,d,"get_aliveProperty",BW ".AliveProperty");
    if(!scalar(w,get(w,alive,"get_hp","System.Single"),"System.Single",&w->m.hp,4)||!scalar(w,get(w,alive,"get_maxHp","System.Single"),"System.Single",&w->m.max_hp,4))return 0;
    /* A dead initialized summon may never re-enter battle; settle its removal
     * before combat readiness can defer this tick and retain the occupied slot. */
    if(!isfinite(w->m.hp)||w->m.hp<=0)return cancel_owned(w);
    if(!combat_ready(w,h))return !w->error[0];
    w->m.state=ST_ACTIVE;w->m.checked=1;w->m.entity=c->entity_id;w->m.level=level;
    if(!apply_attack_scale(w,alive))return 0;
    Obj *best=choose_target(w,h,d,owner_data);if(w->error[0])return 0;
    if(!combat_target(w,d,best))return 0;
    w->m.target=0;if(best){Obj *td=entity_data(w,best);if(!int_get(w,td,"get_entityId",&w->m.target))return 0;}
    if(!assist_skill(w,h,d,best))return 0;
    return !w->error[0];
}
static int api_ready(const CabbirdIl2CppApiV1 *a) {
    return a&&a->api_version==1&&a->struct_size>=sizeof(*a)&&a->il2cpp_domain_get&&a->il2cpp_domain_get_assemblies&&
        a->il2cpp_assembly_get_image&&a->il2cpp_class_from_name&&a->il2cpp_class_get_parent&&a->il2cpp_class_get_type&&
        a->il2cpp_class_get_methods&&a->il2cpp_method_get_name&&a->il2cpp_method_get_param_count&&a->il2cpp_method_get_flags&&
        a->il2cpp_method_get_param&&a->il2cpp_method_get_return_type&&a->il2cpp_type_get_name&&a->il2cpp_free&&
        a->il2cpp_object_get_class&&a->il2cpp_runtime_invoke&&a->il2cpp_object_unbox&&a->il2cpp_type_get_object&&
        a->il2cpp_string_new&&a->il2cpp_string_length&&a->il2cpp_string_chars&&a->il2cpp_class_get_field_from_name&&
        a->il2cpp_field_get_flags&&a->il2cpp_field_get_type&&a->il2cpp_field_get_value&&a->il2cpp_field_static_get_value&&
        a->il2cpp_class_is_assignable_from&&a->il2cpp_gchandle_new&&a->il2cpp_gchandle_get_target&&a->il2cpp_gchandle_free;
}
static int audit_bindings(Work *w) {
    const char *cp[]={BW ".EntityManager.CreateMonsterData","System.Action<" HANDLE ">",BW ".ExternalManager.ELoadMode","System.Action<" BW ".MonsterData>","YooAsset.LoadPriority"};
    const char *ip[]={"System.Int32"},*hp[]={HANDLE},*bp[]={"System.Boolean"},*ep[]={BW ".ECampType",BW ".ECampType"};
    if(!method(w,w->manager,"CreateMonsterEntity","System.Int32",1,5,cp))return fail(w,"binding: CreateMonsterEntity");
    if(!method(w,w->manager,"GetEntity",HANDLE,1,1,ip))return fail(w,"binding: GetEntity");
    if(!method(w,w->manager,"GetPreloadComponent",BW ".PreloadComponent",1,1,ip))return fail(w,"binding: GetPreloadComponent");
    Cls *preload=klass(w,BW,"PreloadComponent");
    if(!method(w,preload,"set_cancelPreload","System.Void",0,1,bp))return fail(w,"binding: PreloadComponent.set_cancelPreload");
    if(!method(w,preload,"get_cancelPreload","System.Boolean",0,0,NULL))return fail(w,"binding: PreloadComponent.cancelPreload");
    if(!method(w,w->manager,"RemoveEntityWithEntityId","System.Void",1,1,ip))return fail(w,"binding: RemoveEntityWithEntityId");
    if(!method(w,w->manager,"get_ControllingHeroEntity",HANDLE,1,0,NULL))return fail(w,"binding: ControllingHeroEntity");
    if(!method(w,w->manager,"GetAllMonsters",MONSTERS,1,0,NULL))return fail(w,"binding: GetAllMonsters");
    if(!method(w,klass(w,AZ,"EnemyUnit"),"GetMonsterCreateData",BW ".EntityManager.CreateMonsterData",0,0,NULL))return fail(w,"binding: EnemyUnit.GetMonsterCreateData");
    if(!method(w,klass(w,BW,"BaseData"),"SetLockTarget","System.Void",0,1,hp))return fail(w,"binding: BaseData.SetLockTarget");
    if(!method(w,klass(w,BW,"BaseData"),"SetTauntTarget","System.Void",0,1,hp))return fail(w,"binding: BaseData.SetTauntTarget");
    Cls *alive=klass(w,BW,"AliveData");const char *np[]={NET};
    if(!method(w,alive,"get_owner",HANDLE,0,0,NULL))return fail(w,"binding: AliveData.owner");
    if(!method(w,alive,"SetOwner","System.Void",0,1,hp))return fail(w,"binding: AliveData.SetOwner");
    if(!method(w,alive,"SetIsLocalLogic","System.Void",0,1,bp))return fail(w,"binding: AliveData.SetIsLocalLogic");
    if(!method(w,alive,"get_isMainControl","System.Boolean",0,0,NULL))return fail(w,"binding: AliveData.isMainControl");
    if(!method(w,alive,"SetPlayerNetworkState","System.Void",0,1,np))return fail(w,"binding: AliveData.SetPlayerNetworkState");
    if(!method(w,klass(w,BW,"LockUtility"),"IsEnemy","System.Boolean",1,2,ep))return fail(w,"binding: LockUtility.IsEnemy");
    if(!method(w,klass(w,TB,"TDWorldDifficultyObjLevelTable"),"GetInstance",TB ".TDWorldDifficultyObjLevelTable",1,1,bp))return fail(w,"binding: world difficulty table");
    Cls *monster=klass(w,BW,"MonsterEntity"),*ai=klass(w,BW,"AIProperty");
    if(!method(w,klass(w,BW,"AliveEntity"),"get_isReady","System.Boolean",0,0,NULL))return fail(w,"binding: AliveEntity.isReady");
    if(!method(w,monster,"CutToBattle","System.Void",0,0,NULL))return fail(w,"binding: MonsterEntity.CutToBattle");
    if(!method(w,monster,"get_IsInBattle","System.Boolean",0,0,NULL))return fail(w,"binding: MonsterEntity.IsInBattle");
    if(!method(w,monster,"get_ai",BW ".NodeCanvas.BehaviourTrees.BehaviourTreeOwner",0,0,NULL))return fail(w,"binding: AliveEntity.ai");
    Cls *graph_owner=klass(w,BW ".NodeCanvas.Framework","GraphOwner");
    if(!method(w,graph_owner,"ManualStart","System.Void",0,0,NULL))return fail(w,"binding: GraphOwner.ManualStart");
    if(!method(w,graph_owner,"StartGraph","System.Void",0,0,NULL))return fail(w,"binding: GraphOwner.StartGraph");
    if(!method(w,ai,"SetTargetEntity","System.Void",0,1,hp))return fail(w,"binding: AIProperty.SetTargetEntity");
    if(!method(w,ai,"SetBehaviorTreeTarget","System.Void",0,1,hp))return fail(w,"binding: AIProperty.SetBehaviorTreeTarget");
    const char *bits[]={"System.Int32"};
    if(!method(w,klass(w,"System","BitConverter"),"Int32BitsToSingle","System.Single",1,1,bits))return fail(w,"binding: BitConverter.Int32BitsToSingle");
    w->c->core->log(w->c->core->user,1,sv("BossCompanion binding audit passed (27 signatures); no entity creation requested"));
    return 1;
}
static CabbirdStatusV1 CABBIRD_CALL run_game(void *raw,const CabbirdIl2CppApiV1 *a) {
    Work *w=raw;Context *c=w->c;w->a=a;
    if(!api_ready(a)){fail(w,"complete IL2CPP API required");goto finish;}
    w->manager=klass(w,BW,"EntityManager");
    if(!w->manager){
        /* game-ready precedes loading the gameplay assembly on a fresh launch. */
        if(w->cleanup)fail(w,"EntityManager unavailable during summon cleanup");
        else w->m.state=ST_NO_WORLD;
        goto finish;
    }
    if(!w->cleanup&&!c->bindings_ready){
        if(!audit_bindings(w))goto finish;
        c->bindings_ready=1;
        if(!w->command)w->command=CMD_SCAN;
    }
    if(w->command==CMD_AUDIT)w->command=CMD_SCAN;
    if(w->cleanup){
        if(!cancel_owned(w))goto finish;
        if(c->requested){
            Obj *h=entity(w,c->entity_id);
            if(h){Obj *d=entity_data(w,h);if(!d||!bool_get(w,d,"get_isWaitDelete"))fail(w,"summon removal has not been observed");}
            else {
                const char *p[]={"System.Int32"};void *args[]={&c->entity_id};
                Obj *pre=invoke(w,method(w,w->manager,"GetPreloadComponent",BW ".PreloadComponent",1,1,p),NULL,args);
                /* Native-owned loading may retire its dictionary entry later;
                 * spawn passes no plugin callback and cancellation is read back. */
                if(pre&&!bool_get(w,pre,"get_cancelPreload"))fail(w,"summon preload has not been cancelled");
            }
        }
        if(c->system_task)fail(w,"native system initialization is pending; recall before disabling");
        if(!w->error[0]){clear_sources(w);forget_summon(w);}
        goto finish;
    }
    Obj *owner=invoke(w,method(w,w->manager,"get_ControllingHeroEntity",HANDLE,1,0,NULL),NULL,NULL);
    Obj *owner_data=entity_data(w,owner);
    if(w->command==CMD_RECALL){
        if(c->requested&&!cancel_owned(w))goto finish;
        if(!owner_data){
            if(c->requested){Obj *h=entity(w,c->entity_id);if(!w->error[0])settle_removal(w,h);}
            w->m.state=ST_NO_WORLD;goto finish;
        }
        if(!w->error[0])track(w,owner,owner_data);
        goto finish;
    }
    if(!owner_data){
        if(c->requested){
            if(!c->removing&&!cancel_owned(w))goto finish;
            Obj *h=entity(w,c->entity_id);if(!w->error[0])settle_removal(w,h);
        }
        w->m.state=ST_NO_WORLD;goto finish;
    }
    if(w->command==CMD_SCAN){
        /* A failed scan must not stall an active summon in the same slot, so it
         * is reported separately instead of poisoning the operation state. */
        int scanned=scan(w);
        if(w->error[0]){copy(c->scan_error,sizeof(c->scan_error),w->error);copy(w->m.scan_error,sizeof(w->m.scan_error),w->error);w->error[0]=0;}
        else {c->scan_error[0]=0;w->m.scan_error[0]=0;if(scanned)w->m.state=ST_SCANNED;}
    }
    else if(w->command==CMD_RANDOM||w->command>=CMD_FIXED){
        if(c->ceiling<=0&&!level_ceiling(w))goto finish;
        int index=w->command==CMD_RANDOM?choose_index((unsigned)c->count):w->command-CMD_FIXED;
        spawn(w,index,owner,owner_data);
    }
    if(!w->error[0])track(w,owner,owner_data);
finish:
    w->m.count=c->count;w->m.ceiling=c->ceiling;
    for(int i=0;i<c->count;i++)w->m.rows[i]=c->sources[i].row;
    if(w->error[0]){w->m.state=ST_ERROR;copy(w->m.error,sizeof(w->m.error),w->error);}
    release_to(w,0);
    return w->error[0]?status(CABBIRD_STATUS_V1_UNAVAILABLE,"BossCompanion managed operation failed"):status(0,NULL);
}
static int json_integer(Context *c,CabbirdGenerationHandleV1 value,int *out) {
    double n=0;if(!OK(c->json->number_value(c->json->user,value,&n))||!isfinite(n)||n<INT32_MIN||n>INT32_MAX||n!=(int)n)return 0;
    *out=(int)n;return 1;
}
static int json_member_int(Context *c,CabbirdGenerationHandleV1 row,const char *key,int *out) {
    CabbirdGenerationHandleV1 v={0};if(!OK(c->json->object_find(c->json->user,row,sv(key),&v)))return 0;
    int ok=json_integer(c,v,out);c->json->release(c->json->user,v);return ok;
}
static int json_ints(Context *c,CabbirdGenerationHandleV1 row,const char *key,int *out,size_t max,size_t *count) {
    CabbirdGenerationHandleV1 array={0};int ok=0;
    if(!OK(c->json->object_find(c->json->user,row,sv(key),&array)))return 0;
    if(!OK(c->json->array_size(c->json->user,array,count))||*count>max)goto done;
    for(size_t i=0;i<*count;i++){CabbirdGenerationHandleV1 v={0};if(!OK(c->json->array_item(c->json->user,array,i,&v)))goto done;int valid=json_integer(c,v,&out[i]);c->json->release(c->json->user,v);if(!valid)goto done;}
    ok=1;
done:c->json->release(c->json->user,array);return ok;
}
static int load_library(Context *c) {
    size_t n=0;uint32_t version=0;CabbirdStatusV1 result=c->config->read(c->config->user,sv(LIBRARY),&version,(CabbirdMutableByteSpanV1){NULL,0},&n);
    if(result.code==CABBIRD_STATUS_V1_NOT_FOUND)return 1;
    if((!OK(result)&&result.code!=CABBIRD_STATUS_V1_BUFFER_TOO_SMALL)||version!=1||!n||n>LIBRARY_BYTES)return 0;
    char *text=HeapAlloc(GetProcessHeap(),0,LIBRARY_BYTES);if(!text)return 0;
    Source staged[CAPACITY]={0};CabbirdGenerationHandleV1 doc={0},array={0},row={0},name={0};int ok=0;size_t count=0;
    n=LIBRARY_BYTES;result=c->config->read(c->config->user,sv(LIBRARY),&version,(CabbirdMutableByteSpanV1){(uint8_t*)text,n},&n);
    if(!OK(result)||version!=1||n>LIBRARY_BYTES||!OK(c->json->parse(c->json->user,(CabbirdStringViewV1){text,n},&doc)))goto done;
    if(!OK(c->json->object_find(c->json->user,doc,sv("bosses"),&array))||!OK(c->json->array_size(c->json->user,array,&count))||count>CAPACITY)goto done;
    for(size_t i=0;i<count;i++){
        Source *v=&staged[i];size_t size=sizeof(v->row.name),values=0,skills=0;float corpse=0;
        if(!OK(c->json->array_item(c->json->user,array,i,&row)))goto done;
        if(!json_member_int(c,row,"config",&v->row.config)||v->row.config<=0||!json_member_int(c,row,"level",&v->row.level)||v->row.level<=0||
           !json_member_int(c,row,"corpseBits",&v->recipe.corpse_bits)||!json_ints(c,row,"values",v->recipe.values,COUNT(v->recipe.values),&values)||values!=COUNT(v->recipe.values)||
           !json_ints(c,row,"skills",v->recipe.skills,SKILL_CAPACITY,&skills))goto done;
        v->recipe.skill_count=(int)skills;memcpy(&corpse,&v->recipe.corpse_bits,sizeof(corpse));if(!isfinite(corpse))goto done;
        if(!OK(c->json->object_find(c->json->user,row,sv("name"),&name))||!OK(c->json->string_value(c->json->user,name,v->row.name,&size))||size<2||size>sizeof(v->row.name)||v->row.name[size-1]||strlen(v->row.name)+1!=size)goto done;
        c->json->release(c->json->user,name);name.id=0;c->json->release(c->json->user,row);row.id=0;
        for(size_t j=0;j<i;j++)if(staged[j].row.config==v->row.config)goto done;
    }
    memcpy(c->sources,staged,sizeof(staged));c->count=(int)count;c->model.count=(int)count;
    for(size_t i=0;i<count;i++)c->model.rows[i]=staged[i].row;
    ok=1;
done:
    if(name.id)c->json->release(c->json->user,name);
    if(row.id)c->json->release(c->json->user,row);
    if(array.id)c->json->release(c->json->user,array);
    if(doc.id)c->json->release(c->json->user,doc);
    HeapFree(GetProcessHeap(),0,text);return ok;
}
static void json_quote(const char *in,char *out) {
    *out++='"';for(const unsigned char *p=(const unsigned char*)in;*p;p++){
        if(*p=='"'||*p=='\\'){*out++='\\';*out++=(char)*p;}
        else if(*p<0x20){sprintf(out,"\\u%04x",*p);out+=6;}else *out++=(char)*p;
    }*out++='"';*out=0;
}
static int append_json(char *doc,size_t *used,const char *format,...) {
    va_list args;va_start(args,format);int n=vsnprintf(doc+*used,LIBRARY_BYTES-*used,format,args);va_end(args);
    if(n<0||(size_t)n>=LIBRARY_BYTES-*used)return 0;
    *used+=(size_t)n;return 1;
}
static int save_library(Context *c) {
    Saved rows[CAPACITY];int count=0,ok=0;uint64_t revision=0;char *doc=NULL;size_t used=0;
    AcquireSRWLockExclusive(&c->save_lock);AcquireSRWLockShared(&c->lock);
    revision=c->library_revision;
    if(revision==c->saved_revision){ReleaseSRWLockShared(&c->lock);ReleaseSRWLockExclusive(&c->save_lock);return 1;}
    count=c->count;for(int i=0;i<count;i++){rows[i].row=c->sources[i].row;rows[i].recipe=c->sources[i].recipe;}
    ReleaseSRWLockShared(&c->lock);doc=HeapAlloc(GetProcessHeap(),0,LIBRARY_BYTES);if(!doc)goto done;
    if(!append_json(doc,&used,"{\"bosses\":["))goto done;
    for(int i=0;i<count;i++){
        char name[sizeof(rows[i].row.name)*6+3];json_quote(rows[i].row.name,name);
        if(!append_json(doc,&used,"%s{\"config\":%d,\"level\":%d,\"name\":%s,\"values\":[",i?",":"",rows[i].row.config,rows[i].row.level,name))goto done;
        for(size_t j=0;j<COUNT(rows[i].recipe.values);j++)if(!append_json(doc,&used,"%s%d",j?",":"",rows[i].recipe.values[j]))goto done;
        if(!append_json(doc,&used,"],\"corpseBits\":%d,\"skills\":[",rows[i].recipe.corpse_bits))goto done;
        for(int j=0;j<rows[i].recipe.skill_count;j++)if(!append_json(doc,&used,"%s%d",j?",":"",rows[i].recipe.skills[j]))goto done;
        if(!append_json(doc,&used,"]}"))goto done;
    }
    if(!append_json(doc,&used,"]}")||!OK(c->config->write_atomic(c->config->user,sv(LIBRARY),1,(CabbirdByteSpanV1){(const uint8_t*)doc,used})))goto done;
    AcquireSRWLockExclusive(&c->lock);c->saved_revision=revision;c->save_failed=0;ReleaseSRWLockExclusive(&c->lock);ok=1;
done:
    if(doc)HeapFree(GetProcessHeap(),0,doc);
    ReleaseSRWLockExclusive(&c->save_lock);return ok;
}

#define SETTINGS "summon-settings"
static const char settings_schema[]="{\"type\":\"object\",\"additionalProperties\":false,\"required\":[\"count\",\"attackScale\",\"drawAggro\"],\"properties\":{\"count\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":8},\"attackScale\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":100},\"drawAggro\":{\"type\":\"integer\",\"minimum\":0,\"maximum\":1}}}";
static int load_settings(Context *c){
    char text[512];size_t n=sizeof(text);uint32_t version=0;CabbirdGenerationHandleV1 doc={0};
    CabbirdStatusV1 r=c->config->read(c->config->user,sv(SETTINGS),&version,(CabbirdMutableByteSpanV1){(uint8_t*)text,n},&n);
    if(r.code==CABBIRD_STATUS_V1_NOT_FOUND){c->batch_count=1;c->attack_scale=10;c->draw_aggro=1;c->settings_revision=1;return 1;}
    if(!OK(r)||version!=1||n>sizeof(text)||!OK(c->json->parse(c->json->user,(CabbirdStringViewV1){text,n},&doc)))return 0;
    int count=0,scale=0,aggro=0;int ok=json_member_int(c,doc,"count",&count)&&count>=1&&count<=COMPANIONS&&json_member_int(c,doc,"attackScale",&scale)&&scale>=1&&scale<=100&&json_member_int(c,doc,"drawAggro",&aggro)&&(aggro==0||aggro==1);
    c->json->release(c->json->user,doc);if(ok){c->batch_count=count;c->attack_scale=scale;c->draw_aggro=aggro;}return ok;
}
static int save_settings(Context *c){
    if(c->parent)return 1;
    AcquireSRWLockExclusive(&c->save_lock);AcquireSRWLockShared(&c->lock);
    uint64_t revision=c->settings_revision;int count=c->batch_count,scale=c->attack_scale,aggro=c->draw_aggro;
    int dirty=revision!=c->saved_settings_revision;ReleaseSRWLockShared(&c->lock);
    int ok=1;if(dirty){char text[160];int n=snprintf(text,sizeof(text),"{\"count\":%d,\"attackScale\":%d,\"drawAggro\":%d}",count,scale,aggro);
        ok=OK(c->config->write_atomic(c->config->user,sv(SETTINGS),1,(CabbirdByteSpanV1){(const uint8_t*)text,(size_t)n}));
        if(ok){AcquireSRWLockExclusive(&c->lock);c->saved_settings_revision=revision;ReleaseSRWLockExclusive(&c->lock);}}
    ReleaseSRWLockExclusive(&c->save_lock);return ok;
}

static void CABBIRD_CALL save_worker(void *raw,CabbirdGenerationHandleV1 task) {
    (void)task;Context *c=raw;int ok=save_library(c)&&save_settings(c),report=0;
    AcquireSRWLockExclusive(&c->lock);c->save_queued=0;
    if(!ok){report=!c->save_failed;c->save_failed=1;c->save_retry=GetTickCount64()+3000;}
    else c->save_failed=0;
    ReleaseSRWLockExclusive(&c->lock);
    if(report)c->core->log(c->core->user,2,sv("BossCompanion library save failed; retaining records and retrying"));
}
static void queue_save(Context *c) {
    AcquireSRWLockExclusive(&c->lock);
    if(c->save_queued||(c->library_revision==c->saved_revision&&c->settings_revision==c->saved_settings_revision)||GetTickCount64()<c->save_retry){ReleaseSRWLockExclusive(&c->lock);return;}
    c->save_queued=1;ReleaseSRWLockExclusive(&c->lock);CabbirdGenerationHandleV1 task={0};
    if(!OK(c->scheduler->schedule(c->scheduler->user,500,save_worker,c,&task))){AcquireSRWLockExclusive(&c->lock);c->save_queued=0;c->save_failed=1;c->save_retry=GetTickCount64()+3000;ReleaseSRWLockExclusive(&c->lock);}
}
static void publish(Context *c,Work *w,CabbirdStatusV1 r) {
    if(!OK(r)&&!w->m.error[0]){
        w->m.state=ST_ERROR;
        if(r.message.data&&r.message.size)snprintf(w->m.error,sizeof(w->m.error),"%.*s",(int)(r.message.size<255?r.message.size:255),r.message.data);
        else snprintf(w->m.error,sizeof(w->m.error),"service status %u",r.code);
    }
    if(w->command||w->m.state!=c->model.state||strcmp(w->m.error,c->model.error)){char s[512];snprintf(s,sizeof(s),"BossCompanion command=%d state=%d pool=%d world_level=%d entity=%d level=%d checked=%d target=%d error=%s",w->command,w->m.state,w->m.count,w->m.ceiling,w->m.entity,w->m.level,w->m.checked,w->m.target,w->m.error);c->core->log(c->core->user,w->m.state==ST_ERROR?2:1,sv(s));}
    AcquireSRWLockExclusive(&c->lock);c->model=w->m;ReleaseSRWLockExclusive(&c->lock);
}
static void update_one(void *raw,double dt,int cmd) {
    (void)dt;Context *c=raw;if(!c->started)return;if(!c->parent)queue_save(c);
    ULONGLONG now=GetTickCount64();
    /* Each companion owns its state, so a failure in one slot cannot stall the
     * others. An error stops the poll loop only while no summon is active; an
     * active summon keeps retrying so a late native transition can recover. */
    if(!cmd&&((!c->requested&&c->bindings_ready)||now<c->next||(c->model.state==ST_ERROR&&!c->removing&&!c->requested)))return;
    c->next=now+500;
    Work w={0};w.c=c;w.command=cmd;w.m=c->model;w.m.error[0]=0;w.m.checked=0;
    copy(w.m.scan_error,sizeof(w.m.scan_error),c->scan_error);
    CabbirdStatusV1 r=c->runtime->with_runtime(c->runtime->user,run_game,&w);publish(c,&w,r);if(!c->parent)queue_save(c);
}

static Context *prepare_companion(Context *c,int slot){
    if(slot<0||slot>=COMPANIONS)return NULL;
    if(!slot)return c;
    Context *v=c->companions[slot-1];
    if(!v){
        v=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*v));if(!v)return NULL;
        /* The prefix contains only immutable public service pointers. */
        memcpy(v,c,offsetof(Context,save_lock));InitializeSRWLock(&v->lock);InitializeSRWLock(&v->save_lock);v->parent=c;v->slot=slot;c->companions[slot-1]=v;
    }
    if(!v->requested){
        v->count=c->count;v->ceiling=c->ceiling;v->started=1;v->bindings_ready=c->bindings_ready;
        for(int i=0;i<c->count;i++){v->sources[i].row=c->sources[i].row;v->sources[i].recipe=c->sources[i].recipe;}
    }
    return v;
}
static CabbirdStatusV1 CABBIRD_CALL update_aggro(void *raw,const CabbirdIl2CppApiV1 *a){
    Work *w=raw;Context *c=w->c;w->a=a;w->manager=klass(w,BW,"EntityManager");if(!w->manager)return status(2,"EntityManager unavailable during enemy taunt update");
    int enabled=0;AcquireSRWLockShared(&c->lock);enabled=c->draw_aggro;ReleaseSRWLockShared(&c->lock);
    if(w->cleanup||!enabled||!companion_count(c)){release_threats(w,0);goto done;}
    Obj *bosses[COMPANIONS]={0};float positions[COMPANIONS][3];
    for(int i=0;i<COMPANIONS;i++){Context *v=companion_at(c,i);if(!v||!v->requested||v->removing||!v->initialized)continue;
        Obj *h=entity(w,v->entity_id),*d=entity_data(w,h),*alive=get(w,d,"get_aliveProperty",BW ".AliveProperty");float hp=0;
        if(alive&&scalar(w,get(w,alive,"get_hp","System.Single"),"System.Single",&hp,4)&&isfinite(hp)&&hp>0&&vector(w,d,positions[i]))bosses[i]=h;
        if(w->error[0])goto done;
    }
    for(int i=0;i<THREATS;i++)c->threats[i].seen=0;
    int n=0;Obj *list=all_monsters(w,&n);const char *ep[]={BW ".ECampType",BW ".ECampType"};
    const Method *hostile=method(w,klass(w,BW,"LockUtility"),"IsEnemy","System.Boolean",1,2,ep);
    for(int i=0;list&&i<n&&!w->error[0];i++){
        size_t mark=w->root_count;Obj *h=item(w,list,i),*d=entity_data(w,h);int id=0,best=-1;float at[3],distance=35.0f*35.0f,health=0;
        if(!d||!bool_get(w,d,"get_active")||bool_get(w,d,"get_isWaitDelete")){release_to(w,mark);continue;}
        Obj *alive=get(w,d,"get_aliveProperty",BW ".AliveProperty");
        if(!alive||!scalar(w,get(w,alive,"get_hp","System.Single"),"System.Single",&health,4)||!isfinite(health)||health<=0||!vector(w,d,at)||!int_get(w,d,"get_entityId",&id)){release_to(w,mark);continue;}
        Obj *camp=get(w,d,"get_campType",BW ".ECampType");
        for(int j=0;j<COMPANIONS;j++)if(bosses[j]){
            size_t start=w->root_count;Obj *bd=entity_data(w,bosses[j]),*bc=get(w,bd,"get_campType",BW ".ECampType");unsigned char yes=0;void *args[]={argument(w,camp),argument(w,bc)};
            if(!scalar(w,invoke(w,hostile,NULL,args),"System.Boolean",&yes,1))break;
            float dx=at[0]-positions[j][0],dy=at[1]-positions[j][1],dz=at[2]-positions[j][2],dist=dx*dx+dy*dy+dz*dz;
            if(yes&&dist<distance){distance=dist;best=j;}release_to(w,start);
        }
        if(best>=0&&!w->error[0]){
            Threat *t=NULL,*empty=NULL;for(int j=0;j<THREATS;j++){if(c->threats[j].handle&&c->threats[j].entity==id){t=&c->threats[j];break;}if(!c->threats[j].handle&&!empty)empty=&c->threats[j];}
            if(!t&&empty){t=empty;Obj *old=get(w,d,"get_tauntTarget",HANDLE);t->handle=keep(w,h);t->previous=keep(w,old);t->entity=id;}
            if(t&&!w->error[0]){
                Context *v=companion_at(c,best);const char *p[]={HANDLE};void *args[]={argument(w,bosses[best])};
                /* Retain cleanup ownership even when an invoked setter throws after mutation. */
                t->boss=v->entity_id;t->seen=1;
                invoke(w,method(w,w->a->il2cpp_object_get_class(d),"SetTauntTarget","System.Void",0,1,p),d,args);
            }
        }
        release_to(w,mark);
    }
    if(!w->error[0])for(int i=0;i<THREATS;i++)if(c->threats[i].handle&&!c->threats[i].seen){size_t mark=w->root_count;int ok=release_threat(w,&c->threats[i]);release_to(w,mark);if(!ok)break;}
 done:release_to(w,0);return w->error[0]?status(2,"enemy taunt update failed"):status(0,NULL);
}
static void CABBIRD_CALL update(void *raw,double dt){
    Context *c=raw;if(!c->started)return;int cmd=(int)InterlockedExchange(&c->command,0),dispatch[COMPANIONS]={0};
    if(cmd==CMD_RANDOM||cmd>=CMD_FIXED){
        int amount=1;AcquireSRWLockShared(&c->lock);amount=c->batch_count;ReleaseSRWLockShared(&c->lock);
        int free=COMPANIONS-companion_count(c),index=cmd>=CMD_FIXED?cmd-CMD_FIXED:-1;
        int action_error=0;
        if(amount<1||amount>COMPANIONS||amount>free)action_error=1;
        else if(!c->count||(cmd>=CMD_FIXED&&(index<0||index>=c->count)))action_error=2;
        else {
            for(int i=0;i<COMPANIONS&&amount;i++){
                Context *v=companion_at(c,i);if(v&&v->requested)continue;
                if(!prepare_companion(c,i)){action_error=3;break;}
                dispatch[i]=cmd;--amount;
            }
            if(action_error)memset(dispatch,0,sizeof(dispatch));
        }
        AcquireSRWLockExclusive(&c->lock);c->action_error=action_error;ReleaseSRWLockExclusive(&c->lock);
    }else if(cmd==CMD_RECALL){AcquireSRWLockExclusive(&c->lock);c->action_error=0;ReleaseSRWLockExclusive(&c->lock);for(int i=0;i<COMPANIONS;i++)dispatch[i]=CMD_RECALL;}
    else dispatch[0]=cmd;
    for(int i=0;i<COMPANIONS;i++){Context *v=companion_at(c,i);if(v)update_one(v,dt,dispatch[i]);}
    ULONGLONG now=GetTickCount64();if((companion_count(c)||has_threats(c))&&now>=c->next_aggro){
        c->next_aggro=now+500;Work w={0};w.c=c;CabbirdStatusV1 r=c->runtime->with_runtime(c->runtime->user,update_aggro,&w);
        if(!OK(r)&&!w.error[0])copy(w.error,sizeof(w.error),"enemy taunt runtime update unavailable");
        if(strcmp(c->aggro_error,w.error)){if(w.error[0])c->core->log(c->core->user,2,sv(w.error));copy(c->aggro_error,sizeof(c->aggro_error),w.error);}
    }
    AcquireSRWLockExclusive(&c->lock);c->model.active=0;c->model.aggro_failed=c->aggro_error[0]!=0;
    for(int i=0;i<COMPANIONS;i++){Context *v=companion_at(c,i);CompanionView *view=&c->model.companions[i];memset(view,0,sizeof(*view));if(v&&v->requested){view->entity=v->entity_id;view->state=v->model.state;view->level=v->model.level;view->target=v->model.target;view->hp=v->model.hp;view->max_hp=v->model.max_hp;copy(view->error,sizeof(view->error),v->model.error);++c->model.active;}}
    ReleaseSRWLockExclusive(&c->lock);
}

static void tr(Context *c,const char *key,const char *fallback,const CabbirdStringViewV1 *args,size_t n,char *out,size_t cap) {
    size_t size=cap;CabbirdStatusV1 r=c->locale->translate(c->locale->user,sv(key),sv(fallback),args,n,out,&size);
    if(!OK(r))copy(out,cap,fallback);
    out[cap-1]=0;
}
static int button(Context *c,const char *key,const char *fallback,int command) {
    char b[256];tr(c,key,fallback,NULL,0,b,sizeof(b));
    if(c->ui->button(c->ui->user,sv(b),0,0)){InterlockedExchange(&c->command,command);return 1;}return 0;
}
static void label(Context *c,const char *key,const char *fallback) { char s[512];tr(c,key,fallback,NULL,0,s,sizeof(s));c->ui->text(c->ui->user,sv(s)); }
static void CABBIRD_CALL draw(void *raw,const CabbirdUiServiceV1 *ui) {
    Context *c=raw;if(!c->started)return;int32_t visible=0;
    if(!OK(c->windows->begin(c->windows->user,c->window,0,&visible)))return;
    if(visible){
        if(TryAcquireSRWLockShared(&c->lock)){c->render=c->model;c->render_save_failed=c->save_failed;c->render_action_error=c->action_error;ReleaseSRWLockShared(&c->lock);}
        Model *m=&c->render;char setting_label[128];uint32_t amount,scale;int aggro;
        AcquireSRWLockShared(&c->lock);amount=(uint32_t)c->batch_count;scale=(uint32_t)c->attack_scale;aggro=c->draw_aggro;ReleaseSRWLockShared(&c->lock);
        tr(c,"summon.count","Summons per click (1-8)",NULL,0,setting_label,sizeof(setting_label));int changed=ui->input_uint32(ui->user,sv(setting_label),&amount,1,1);
        tr(c,"summon.attack","Companion ATK multiplier (1-100)",NULL,0,setting_label,sizeof(setting_label));changed|=ui->input_uint32(ui->user,sv(setting_label),&scale,1,10);
        tr(c,"summon.aggro","Enemies prioritize companions",NULL,0,setting_label,sizeof(setting_label));changed|=ui->checkbox(ui->user,sv(setting_label),&aggro);
        if(changed){if(amount<1)amount=1;if(amount>COMPANIONS)amount=COMPANIONS;if(scale<1)scale=1;if(scale>100)scale=100;AcquireSRWLockExclusive(&c->lock);c->batch_count=(int)amount;c->attack_scale=(int)scale;c->draw_aggro=aggro!=0;++c->settings_revision;ReleaseSRWLockExclusive(&c->lock);}
        if(m->scan_error[0]){label(c,"error.scan","Reading nearby bosses failed");ui->text(ui->user,sv(m->scan_error));}
        if(c->render_action_error==1)label(c,"error.capacity","At most eight companions; recall them or reduce summons per click");
        else if(c->render_action_error==2)label(c,"pool.empty","Approach a world boss once to add it to the saved pool");
        else if(c->render_action_error==3)label(c,"error.allocation","Companion allocation failed; try summoning fewer");
        if(m->aggro_failed)label(c,"error.aggro","Enemy targeting update failed; see the runtime log");
        button(c,"action.scan","Read nearby bosses",CMD_SCAN);
        button(c,"action.random","Summon random learned boss",CMD_RANDOM);
        button(c,"action.recall","Recall / cancel all companions",CMD_RECALL);
        if(m->state==ST_ERROR){label(c,"error.operation","Operation failed; see details below");ui->text(ui->user,sv(m->error));}
        if(c->render_save_failed)label(c,"error.save","Boss records could not be saved; retrying automatically");
        if(m->state==ST_NO_WORLD)label(c,"error.world","Enter the open world before using this panel");
        if(!m->count)label(c,"pool.empty","Approach a world boss once to add it to the saved pool");
        char count[24],level[24],b[512];snprintf(count,sizeof(count),"%d",m->count);snprintf(level,sizeof(level),"%d",m->ceiling);
        CabbirdStringViewV1 args[]={sv(count),sv(level)};
        tr(c,"pool.summary","Learned bosses {0} | highest world-table monster level {1}",args,2,b,sizeof(b));ui->text(ui->user,sv(b));
        if(m->state==ST_LOADING)label(c,"state.loading","Initializing native boss combat systems; Recall cancels the request");
        if(m->state==ST_REMOVING)label(c,"state.removing","Recalling; summon again after it finishes");
        for(int slot=0;slot<COMPANIONS;slot++)if(m->companions[slot].entity){
            CompanionView *v=&m->companions[slot];char id[24],lv[24],hp[48],target[24];snprintf(id,sizeof(id),"%d",v->entity);snprintf(lv,sizeof(lv),"%d",v->level);snprintf(hp,sizeof(hp),"%.0f / %.0f",(double)v->hp,(double)v->max_hp);snprintf(target,sizeof(target),"%d",v->target);
            CabbirdStringViewV1 a[]={sv(id),sv(lv),sv(hp),sv(target)};tr(c,"summon.readback","Entity {0} | Lv {1} | HP {2} | target {3}",a,4,b,sizeof(b));ui->text(ui->user,sv(b));
            if(v->state==ST_ERROR){label(c,"error.operation","Operation failed; see details below");ui->text(ui->user,sv(v->error));}
            else if(v->state==ST_LOADING)label(c,"state.loading","Initializing native boss combat systems; Recall cancels the request");
            else if(v->state==ST_REMOVING)label(c,"state.removing","Recalling; summon again after it finishes");
        }
        for(int i=0;i<m->count;i++){
            ui->separator(ui->user);char id[24];snprintf(id,sizeof(id),"%d",m->rows[i].config);
            CabbirdStringViewV1 a[]={sv(m->rows[i].name),sv(id)};tr(c,"action.fixed","Summon {0} (#{1})",a,2,b,sizeof(b));
            if(ui->button(ui->user,sv(b),0,0))InterlockedExchange(&c->command,CMD_FIXED+i);
        }
    }
    c->windows->end(c->windows->user,c->window);
}
static CabbirdStatusV1 cleanup_one(void *raw) {
    Context *c=raw;if(!c->requested&&!rooted_sources(c))return status(0,NULL);
    Work w={0};w.c=c;w.cleanup=1;CabbirdStatusV1 r=c->runtime->with_runtime(c->runtime->user,run_game,&w);
    if(w.error[0])c->core->log(c->core->user,3,sv(w.error));
    return r;
}
static CabbirdStatusV1 CABBIRD_CALL cleanup(void *raw){
    Context *c=raw;CabbirdStatusV1 result=status(0,NULL);
    if(has_threats(c)){Work w={0};w.c=c;w.cleanup=1;result=c->runtime->with_runtime(c->runtime->user,update_aggro,&w);if(w.error[0])c->core->log(c->core->user,3,sv(w.error));}
    for(int i=0;i<COMPANIONS;i++){Context *v=companion_at(c,i);if(v){CabbirdStatusV1 r=cleanup_one(v);if(!OK(r))result=r;}}
    return result;
}
static const void *query(const CabbirdHostApiV1 *h,const char *id,size_t size) {
    const void *p=NULL;if(!OK(h->query_service(h->host_context,sv(id),1,&p))||!p)return NULL;
    const uint32_t *prefix=p;return prefix[0]>=size&&prefix[1]>=1?p:NULL;
}
static CabbirdStatusV1 CABBIRD_CALL load(const CabbirdHostApiV1 *h,void **out) {
    if(!h||h->struct_size<sizeof(*h)||h->api_major!=1||!h->query_service||!out)return status(1,"invalid host API");
    *out=NULL;Context *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));if(!c)return status(5,"allocation failed");InitializeSRWLock(&c->lock);InitializeSRWLock(&c->save_lock);
    c->core=query(h,CABBIRD_CORE_SERVICE_V1_ID,sizeof(*c->core));c->ui=query(h,CABBIRD_UI_SERVICE_V1_ID,sizeof(*c->ui));
    c->windows=query(h,CABBIRD_WINDOW_SERVICE_V1_ID,sizeof(*c->windows));c->locale=query(h,CABBIRD_LOCALIZATION_SERVICE_V1_ID,sizeof(*c->locale));
    c->runtime=query(h,CABBIRD_IL2CPP_SERVICE_V1_ID,sizeof(*c->runtime));c->lifecycle=query(h,CABBIRD_GAME_LIFECYCLE_SERVICE_V1_ID,sizeof(*c->lifecycle));
    c->config=query(h,CABBIRD_CONFIG_SERVICE_V1_ID,sizeof(*c->config));c->json=query(h,CABBIRD_JSON_SERVICE_V1_ID,sizeof(*c->json));c->scheduler=query(h,CABBIRD_SCHEDULER_SERVICE_V1_ID,sizeof(*c->scheduler));
    if(!c->core||!c->core->log||!c->ui||!c->ui->text||!c->ui->button||!c->ui->separator||!c->ui->input_uint32||!c->ui->checkbox||!c->windows||!c->windows->register_window||!c->windows->begin||!c->windows->end||!c->windows->release_window||!c->locale||!c->locale->translate||!c->runtime||!c->runtime->with_runtime||!c->lifecycle||!c->lifecycle->register_stop_cleanup||!c->lifecycle->unregister_stop_cleanup||!c->config||!c->config->register_schema||!c->config->read||!c->config->write_atomic||
       !c->json||!c->json->parse||!c->json->release||!c->json->object_find||!c->json->number_value||!c->json->string_value||!c->json->array_size||!c->json->array_item||!c->scheduler||!c->scheduler->schedule){HeapFree(GetProcessHeap(),0,c);return status(2,"required public service unavailable");}
    CabbirdGenerationHandleV1 registration={0};
    CabbirdStatusV1 registered=c->config->register_schema(c->config->user,sv(LIBRARY),1,(CabbirdByteSpanV1){(const uint8_t*)library_schema,sizeof(library_schema)-1},&registration);
    if(!OK(registered)){HeapFree(GetProcessHeap(),0,c);return registered;}
    registered=c->config->register_schema(c->config->user,sv(SETTINGS),1,(CabbirdByteSpanV1){(const uint8_t*)settings_schema,sizeof(settings_schema)-1},&registration);
    if(!OK(registered)){HeapFree(GetProcessHeap(),0,c);return registered;}
    if(!load_settings(c)){HeapFree(GetProcessHeap(),0,c);return status(2,"saved summon settings are invalid; existing file retained");}
    if(!load_library(c)){HeapFree(GetProcessHeap(),0,c);return status(2,"saved boss library is invalid; existing file retained");}
    if(c->count){char line[128];snprintf(line,sizeof(line),"BossCompanion restored %d saved boss records",c->count);c->core->log(c->core->user,1,sv(line));}
    *out=c;return status(0,NULL);
}
static CabbirdStatusV1 CABBIRD_CALL start(void *raw) {
    Context *c=raw;CabbirdStatusV1 r=c->lifecycle->register_stop_cleanup(c->lifecycle->user,cleanup,c,&c->cleanup);if(!OK(r))return r;
    char title[128];tr(c,"window.title","Boss Companion (Experimental)",NULL,0,title,sizeof(title));
    CabbirdWindowSpecV1 s={0};s.struct_size=sizeof(s);s.id=sv("boss-companion");s.title=sv(title);s.initial_width=620;s.initial_height=460;s.minimum_width=360;s.minimum_height=200;s.maximum_width=8192;s.maximum_height=8192;s.default_open=1;
    r=c->windows->register_window(c->windows->user,&s,&c->window);
    if(OK(r)){c->started=1;c->bindings_ready=0;InterlockedExchange(&c->command,CMD_AUDIT);}
    return r;
}
static CabbirdStatusV1 CABBIRD_CALL stop(void *raw,uint32_t deadline) {
    (void)deadline;Context *c=raw;c->started=0;
    if(companion_count(c)||rooted_sources(c)||has_threats(c))return status(CABBIRD_STATUS_V1_UNAVAILABLE,"Game cleanup has not completed");
    if(!save_library(c)||!save_settings(c))return status(5,"boss settings save failed; records retained");
    if(c->cleanup.id){CabbirdStatusV1 r=c->lifecycle->unregister_stop_cleanup(c->lifecycle->user,c->cleanup);if(!OK(r)&&r.code!=CABBIRD_STATUS_V1_NOT_FOUND)return r;c->cleanup.id=0;}
    if(c->window.id){CabbirdStatusV1 r=c->windows->release_window(c->windows->user,c->window);if(!OK(r)&&r.code!=CABBIRD_STATUS_V1_NOT_FOUND)return r;c->window.id=0;}
    return status(0,NULL);
}
static void CABBIRD_CALL unload(void *raw) { Context *c=raw;if(c){for(int i=0;i<COMPANIONS-1;i++)if(c->companions[i])HeapFree(GetProcessHeap(),0,c->companions[i]);HeapFree(GetProcessHeap(),0,c);} }
CABBIRD_SDK_EXPORT CabbirdStatusV1 CABBIRD_CALL CabbirdPluginEntryV1(CabbirdPluginDescriptorV1 *d) {
    if(!d||d->struct_size<sizeof(*d)||d->api_major!=1)return status(1,"invalid descriptor");
    d->api_minor=0;d->id=sv("local.boss-companion");d->name=sv("Boss Companion");d->author=sv("Local");d->version=sv("0.1.9+local.squad.1");
    d->on_load=load;d->on_start=start;d->on_stop=stop;d->on_unload=unload;d->on_update=update;d->on_draw=draw;return status(0,NULL);
}
