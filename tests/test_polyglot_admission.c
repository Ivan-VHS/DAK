#include "dak/polyglot/admission.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static dak_admission_request make(dak_language l,dak_execution_zone z,dak_admission_mode m){
 dak_admission_request q;memset(&q,0,sizeof(q));q.struct_size=(uint32_t)sizeof(q);q.abi_version=DAK_ADMISSION_ABI_VERSION;q.language=l;q.zone=z;q.mode=m;return q;
}
static void inspection(void){
 dak_admission_request q=make(DAK_LANGUAGE_RUST,DAK_ZONE_KERNEL,DAK_ADMISSION_INSPECT_ONLY);dak_admission_result r;q.evidence=UINT32_MAX;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_ACCEPTED);assert(r.accepted==1u);assert(r.required_evidence==0u);
}
static void external_process(void){
 const uint32_t ev=DAK_EVIDENCE_TOOLCHAIN_SELECTED|DAK_EVIDENCE_SUPERVISOR_QUALIFIED|DAK_EVIDENCE_CALLER_AUTHENTICATED|DAK_EVIDENCE_CAPABILITY_GRANTED|DAK_EVIDENCE_RESOURCE_LIMITS_APPLIED;
 dak_admission_request q=make(DAK_LANGUAGE_PYTHON,DAK_ZONE_USERSPACE,DAK_ADMISSION_EXTERNAL_PROCESS);dak_admission_result r;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_DENIED);assert(r.reason==DAK_ADMISSION_REASON_TOOLCHAIN_NOT_SELECTED);
 q.evidence=ev;assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_ACCEPTED);q.zone=DAK_ZONE_KERNEL;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_DENIED);assert(r.reason==DAK_ADMISSION_REASON_USERSPACE_BOUNDARY_REQUIRED);
}
static void adapter(void){
 dak_admission_request q=make(DAK_LANGUAGE_CPP,DAK_ZONE_DESKTOP,DAK_ADMISSION_VERSIONED_ADAPTER);dak_admission_result r;
 q.evidence=DAK_EVIDENCE_ADAPTER_CONFORMANT|DAK_EVIDENCE_CALLER_AUTHENTICATED|DAK_EVIDENCE_CAPABILITY_GRANTED|DAK_EVIDENCE_RESOURCE_LIMITS_APPLIED;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_ACCEPTED);q.evidence&=~(uint32_t)DAK_EVIDENCE_ADAPTER_CONFORMANT;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_DENIED);assert(r.reason==DAK_ADMISSION_REASON_ADAPTER_NOT_CONFORMANT);
}
static void native(void){
 dak_admission_request q=make(DAK_LANGUAGE_ASSEMBLY,DAK_ZONE_KERNEL,DAK_ADMISSION_NATIVE_BACKEND);dak_admission_result r;
 q.evidence=DAK_EVIDENCE_TOOLCHAIN_SELECTED|DAK_EVIDENCE_NATIVE_BACKEND_QUALIFIED|DAK_EVIDENCE_CALLER_AUTHENTICATED|DAK_EVIDENCE_CAPABILITY_GRANTED|DAK_EVIDENCE_RESOURCE_LIMITS_APPLIED|DAK_EVIDENCE_ARTIFACT_TRUSTED;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_ACCEPTED);q.zone=DAK_ZONE_DESKTOP;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_DENIED);assert(r.reason==DAK_ADMISSION_REASON_PRIVILEGED_BOUNDARY_REQUIRED);
 q.zone=DAK_ZONE_DRIVER;q.evidence&=~(uint32_t)DAK_EVIDENCE_ARTIFACT_TRUSTED;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_DENIED);assert(r.reason==DAK_ADMISSION_REASON_ARTIFACT_NOT_TRUSTED);
}
static void invalid_inputs(void){
 dak_admission_request q=make(DAK_LANGUAGE_C,DAK_ZONE_FIRMWARE,DAK_ADMISSION_NATIVE_BACKEND);dak_admission_result r;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_DENIED);assert(r.reason==DAK_ADMISSION_REASON_FIRMWARE_EXECUTION_FORBIDDEN);
 q=make((dak_language)999,DAK_ZONE_USERSPACE,DAK_ADMISSION_INSPECT_ONLY);assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_INVALID_ARGUMENT);
 q=make(DAK_LANGUAGE_C,DAK_ZONE_USERSPACE,DAK_ADMISSION_INSPECT_ONLY);q.abi_version++;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_ABI_MISMATCH);
 q.abi_version=DAK_ADMISSION_ABI_VERSION;q.struct_size--;assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_ABI_MISMATCH);
 q.struct_size=(uint32_t)sizeof(q);q.source_bytes=(uint64_t)DAK_ADMISSION_MAX_SOURCE_BYTES+1u;
 assert(dak_polyglot_admit(&q,&r)==DAK_ADMISSION_LIMIT_EXCEEDED);
}
int main(void){inspection();external_process();adapter();native();invalid_inputs();assert(strcmp(dak_language_name(DAK_LANGUAGE_REAPER),"Reaper")==0);puts("polyglot admission contracts: PASS");return 0;}
