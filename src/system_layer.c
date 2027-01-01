#include "dak/system_layer.h"
#define B(id) DAK_SYSTEM_LAYER_BIT(id)
#define D1(a) B(a)
#define D2(a,b) (D1(a)|D1(b))
#define D3(a,b,c) (D2(a,b)|D1(c))
#define D4(a,b,c,d) (D3(a,b,c)|D1(d))
#define D6(a,b,c,d,e,f) (D4(a,b,c,d)|D1(e)|D1(f))
static const dak_system_layer_descriptor layers[DAK_SYSTEM_LAYER_COUNT]={
{1,1,0,0,DAK_CAP_FIRMWARE_READ|DAK_CAP_BOOT_MEASURE,"firmware","Firmware & Handoff","DAK Boot","UEFI/ACPI/Device Tree handoff and GPT metadata contracts","No native EFI stub or automatic partition mutation is claimed."},
{2,1,3,D1(1),DAK_CAP_CPU_INIT|DAK_CAP_MEMORY_MAP,"bootstrap","Bootstrap","DAK Boot","Limine handoff validation, early kernel entry and boot trace","No handwritten long-mode jump is substituted."},
{3,2,2,D3(2,4,10),DAK_CAP_CPU_INIT|DAK_CAP_SCHEDULER,"scheduler-smp","Scheduler & SMP","DAK Kernel","Bounded scheduler, CPU affinity and SMP lifecycle contracts","Host tests do not prove AP startup or a booted SMP scheduler."},
{4,2,2,D1(2),DAK_CAP_MEMORY_MAP|DAK_CAP_MEMORY_ALLOC,"memory","Memory Management","DAK Kernel","Memory-map validation, frame allocation and page-table contracts","A complete user-space VM lifecycle is not yet present in Stage 1."},
{5,3,2,D3(1,2,4),DAK_CAP_DEVICE_ENUM|DAK_CAP_HARDWARE_INSPECT,"hal-bus","HAL & Bus Discovery","DAK Device Fabric","Read-only PCI/ACPI inventory and resource descriptions","Device discovery does not imply driver availability."},
{6,3,2,D2(4,5),DAK_CAP_DRIVER_BIND,"base-drivers","Base Drivers","DAK Device Fabric","Device registry, driver binding and framebuffer handoff","NVMe, MSI-X and vendor GPU acceleration are not hardware-qualified."},
{7,4,1,D2(4,6),DAK_CAP_FILESYSTEM_MOUNT|DAK_CAP_BLOCK_IO,"vfs","Virtual Filesystem","DAK Storage","Path safety, bounded storage accounting and filesystem contracts","RAM VFS policy is not a persistent on-disk filesystem driver."},
{8,4,0,D4(3,7,9,10),DAK_CAP_SERVICE_CONTROL|DAK_CAP_PROCESS_ISOLATE,"service-supervisor","Service Supervisor","DAK Services","Dependency-ordered service graph, restart policy and lifecycle","A complete PID 1 supervisor is not connected to Stage 1."},
{9,2,2,D1(4),DAK_CAP_PROCESS_ISOLATE,"security","Security & Capabilities","DAK Security","Deny-by-default capability ledger and bounded isolation policy","Policy tests do not prove complete runtime process isolation."},
{10,2,2,D3(2,4,9),DAK_CAP_SYSCALL_DISPATCH,"dabi64-syscall","DABI64 Syscall Boundary","DAK ABI","Versioned syscall descriptors and ReaperSystem operation ownership","Host ABI conformance does not prove every syscall is live-dispatched."},
{11,5,2,D3(6,8,10),DAK_CAP_NETWORK_ACCESS,"network","Network Services","DAK Network","IPv4/UDP/firewall policy and explicit capability admission","A complete NIC DMA datapath and DHCP client are not claimed."},
{12,5,1,D3(6,8,10),DAK_CAP_DISPLAY_PRESENT,"graphics","Graphics & Presentation","Mora Graphics","Framebuffer, display presentation and compositor/session boundary","No booted accelerated Mora session is implied. Audio/DSP is owned by VentuSample."},
{13,4,0,D3(7,8,9),DAK_CAP_PACKAGE_INSTALL,"package-manager","Package Manager","DAK Packages","Signed-manifest, bounded extraction and transactional package contract","A complete live package database and rollback engine are not claimed."},
{14,6,3,D4(1,2,4,7),DAK_CAP_RECOVERY_WRITE,"live-rescue","Live Rescue","DAK Recovery","Initramfs validation and build-integrated recovery image boundary","Rescue shell availability depends on the selected image profile."},
{15,6,2,D3(6,7,9),DAK_CAP_STORAGE_PARTITION,"partitioner","Partitioner","DAK Installer","Add-only GPT plan, separate backup and explicit destructive review","No implicit shrink, whole-disk formatting or partition replacement."},
{16,6,2,D2(14,15),DAK_CAP_SYSTEM_DEPLOY|DAK_CAP_RECOVERY_WRITE,"deployer","System Deployer","DAK Installer","Transactional image deployment, boot-entry preservation and recovery journal","Linux installer adapter is not a native kernel block driver."},
{17,3,2,D2(5,6),DAK_CAP_DEVICE_ENUM|DAK_CAP_HARDWARE_INSPECT,"hardware-detector","Hardware Detector","DAK Device Fabric","Stable device identity, inventory and driver matching","A matched driver descriptor does not prove safe hardware binding."},
{18,6,0,D3(8,12,13),DAK_CAP_USER_CONFIGURATION,"oobe","First-Run Setup","Mora Setup","Locale, account, timezone and privacy-preference setup","A complete first-boot wizard is not yet part of kernel bring-up."},
{19,6,2,D4(11,12,16,17),DAK_CAP_QA_EXECUTE,"qa-matrix","QA & Compatibility Matrix","DAK QA","Host/virtual-device test plans and explicit compatibility profiles","QEMU evidence and physical hardware qualification remain separate."},
{20,6,0,D3(7,8,19),DAK_CAP_FAULT_INJECT,"stress-recovery","Stress & Recovery","DAK QA","Bounded fault injection, journal recovery and crash-loop tests","Power-failure tests use virtual/fault-injection fixtures only."},
{21,1,0,D2(1,2),DAK_CAP_SECURE_VERIFY,"secure-boot","Secure Boot","DAK Security","Signature policy, key identity and boot-chain verification contract","Deployment is blocked until signed loader and key custody are verified."},
{22,6,3,D4(14,16,19,21),DAK_CAP_BUILD_RELEASE,"build-pipeline","Build & Delivery Pipeline","DAK Delivery","Kernel/initramfs/ISO build, checksum publication and evidence capture","Checksum publication is not signing; signed release is separate."},
{23,4,1,D6(3,7,8,9,10,12),DAK_CAP_PROCESS_ISOLATE|DAK_CAP_SERVICE_CONTROL|DAK_CAP_DISPLAY_PRESENT|DAK_CAP_GAME_SESSION,"game-session-broker","Game Session Broker","DAK Game Services","Generation-bound game lifecycle, scoped capabilities, fixed-tick input, surface leases and resource budgets","Privileged process, GPU and device effects still require trusted native providers."}
};
static int visit(uint16_t id,uint8_t marks[DAK_SYSTEM_LAYER_COUNT]){
 const dak_system_layer_descriptor *p;uint16_t d;
 if(!id||id>DAK_SYSTEM_LAYER_COUNT)return 0;
 if(marks[id-1u]==1u)return 0;if(marks[id-1u]==2u)return 1;
 marks[id-1u]=1u;p=&layers[id-1u];
 for(d=1;d<=DAK_SYSTEM_LAYER_COUNT;++d)if((p->dependencies&B(d))&&!visit(d,marks))return 0;
 marks[id-1u]=2u;return 1;
}
const dak_system_layer_descriptor *dak_system_layer_catalog(size_t *n){if(n)*n=DAK_SYSTEM_LAYER_COUNT;return layers;}
const dak_system_layer_descriptor *dak_system_layer_find(uint16_t id){return id&&id<=DAK_SYSTEM_LAYER_COUNT?&layers[id-1u]:NULL;}
const char *dak_system_maturity_name(uint8_t m){static const char *const n[]={"specified","policy-implemented","host-tested","build-integrated","boot-tested","hardware-qualified","release-verified"};return m<7u?n[m]:"unknown";}
const char *dak_system_layer_result_name(dak_system_layer_result r){switch(r){
case DAK_SYSTEM_LAYER_OK:return "ok";case DAK_SYSTEM_LAYER_INVALID_ARGUMENT:return "invalid-argument";case DAK_SYSTEM_LAYER_NOT_FOUND:return "not-found";case DAK_SYSTEM_LAYER_INVALID_CATALOG:return "invalid-catalog";case DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY:return "dependency-not-ready";case DAK_SYSTEM_LAYER_CAPABILITY_DENIED:return "capability-denied";case DAK_SYSTEM_LAYER_MATURITY_TOO_LOW:return "maturity-too-low";case DAK_SYSTEM_LAYER_INVALID_PROMOTION:return "invalid-promotion";case DAK_SYSTEM_LAYER_EVIDENCE_MISSING:return "evidence-missing";default:return "unknown";}}
dak_system_layer_result dak_system_layer_validate_catalog(void){
 uint8_t marks[DAK_SYSTEM_LAYER_COUNT]={0};size_t i;
 for(i=0;i<DAK_SYSTEM_LAYER_COUNT;++i){const dak_system_layer_descriptor *p=&layers[i];
 if(p->id!=i+1u||p->pillar<1u||p->pillar>6u||p->maturity>6u||!p->key||!p->key[0]||!p->name||!p->name[0]||!p->owner||!p->owner[0]||!p->scope||!p->scope[0]||!p->limitation||!p->limitation[0]||!p->required_capabilities||(p->dependencies&~DAK_SYSTEM_LAYER_ALL_MASK)||(p->dependencies&B(p->id)))return DAK_SYSTEM_LAYER_INVALID_CATALOG;}
 for(i=1;i<=DAK_SYSTEM_LAYER_COUNT;++i)if(!visit((uint16_t)i,marks))return DAK_SYSTEM_LAYER_INVALID_CATALOG;
 return DAK_SYSTEM_LAYER_OK;
}
dak_system_layer_result dak_system_layer_dependencies_ready(uint16_t id,const uint8_t *m,size_t count,uint8_t minimum,uint32_t *missing){
 const dak_system_layer_descriptor *p=dak_system_layer_find(id);uint32_t absent=0;uint16_t d;size_t i;
 if(!p)return DAK_SYSTEM_LAYER_NOT_FOUND;if(!m||!missing||count!=DAK_SYSTEM_LAYER_COUNT||minimum>6u)return DAK_SYSTEM_LAYER_INVALID_ARGUMENT;
 for(i=0;i<count;++i)if(m[i]>6u)return DAK_SYSTEM_LAYER_INVALID_ARGUMENT;
 for(d=1;d<=DAK_SYSTEM_LAYER_COUNT;++d)if((p->dependencies&B(d))&&m[d-1u]<minimum)absent|=B(d);
 *missing=absent;return absent?DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY:DAK_SYSTEM_LAYER_OK;
}
dak_system_layer_result dak_system_layer_authorize(uint16_t id,uint8_t observed,uint8_t required,uint8_t dep_min,const uint8_t *m,size_t count,uint64_t caps,dak_system_layer_authorization *out){
 const dak_system_layer_descriptor *p=dak_system_layer_find(id);dak_system_layer_result s;
 if(!p)return DAK_SYSTEM_LAYER_NOT_FOUND;if(!out||observed>6u||required>6u)return DAK_SYSTEM_LAYER_INVALID_ARGUMENT;
 out->missing_dependencies = 0u;
 out->missing_capabilities = 0u;
 out->observed_maturity = observed;
 out->required_maturity = required;
 out->authorized = 0u;
 out->reserved = 0u;
 if(observed<required)return DAK_SYSTEM_LAYER_MATURITY_TOO_LOW;
 s=dak_system_layer_dependencies_ready(id,m,count,dep_min,&out->missing_dependencies);if(s!=DAK_SYSTEM_LAYER_OK)return s;
 out->missing_capabilities=p->required_capabilities&~caps;if(out->missing_capabilities)return DAK_SYSTEM_LAYER_CAPABILITY_DENIED;
 out->authorized=1u;return DAK_SYSTEM_LAYER_OK;
}
dak_system_layer_result dak_system_layer_check_promotion(uint16_t id,uint8_t current,uint8_t target,uint32_t evidence){
 uint32_t required=0;if(!dak_system_layer_find(id))return DAK_SYSTEM_LAYER_NOT_FOUND;
 if(current>6u||target>6u)return DAK_SYSTEM_LAYER_INVALID_ARGUMENT;if(target!=(uint8_t)(current+1u))return DAK_SYSTEM_LAYER_INVALID_PROMOTION;
 switch(target){case 1:required=DAK_EVIDENCE_SOURCE_PRESENT|DAK_EVIDENCE_POLICY_TESTS_PASS;break;case 2:required=DAK_EVIDENCE_HOST_TESTS_PASS;break;case 3:required=DAK_EVIDENCE_BUILD_TARGET_LINKED;break;case 4:required=DAK_EVIDENCE_QEMU_BOOT_PASS;break;case 5:required=DAK_EVIDENCE_HARDWARE_REPORT;break;case 6:required=DAK_EVIDENCE_REPRODUCIBLE_BUILD|DAK_EVIDENCE_RECOVERY_TESTS_PASS|DAK_EVIDENCE_SIGNATURE_VERIFIED;break;default:return DAK_SYSTEM_LAYER_INVALID_PROMOTION;}
 return (evidence&required)==required?DAK_SYSTEM_LAYER_OK:DAK_SYSTEM_LAYER_EVIDENCE_MISSING;
}
