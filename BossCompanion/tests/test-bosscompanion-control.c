/* Production initializer must select the mode which actually executes skill tracks. */
#define main lifecycle_main
#include "test-bosscompanion-lifecycle.c"
#undef main
#undef assert
#define assert(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static CabbirdIl2CppTypeV1 tnet={NET},tstr={"System.String"},ttype={"System.Type"},tobj={"System.Object"};
static Method enum_methods[]={{"Parse",&tobj,1,2,{&ttype,&tstr},201}};
static Method data_methods[]={
 {"SetOwner",&tv,0,1,{&th},202},{"SetIsLocalLogic",&tv,0,1,{&tb},203},
 {"SetPlayerNetworkState",&tv,0,1,{&tnet},204},{"get_isMainControl",&tb,0,0,{NULL},205}
};
static Cls enum_class={{"System.Enum"},enum_methods,COUNT(enum_methods)},net_class={{NET},NULL,0},value_class={{"System.ValueType"},NULL,0};
static Cls str_class={{"System.String"},NULL,0},type_class={{"System.RuntimeType"},NULL,0},bool_class={{"System.Boolean"},NULL,0};
static Obj net_object={&net_class,NULL,0},type_obj={&type_class,NULL,0},str_obj={&str_class,NULL,0};
static int calls,main_control=1,fault;
static Cls *CABBIRD_CALL control_parent(Cls *k){return k==&net_class?&value_class:NULL;}
static CabbirdIl2CppDomainV1 *CABBIRD_CALL domain(void){return (void*)&enum_class;}
static const CabbirdIl2CppAssemblyV1 **CABBIRD_CALL assemblies(const CabbirdIl2CppDomainV1 *d,size_t *n){static const CabbirdIl2CppAssemblyV1 *v[1];(void)d;v[0]=(void*)&enum_class;*n=1;return v;}
static CabbirdIl2CppImageV1 *CABBIRD_CALL image(const CabbirdIl2CppAssemblyV1 *a){return (void*)a;}
static Cls *CABBIRD_CALL find_class(const CabbirdIl2CppImageV1 *im,const char *ns,const char *name){(void)im;return !strcmp(ns,"System")&&!strcmp(name,"Enum")?&enum_class:NULL;}
static Obj *CABBIRD_CALL type_object(const CabbirdIl2CppTypeV1 *t){assert(t==&tnet);return &type_obj;}
static Obj *CABBIRD_CALL make_string(const char *s){str_obj.link=(Obj*)s;return &str_obj;}
static Obj *CABBIRD_CALL control_call(const Method *m,void *self,void **args,Obj **ex){
 *ex=NULL;
 switch(m->op){
 case 201:assert(args[0]==&type_obj);assert(!strcmp((const char*)((Obj*)args[1])->link,"LocalControlled"));return &net_object;
 case 202:assert(self==&data&&args[0]==&handle);calls|=1;return NULL;
 case 203:assert(self==&data&&*(unsigned char*)args[0]==1);calls|=2;return NULL;
 case 204:assert(self==&data&&*(int*)args[0]==0);calls|=4;if(fault)*ex=&data;return NULL;
 case 205:{Obj *b=boxed(main_control);b->klass=&bool_class;return b;}
 default:abort();
 }
}
int main(void){
 CabbirdIl2CppApiV1 a=api();a.il2cpp_class_get_parent=control_parent;a.il2cpp_domain_get=domain;a.il2cpp_domain_get_assemblies=assemblies;a.il2cpp_assembly_get_image=image;a.il2cpp_class_from_name=find_class;a.il2cpp_type_get_object=type_object;a.il2cpp_string_new=make_string;a.il2cpp_runtime_invoke=control_call;
 dc.methods=data_methods;dc.count=COUNT(data_methods);Work w={0};w.a=&a;
 assert(initialize_summon(&w,&data,&handle)&&calls==7&&!w.error[0]);release_to(&w,0);
 main_control=0;assert(!initialize_summon(&w,&data,&handle)&&strstr(w.error,"main control"));release_to(&w,0);
 main_control=1;fault=1;w.error[0]=0;calls=0;assert(!initialize_summon(&w,&data,&handle)&&strstr(w.error,"managed exception")&&calls==5);release_to(&w,0);
 puts("production initialization requires LocalControlled, local numerical logic, retained main control and managed-error handling: passed");return 0;
}
