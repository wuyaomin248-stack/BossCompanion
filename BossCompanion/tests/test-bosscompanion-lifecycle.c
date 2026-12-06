/* Contract fixtures follow captured runtime metadata and the failed summon:
 * entity 100732, config 320034, level 120, player camp, no owner.
 * A failed ownership initialization must not prevent Recall of that request. */
#include <assert.h>
#include <stdlib.h>
#include "production-under-test.h"

struct CabbirdIl2CppTypeV1 { const char *name; };
struct CabbirdMethodInfoV1 { const char *name; const CabbirdIl2CppTypeV1 *ret; unsigned stat,argc; const CabbirdIl2CppTypeV1 *params[2]; int op; };
struct CabbirdFieldInfoV1 { const char *name; CabbirdIl2CppTypeV1 *type; };
struct CabbirdIl2CppClassV1 { CabbirdIl2CppTypeV1 type; const Method *methods; size_t count; };
struct CabbirdIl2CppObjectV1 { Cls *klass; Obj *link; int number; };
static CabbirdIl2CppTypeV1 ti={"System.Int32"},tv={"System.Void"},th={HANDLE},te={BW ".Entity"},tp={BW ".PreloadComponent"},tb={"System.Boolean"};
static Method hm[]={ {"get_entity",&te,0,0,{NULL},1} };
static Method dm[]={ {"get_entityId",&ti,0,0,{NULL},2},{"get_configId",&ti,0,0,{NULL},3},{"get_level",&ti,0,0,{NULL},8},{"get_owner",&th,0,0,{NULL},4},{"get_IsWorldMonster",&tb,0,0,{NULL},9} };
static Method mm[]={ {"GetEntity",&th,1,1,{&ti},5},{"GetPreloadComponent",&tp,1,1,{&ti},6},{"RemoveEntityWithEntityId",&tv,1,1,{&ti},7} };
static Cls hc={{HANDLE},hm,COUNT(hm)},dc={{BW ".MonsterData"},dm,COUNT(dm)},ec={{BW ".Entity"},NULL,0};
static Cls ic={{"System.Int32"},NULL,0},mc={{BW ".EntityManager"},mm,COUNT(mm)};
static Field data_field={"data",&(CabbirdIl2CppTypeV1){BW ".BaseData"}};
static Obj data={&dc,NULL,100732},ent={&ec,&data,0},handle={&hc,&ent,0},boxes[256];
static int box_count,removals,config_id=320034,level=120,present=1;
static Cls *CABBIRD_CALL object_class(Obj *o){return o->klass;}
static Cls *CABBIRD_CALL parent(Cls *k){(void)k;return NULL;}
static CabbirdIl2CppTypeV1 *CABBIRD_CALL class_type(Cls *k){return &k->type;}
static const char *CABBIRD_CALL type_name(const CabbirdIl2CppTypeV1 *t){return t->name;}
static void CABBIRD_CALL no_free(void *p){(void)p;}
static void *CABBIRD_CALL unbox(Obj *o){return &o->number;}
static Root CABBIRD_CALL keep_object(Obj *o,bool pin){(void)pin;return o;}
static Obj *CABBIRD_CALL get_object(Root r){return r;}
static void CABBIRD_CALL free_object(Root r){(void)r;}
static const Method *CABBIRD_CALL next_method(Cls *k,void **it){size_t i=(size_t)*it;if(i>=k->count)return NULL;*it=(void*)(i+1);return &k->methods[i];}
static const char *CABBIRD_CALL method_name(const Method *m){return m->name;}
static uint32_t CABBIRD_CALL method_count(const Method *m){return m->argc;}
static uint32_t CABBIRD_CALL method_flags(const Method *m,uint32_t *impl){*impl=0;return m->stat?0x10:0;}
static const CabbirdIl2CppTypeV1 *CABBIRD_CALL method_return(const Method *m){return m->ret;}
static const CabbirdIl2CppTypeV1 *CABBIRD_CALL method_param(const Method *m,uint32_t i){assert(i<m->argc);return m->params[i];}
static Field *CABBIRD_CALL find_field(Cls *k,const char *name){return k==&ec&&!strcmp(name,"data")?&data_field:NULL;}
static uint32_t CABBIRD_CALL field_flags(Field *f){(void)f;return 0;}
static CabbirdIl2CppTypeV1 *CABBIRD_CALL field_type(Field *f){return f->type;}
static void CABBIRD_CALL field_value(Obj *o,Field *f,void *out){assert(f==&data_field);*(Obj**)out=o->link;}
static Obj *boxed(int n){assert(box_count<(int)COUNT(boxes));Obj *b=&boxes[box_count++];*b=(Obj){&ic,NULL,n};return b;}
static Obj *CABBIRD_CALL call(const Method *m,void *self,void **args,Obj **exception){
    *exception=NULL;
    switch(m->op){
    case 1:return ((Obj*)self)->link;
    case 2:return boxed(((Obj*)self)->number);
    case 3:return boxed(config_id);
    case 4:return ((Obj*)self)->link;
    case 5:assert(*(int*)args[0]==100732);return present?&handle:NULL;
    case 6:return NULL;
    case 7:assert(*(int*)args[0]==100732);++removals;return NULL;
    case 8:return boxed(level);
    case 9:{static Cls bc={{"System.Boolean"},NULL,0};Obj *b=boxed(0);b->klass=&bc;return b;}
    default:abort();
    }
}
static CabbirdIl2CppApiV1 api(void){
    CabbirdIl2CppApiV1 a={0};a.il2cpp_object_get_class=object_class;a.il2cpp_class_get_parent=parent;a.il2cpp_class_get_type=class_type;
    a.il2cpp_type_get_name=type_name;a.il2cpp_free=no_free;a.il2cpp_object_unbox=unbox;
    a.il2cpp_gchandle_new=keep_object;a.il2cpp_gchandle_get_target=get_object;a.il2cpp_gchandle_free=free_object;
    a.il2cpp_class_get_methods=next_method;a.il2cpp_method_get_name=method_name;a.il2cpp_method_get_param_count=method_count;
    a.il2cpp_method_get_flags=method_flags;a.il2cpp_method_get_return_type=method_return;a.il2cpp_method_get_param=method_param;
    a.il2cpp_class_get_field_from_name=find_field;a.il2cpp_field_get_flags=field_flags;a.il2cpp_field_get_type=field_type;
    a.il2cpp_field_get_value=field_value;a.il2cpp_runtime_invoke=call;return a;
}
int main(int argc,char **argv){
    CabbirdIl2CppApiV1 a=api();Context c={0};Work w={0};w.a=&a;w.c=&c;w.manager=&mc;
    c.requested=1;c.entity_id=100732;c.wanted_config=320034;c.wanted_level=120;c.wanted_owner_id=97706;
    if(argc>1&&!strcmp(argv[1],"signed-owner")){
        c.wanted_owner_id=-7;assert(summon_matches(&c,320034,120,2,2,-7,-7));
        puts("signed nonzero entity identities passed");return 0;
    }
    if(argc>1&&!strcmp(argv[1],"wrong-entity")){
        config_id=310014;assert(!cancel_owned(&w));assert(removals==0);puts("unrelated entity protected");return 0;
    }
    assert(cancel_owned(&w));
    assert(removals==1&&c.requested&&c.removing&&w.m.state==ST_REMOVING);
    assert(!w.error[0]);release_to(&w,0);
    present=0;w.m.entity=100732;w.m.level=120;w.m.target=42;w.m.hp=10;w.m.max_hp=20;w.m.checked=1;
    assert(settle_removal(&w,NULL));assert(!c.requested&&!c.removing);
    assert(w.m.entity==0&&w.m.level==0&&w.m.target==0&&w.m.hp==0&&w.m.max_hp==0&&w.m.checked==0);
    release_to(&w,0);puts("ownerless failed summon recall and cleared readback passed");return 0;
}
