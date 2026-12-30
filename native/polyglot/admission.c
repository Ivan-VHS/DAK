#include "dak/polyglot/admission.h"
#include <string.h>
#define COMMON (DAK_EVIDENCE_CALLER_AUTHENTICATED|DAK_EVIDENCE_CAPABILITY_GRANTED|DAK_EVIDENCE_RESOURCE_LIMITS_APPLIED)
#define EXTERNAL (COMMON|DAK_EVIDENCE_TOOLCHAIN_SELECTED|DAK_EVIDENCE_SUPERVISOR_QUALIFIED)
#define ADAPTER (COMMON|DAK_EVIDENCE_ADAPTER_CONFORMANT)
#define NATIVE (COMMON|DAK_EVIDENCE_TOOLCHAIN_SELECTED|DAK_EVIDENCE_NATIVE_BACKEND_QUALIFIED|DAK_EVIDENCE_ARTIFACT_TRUSTED)
static const char *const languages[DAK_LANGUAGE_COUNT]={"Reaper","Assembly","C","Rust","C++","Pytyliki","Python","TypeScript","QML","C#","Lua","GLSL","Odin","Dart","Zig"};
static const char *const zones[DAK_ZONE_COUNT]={"boot","kernel","driver","userspace","desktop","host-tooling","firmware"};
static const char *const reasons[]={"none","inspection-only","external-process-ready","adapter-ready","native-backend-ready","bad-request","bad-abi","unknown-language","unknown-zone","unknown-mode","source-too-large","firmware-execution-forbidden","privileged-boundary-required","userspace-boundary-required","toolchain-not-selected","supervisor-not-qualified","adapter-not-conformant","native-backend-not-qualified","caller-not-authenticated","capability-not-granted","resource-limits-missing","artifact-not-trusted"};
static int user_zone(dak_execution_zone z){return z==DAK_ZONE_USERSPACE||z==DAK_ZONE_DESKTOP||z==DAK_ZONE_HOST_TOOLING;}
static int privileged_zone(dak_execution_zone z){return z==DAK_ZONE_BOOT||z==DAK_ZONE_KERNEL||z==DAK_ZONE_DRIVER;}
static dak_admission_status finish(dak_admission_result *r,dak_admission_status s,dak_admission_reason why,uint32_t need,uint32_t miss){
 r->status=s;r->reason=why;r->required_evidence=need;r->missing_evidence=miss;r->accepted=(uint8_t)(s==DAK_ADMISSION_ACCEPTED);return s;
}
static dak_admission_reason missing_reason(uint32_t m){
 if(m&DAK_EVIDENCE_TOOLCHAIN_SELECTED)return DAK_ADMISSION_REASON_TOOLCHAIN_NOT_SELECTED;
 if(m&DAK_EVIDENCE_SUPERVISOR_QUALIFIED)return DAK_ADMISSION_REASON_SUPERVISOR_NOT_QUALIFIED;
 if(m&DAK_EVIDENCE_ADAPTER_CONFORMANT)return DAK_ADMISSION_REASON_ADAPTER_NOT_CONFORMANT;
 if(m&DAK_EVIDENCE_NATIVE_BACKEND_QUALIFIED)return DAK_ADMISSION_REASON_NATIVE_BACKEND_NOT_QUALIFIED;
 if(m&DAK_EVIDENCE_CALLER_AUTHENTICATED)return DAK_ADMISSION_REASON_CALLER_NOT_AUTHENTICATED;
 if(m&DAK_EVIDENCE_CAPABILITY_GRANTED)return DAK_ADMISSION_REASON_CAPABILITY_NOT_GRANTED;
 if(m&DAK_EVIDENCE_RESOURCE_LIMITS_APPLIED)return DAK_ADMISSION_REASON_RESOURCE_LIMITS_MISSING;
 if(m&DAK_EVIDENCE_ARTIFACT_TRUSTED)return DAK_ADMISSION_REASON_ARTIFACT_NOT_TRUSTED;
 return DAK_ADMISSION_REASON_BAD_REQUEST;
}
dak_admission_status dak_polyglot_admit(const dak_admission_request *q,dak_admission_result *r){
 uint32_t need=0u,miss;
 if(!r)return DAK_ADMISSION_INVALID_ARGUMENT;
 memset(r,0,sizeof(*r));r->struct_size=(uint32_t)sizeof(*r);r->abi_version=DAK_ADMISSION_ABI_VERSION;
 if(!q)return finish(r,DAK_ADMISSION_INVALID_ARGUMENT,DAK_ADMISSION_REASON_BAD_REQUEST,0u,0u);
 if(q->struct_size!=(uint32_t)sizeof(*q)||q->abi_version!=DAK_ADMISSION_ABI_VERSION)
  return finish(r,DAK_ADMISSION_ABI_MISMATCH,DAK_ADMISSION_REASON_BAD_ABI,0u,0u);
 if((unsigned)q->language>=(unsigned)DAK_LANGUAGE_COUNT)
  return finish(r,DAK_ADMISSION_INVALID_ARGUMENT,DAK_ADMISSION_REASON_UNKNOWN_LANGUAGE,0u,0u);
 if((unsigned)q->zone>=(unsigned)DAK_ZONE_COUNT)
  return finish(r,DAK_ADMISSION_INVALID_ARGUMENT,DAK_ADMISSION_REASON_UNKNOWN_ZONE,0u,0u);
 if((unsigned)q->mode>=(unsigned)DAK_ADMISSION_MODE_COUNT)
  return finish(r,DAK_ADMISSION_INVALID_ARGUMENT,DAK_ADMISSION_REASON_UNKNOWN_MODE,0u,0u);
 if(q->source_bytes>DAK_ADMISSION_MAX_SOURCE_BYTES)
  return finish(r,DAK_ADMISSION_LIMIT_EXCEEDED,DAK_ADMISSION_REASON_SOURCE_TOO_LARGE,0u,0u);
 if(q->mode==DAK_ADMISSION_INSPECT_ONLY)
  return finish(r,DAK_ADMISSION_ACCEPTED,DAK_ADMISSION_REASON_INSPECTION_ONLY,0u,0u);
 if(q->zone==DAK_ZONE_FIRMWARE)
  return finish(r,DAK_ADMISSION_DENIED,DAK_ADMISSION_REASON_FIRMWARE_EXECUTION_FORBIDDEN,0u,0u);
 switch(q->mode){
 case DAK_ADMISSION_EXTERNAL_PROCESS:
  if(!user_zone(q->zone))return finish(r,DAK_ADMISSION_DENIED,DAK_ADMISSION_REASON_USERSPACE_BOUNDARY_REQUIRED,EXTERNAL,EXTERNAL);
  need=EXTERNAL;break;
 case DAK_ADMISSION_VERSIONED_ADAPTER:
  if(!user_zone(q->zone))return finish(r,DAK_ADMISSION_DENIED,DAK_ADMISSION_REASON_USERSPACE_BOUNDARY_REQUIRED,ADAPTER,ADAPTER);
  need=ADAPTER;break;
 case DAK_ADMISSION_NATIVE_BACKEND:
  if(!privileged_zone(q->zone))return finish(r,DAK_ADMISSION_DENIED,DAK_ADMISSION_REASON_PRIVILEGED_BOUNDARY_REQUIRED,NATIVE,NATIVE);
  need=NATIVE;break;
 default:return finish(r,DAK_ADMISSION_INVALID_ARGUMENT,DAK_ADMISSION_REASON_UNKNOWN_MODE,0u,0u);
 }
 miss=need&~q->evidence;
 if(miss)return finish(r,DAK_ADMISSION_DENIED,missing_reason(miss),need,miss);
 if(q->mode==DAK_ADMISSION_EXTERNAL_PROCESS)return finish(r,DAK_ADMISSION_ACCEPTED,DAK_ADMISSION_REASON_EXTERNAL_PROCESS_READY,need,0u);
 if(q->mode==DAK_ADMISSION_VERSIONED_ADAPTER)return finish(r,DAK_ADMISSION_ACCEPTED,DAK_ADMISSION_REASON_ADAPTER_READY,need,0u);
 return finish(r,DAK_ADMISSION_ACCEPTED,DAK_ADMISSION_REASON_NATIVE_BACKEND_READY,need,0u);
}
const char *dak_language_name(dak_language x){return (unsigned)x<(unsigned)DAK_LANGUAGE_COUNT?languages[(unsigned)x]:"unknown";}
const char *dak_execution_zone_name(dak_execution_zone x){return (unsigned)x<(unsigned)DAK_ZONE_COUNT?zones[(unsigned)x]:"unknown";}
const char *dak_admission_reason_name(dak_admission_reason x){return (unsigned)x<(unsigned)(sizeof(reasons)/sizeof(reasons[0]))?reasons[(unsigned)x]:"unknown";}
