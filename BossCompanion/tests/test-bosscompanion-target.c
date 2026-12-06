#include <assert.h>
#include <stdio.h>
#include "production-under-test.h"

struct CabbirdIl2CppTypeV1 { const char *name; };
struct CabbirdIl2CppClassV1 { struct CabbirdIl2CppTypeV1 *type; struct CabbirdIl2CppClassV1 *parent; };
struct CabbirdIl2CppObjectV1 { struct CabbirdIl2CppClassV1 *klass; void *payload; };

static CabbirdIl2CppClassV1 *CABBIRD_CALL object_class(Obj *o) { return o->klass; }
static Cls *CABBIRD_CALL class_parent(Cls *k) { return k->parent; }
static CabbirdIl2CppTypeV1 *CABBIRD_CALL class_type(Cls *k) { return k->type; }
static const char *CABBIRD_CALL type_name(const CabbirdIl2CppTypeV1 *t) { return t->name; }
static void CABBIRD_CALL no_free(void *p) { (void)p; }
static void *CABBIRD_CALL object_unbox(Obj *o) { return o->payload; }

int main(void) {
    CabbirdIl2CppTypeV1 object_type={"System.Object"}, handle_type={"Lens.Gameplay.Modules.BigWorld.EntityHandle"};
    CabbirdIl2CppTypeV1 value_type={"System.ValueType"}, boxed_type={"Fixture.BoxedHandle"};
    Cls object_class_info={&object_type,NULL}, handle_class_info={&handle_type,&object_class_info};
    Cls value_class_info={&value_type,&object_class_info}, boxed_class_info={&boxed_type,&value_class_info};
    int payload=17;
    Obj entity_handle={&handle_class_info,NULL}, boxed_value={&boxed_class_info,&payload};
    CabbirdIl2CppApiV1 api={0};
    api.il2cpp_object_get_class=object_class;api.il2cpp_class_get_parent=class_parent;api.il2cpp_class_get_type=class_type;
    api.il2cpp_type_get_name=type_name;api.il2cpp_free=no_free;api.il2cpp_object_unbox=object_unbox;
    Work w={0};w.a=&api;

    /* EntityHandle is a class in the captured game dump; runtime_invoke needs its object reference. */
    assert(argument(&w,&entity_handle)==&entity_handle);
    /* Value-type arguments, if encountered, must instead use the payload from their boxed object. */
    assert(argument(&w,&boxed_value)==&payload);
    assert(argument(&w,NULL)==NULL);
    puts("BossCompanion IL2CPP argument marshalling regression passed");
    return 0;
}
