#include "dak/system_layer.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
static void fill(uint8_t *v,uint8_t x){size_t i;for(i=0;i<DAK_SYSTEM_LAYER_COUNT;++i)v[i]=x;}
static void test_catalog(void){size_t n=0;const dak_system_layer_descriptor *all=dak_system_layer_catalog(&n);assert(all&&n==23u&&dak_system_layer_validate_catalog()==DAK_SYSTEM_LAYER_OK);assert(dak_system_layer_find(0)==NULL&&dak_system_layer_find(24)==NULL);assert(dak_system_layer_find(23)->maturity==DAK_MATURITY_POLICY_IMPLEMENTED);assert(dak_system_layer_find(23)->required_capabilities&DAK_CAP_GAME_SESSION);}
static void test_supervisor_gate(void){uint8_t m[DAK_SYSTEM_LAYER_COUNT];uint32_t missing=0;fill(m,1);m[DAK_LAYER_SERVICE_SUPERVISOR-1u]=0;assert(dak_system_layer_dependencies_ready(23,m,DAK_SYSTEM_LAYER_COUNT,1,&missing)==DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY);assert(missing&DAK_SYSTEM_LAYER_BIT(DAK_LAYER_SERVICE_SUPERVISOR));}
static void test_authority(void){uint8_t m[DAK_SYSTEM_LAYER_COUNT];dak_system_layer_authorization r;uint64_t caps=DAK_CAP_PROCESS_ISOLATE|DAK_CAP_SERVICE_CONTROL|DAK_CAP_DISPLAY_PRESENT|DAK_CAP_GAME_SESSION;fill(m,2);assert(dak_system_layer_authorize(23,1,1,1,m,DAK_SYSTEM_LAYER_COUNT,caps,&r)==DAK_SYSTEM_LAYER_OK&&r.authorized);assert(dak_system_layer_authorize(23,1,1,1,m,DAK_SYSTEM_LAYER_COUNT,caps&~DAK_CAP_GAME_SESSION,&r)==DAK_SYSTEM_LAYER_CAPABILITY_DENIED&&r.missing_capabilities==DAK_CAP_GAME_SESSION);assert(dak_system_layer_authorize(23,0,1,1,m,DAK_SYSTEM_LAYER_COUNT,caps,&r)==DAK_SYSTEM_LAYER_MATURITY_TOO_LOW);}
static void test_promotion(void){assert(dak_system_layer_check_promotion(23,0,1,0)==DAK_SYSTEM_LAYER_EVIDENCE_MISSING);assert(dak_system_layer_check_promotion(23,0,1,DAK_EVIDENCE_SOURCE_PRESENT|DAK_EVIDENCE_POLICY_TESTS_PASS)==DAK_SYSTEM_LAYER_OK);assert(dak_system_layer_check_promotion(23,0,2,UINT32_MAX)==DAK_SYSTEM_LAYER_INVALID_PROMOTION);}
int main(void){test_catalog();test_supervisor_gate();test_authority();test_promotion();puts("DAK_SOVEREIGN_SYSTEM_LAYER_V1:PASS");return 0;}
