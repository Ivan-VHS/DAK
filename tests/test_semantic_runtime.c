#include "dak/semantic/runtime.h"
#include <stdio.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed %s:%d: %s\n",__FILE__,__LINE__,#x);return 0;} }while(0)
static const dak_semantic_symbol_v2 *find(const char *t){return dak_semantic_find_term(t);}
static dak_semantic_status_v2 run(const char *t,uint64_t a,uint64_t b,dak_semantic_result_v2 *r){
 const dak_semantic_symbol_v2 *s=find(t);if(s==NULL)return DAK_SEMANTIC_UNKNOWN_SYMBOL;
 const dak_semantic_request_v2 q={DAK_SEMANTIC_RUNTIME_ABI_VERSION,s->id,NULL,0u,a,b,0u};return dak_semantic_dispatch(&q,r);
}
static int test_catalogue(void){
 CHECK(dak_semantic_catalogue_validate());CHECK(dak_semantic_symbol_count()==487u);
 CHECK(find("люцифер")!=NULL);CHECK(find("левиафан")!=NULL);CHECK(find("маммона")!=NULL);
 CHECK(dak_semantic_symbol_at(dak_semantic_symbol_count())==NULL);return 1;
}
static int test_budget(void){
 dak_semantic_result_v2 r={0};CHECK(run("маммона",40u,100u,&r)==DAK_SEMANTIC_PLAN_READY);
 CHECK(r.output0==60u&&r.output1==100u);CHECK(run("маммона",101u,100u,&r)==DAK_SEMANTIC_BUDGET_DENIED);return 1;
}
static int test_stream(void){
 dak_semantic_result_v2 r={0};CHECK(run("левиафан",9u,10u,&r)==DAK_SEMANTIC_PLAN_READY);
 CHECK(run("левиафан",10u,10u,&r)==DAK_SEMANTIC_BACKPRESSURE);return 1;
}
static int test_deadline_transaction(void){
 dak_semantic_result_v2 r={0};CHECK(run("свечи",1000u,250u,&r)==DAK_SEMANTIC_PLAN_READY);
 CHECK(r.output0==1250u);CHECK(run("чёрная месса",12u,13u,&r)==DAK_SEMANTIC_REVISION_CONFLICT);
 CHECK(run("чёрная месса",13u,13u,&r)==DAK_SEMANTIC_PLAN_READY);return 1;
}
static int test_authority_boundary(void){
 dak_semantic_result_v2 r={0};CHECK(run("люцифер",0u,0u,&r)==DAK_SEMANTIC_PLAN_READY);
 CHECK(r.required_capabilities==0u&&!r.host_action_performed);
 CHECK(run("печать соломона",0u,0u,&r)==DAK_SEMANTIC_ADAPTER_REQUIRED);return 1;
}
static int test_invalid(void){
 dak_semantic_result_v2 r={0};const dak_semantic_request_v2 q={0};
 CHECK(dak_semantic_dispatch(&q,&r)==DAK_SEMANTIC_INVALID_ARGUMENT);
 CHECK(dak_semantic_find_term(NULL)==NULL);CHECK(dak_semantic_find_id(UINT32_MAX)==NULL);return 1;
}
int main(void){
 CHECK(test_catalogue());CHECK(test_budget());CHECK(test_stream());CHECK(test_deadline_transaction());
 CHECK(test_authority_boundary());CHECK(test_invalid());puts("DAK Semantic Runtime v2: PASS");return 0;
}
