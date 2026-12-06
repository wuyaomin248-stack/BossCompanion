/* Regression from live HeroEntity.data hiding Entity.data. */
#include "production-under-test.h"
#include <assert.h>
#include <stdlib.h>
typedef struct TestField { const char *name,*type;unsigned flags; } TestField;
typedef struct TestClass { struct TestClass *parent;TestField *field; } TestClass;
typedef struct TestObject { TestClass *klass; } TestObject;
static Cls *CABBIRD_CALL obj_class(Obj *o){return (Cls*)((TestObject*)o)->klass;}
static Cls *CABBIRD_CALL parent(Cls *c){return (Cls*)((TestClass*)c)->parent;}
static Field *CABBIRD_CALL find_field(Cls *c,const char *name){TestField *f=((TestClass*)c)->field;return f&&!strcmp(f->name,name)?(Field*)f:NULL;}
static uint32_t CABBIRD_CALL flags(Field *f){return ((TestField*)f)->flags;}
static CabbirdIl2CppTypeV1 *CABBIRD_CALL field_type(Field *f){return (CabbirdIl2CppTypeV1*)((TestField*)f)->type;}
static const char *CABBIRD_CALL type_name(const CabbirdIl2CppTypeV1 *t){return _strdup((const char*)t);}
static void CABBIRD_CALL free_type(void *p){free(p);}
int main(void){
    TestField base={"data",BW ".BaseData",0},hero={"data",BW ".HeroData",0};
    TestClass parent_class={NULL,&base},hero_class={&parent_class,&hero};TestObject object={&hero_class};
    CabbirdIl2CppApiV1 api={0};api.il2cpp_object_get_class=obj_class;api.il2cpp_class_get_parent=parent;
    api.il2cpp_class_get_field_from_name=find_field;api.il2cpp_field_get_flags=flags;api.il2cpp_field_get_type=field_type;
    api.il2cpp_type_get_name=type_name;api.il2cpp_free=free_type;Work w={0};w.a=&api;
    assert(field_info(&w,(Obj*)&object,"data",BW ".BaseData")== (Field*)&base);
    assert(field_info(&w,(Obj*)&object,"data",BW ".HeroData")== (Field*)&hero);
    assert(!field_info(&w,(Obj*)&object,"data","System.Int32"));
    hero.flags=0x10;assert(field_info(&w,(Obj*)&object,"data",BW ".BaseData")== (Field*)&base);
    parent_class.field=NULL;assert(!field_info(&w,(Obj*)&object,"data",BW ".BaseData"));
    puts("BossCompanion inherited field shadow regression: 5 cases passed");return 0;
}
