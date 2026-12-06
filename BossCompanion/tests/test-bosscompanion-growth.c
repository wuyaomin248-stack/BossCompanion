/* Actual production level selection against captured missing-growth-row boundary. */
#define main lifecycle_main
#include "test-bosscompanion-lifecycle.c"
#undef main
#undef assert
#define assert(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static CabbirdIl2CppTypeV1 tenemy={TB ".TDEnemy"},tpack={TB ".TDEnemyPack"},tproperty={TB ".TDUnitProperty"},ttemplate={TB ".TDTemplateValue"};
static Method etms[]={{"GetData",&tenemy,1,1,{&ti},100}};
static Method ptms[]={{"GetData",&tpack,1,1,{&ti},101}};
static Method utms[]={{"GetData",&tproperty,1,1,{&ti},102}};
static Method ttms[]={{"GetData",&ttemplate,1,1,{&ti},103}};
static Method eg[]={{"get_enemyType",&ti,0,0,{NULL},104},{"get_propertyId",&ti,0,0,{NULL},105}};
static Method pg[]={{"get_templateID",&ti,0,0,{NULL},106},{"get_propertyId",&ti,0,0,{NULL},107}};
static Method ug[]={{"get_baseAttributeId",&ti,0,0,{NULL},108}};
static Method tg[]={{"get_id",&ti,0,0,{NULL},109}};
static Cls ets={{TB ".TDEnemyTable"},etms,COUNT(etms)},pts={{TB ".TDEnemyPackTable"},ptms,COUNT(ptms)},uts={{TB ".TDUnitPropertyTable"},utms,COUNT(utms)},tts={{TB ".TDTemplateValueTable"},ttms,COUNT(ttms)};
static Cls er={ {TB ".TDEnemy"},eg,COUNT(eg)},pr={{TB ".TDEnemyPack"},pg,COUNT(pg)},ur={{TB ".TDUnitProperty"},ug,COUNT(ug)},template_class={{TB ".TDTemplateValue"},tg,COUNT(tg)};
static Obj enemy={&er,NULL,400070},pack={&pr,NULL,400070},property={&ur,NULL,400070},templates[256];
static int highest=110,base_present=1,pack_kind=3,pack_property=400070,failed_lookup,lookups;
static CabbirdIl2CppDomainV1 *CABBIRD_CALL domain(void){return (void*)&ets;}
static const CabbirdIl2CppAssemblyV1 **CABBIRD_CALL assemblies(const CabbirdIl2CppDomainV1 *d,size_t *n){static const CabbirdIl2CppAssemblyV1 *v[1];(void)d;v[0]=(void*)&ets;*n=1;return v;}
static CabbirdIl2CppImageV1 *CABBIRD_CALL image(const CabbirdIl2CppAssemblyV1 *a){return (void*)a;}
static Cls *CABBIRD_CALL find_class(const CabbirdIl2CppImageV1 *im,const char *ns,const char *name){
 (void)im;assert(!strcmp(ns,TB));
 if(!strcmp(name,"TDEnemyTable"))return &ets;
 if(!strcmp(name,"TDEnemyPackTable"))return &pts;
 if(!strcmp(name,"TDUnitPropertyTable"))return &uts;
 if(!strcmp(name,"TDTemplateValueTable"))return &tts;
 return NULL;
}
static Obj *CABBIRD_CALL growth_call(const Method *m,void *self,void **args,Obj **ex){
 *ex=NULL;
 switch(m->op){
 case 100:return &enemy;
 case 101:return &pack;
 case 102:return &property;
 case 103:{int id=*(int*)args[0];assert(lookups<256);Obj *o=&templates[lookups++];o->klass=&template_class;o->number=0;
  if(id==400070&&base_present)o->number=id;
  if(id>=3003001&&id<=3003000+highest)o->number=id;
  if(failed_lookup&&id>3003000){*ex=&enemy;return NULL;}return o;}
 case 104:return boxed(3);
 case 105:return boxed(400070);
 case 106:return boxed(pack_kind);
 case 107:return boxed(pack_property);
 case 108:return boxed(400070);
 case 109:return boxed(((Obj*)self)->number);
 default:abort();
 }
}
static int select_level(int ceiling,int has_pack,char *error){
 CabbirdIl2CppApiV1 a=api();a.il2cpp_domain_get=domain;a.il2cpp_domain_get_assemblies=assemblies;a.il2cpp_assembly_get_image=image;a.il2cpp_class_from_name=find_class;a.il2cpp_runtime_invoke=growth_call;
 Context c={0};c.ceiling=ceiling;Work w={0};w.a=&a;w.c=&c;Source s={0};s.row.config=400070;s.recipe.values[3]=has_pack?400070:0;
 box_count=0;lookups=0;int level=boss_level(&w,&s);if(error)strcpy(error,w.error);release_to(&w,0);return level;
}
int main(void){
 char error[256];
 assert(select_level(120,1,error)==110&&!error[0]);
 assert(select_level(78,1,error)==78&&!error[0]);
 assert(select_level(120,0,error)==110&&!error[0]);
 pack_kind=0;pack_property=0;assert(select_level(120,1,error)==110&&!error[0]);
 base_present=0;assert(select_level(120,1,error)==0&&strstr(error,"base attribute"));base_present=1;
 highest=0;assert(select_level(120,1,error)==0&&strstr(error,"growth level"));highest=110;
 failed_lookup=1;assert(select_level(120,1,error)==0&&strstr(error,"managed exception"));failed_lookup=0;
 assert(select_level(1000,1,error)==0&&strstr(error,"range"));
 assert(select_level(0,1,error)==0&&strstr(error,"range"));
 puts("production growth selection: missing 120 -> 110, existing row, absent/zero pack fallback, invalid base, no growth, managed failure and range boundaries passed");
 return 0;
}
