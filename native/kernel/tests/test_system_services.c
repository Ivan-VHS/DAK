#ifdef NDEBUG
#undef NDEBUG
#endif
#include "system_services.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static duck_device_record make_device(const char *id,duck_device_bus bus,const char *driver,const char *parent){
 duck_device_record r;memset(&r,0,sizeof(r));
 (void)snprintf(r.instance_id,sizeof(r.instance_id),"%s",id);
 (void)snprintf(r.friendly_name,sizeof(r.friendly_name),"%s","native test device");
 (void)snprintf(r.hardware_id,sizeof(r.hardware_id),"%s","TEST\\VEN_1234");
 (void)snprintf(r.driver_id,sizeof(r.driver_id),"%s",driver);
 (void)snprintf(r.parent_id,sizeof(r.parent_id),"%s",parent);
 r.bus=bus;r.state=DUCK_DEVICE_ENUMERATED;return r;
}
static DuckNativeServiceRequest request_for(uint32_t id,DuckNativeServiceAction action,uint64_t caps){
 DuckNativeServiceRequest q;memset(&q,0,sizeof(q));q.abi_version=DUCK_NATIVE_SERVICE_ABI_VERSION;
 q.service_id=id;q.principal_id=1u;q.principal_generation=1u;q.action=(uint32_t)action;q.capabilities=caps;return q;
}
static DuckNativeServiceStatus test_provider(void *ctx,const DuckNativeServiceDescriptor *d,const DuckNativeServiceRequest *q,DuckNativeServiceResponse *r){
 uint32_t *calls=(uint32_t *)ctx;assert(d!=NULL);assert(q!=NULL);++*calls;r->value0=d->id;r->value1=q->argument0;return DUCK_NATIVE_STATUS_OK;
}
static void test_catalog(void){
 size_t id;assert(duck_native_service_catalog_valid());assert(duck_native_service_count()==563u);
 assert(duck_native_service_implemented_count()==43u);
 assert(strcmp(duck_native_service_lookup(1u)->name,"boot-argument-lint")==0);
 assert(strcmp(duck_native_service_lookup(563u)->name,"host-compatibility-report")==0);
 assert(duck_native_service_lookup(0u)==NULL);assert(duck_native_service_lookup(564u)==NULL);
 for(id=1u;id<=563u;++id){const DuckNativeServiceDescriptor *d=duck_native_service_lookup((uint32_t)id);assert(d!=NULL);assert(d->id==(uint32_t)id);}
}
static void test_boot_queries(void){
 duck_boot_trace t;DuckNativeServiceContext c;DuckNativeServiceRequest q;DuckNativeServiceResponse r;duck_boot_event out[4];
 duck_boot_trace_init(&t);
 assert(duck_boot_trace_record(&t,"limine",DUCK_BOOT_STARTED,DUCK_BOOT_INFO,10u,"protocol probe")==DUCK_BOOT_OK);
 assert(duck_boot_trace_record(&t,"limine",DUCK_BOOT_COMPLETED,DUCK_BOOT_INFO,20u,"protocol ok")==DUCK_BOOT_OK);
 assert(duck_boot_trace_record(&t,"memory",DUCK_BOOT_STARTED,DUCK_BOOT_INFO,21u,"map")==DUCK_BOOT_OK);
 assert(duck_boot_trace_record(&t,"memory",DUCK_BOOT_FAILED,DUCK_BOOT_ERROR,22u,"test failure")==DUCK_BOOT_OK);
 memset(&c,0,sizeof(c));c.boot_trace=&t;
 q=request_for(2u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_BOOT));q.argument0=2u;
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value0==20u);assert(r.value1==DUCK_BOOT_COMPLETED);
 q.service_id=3u;assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value0==1u);assert(r.value1==1u);
 q.service_id=6u;assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value0==4u);assert(r.value1==4u);
 q.service_id=25u;q.output=out;q.output_capacity=sizeof(out);
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.output_bytes==sizeof(out));assert(strcmp(out[3].stage,"memory")==0);
}
static void test_memory_device_and_health_queries(void){
 duck_boot_trace t;duck_device_registry d;duck_device_record pci,usb,listed[2];uint64_t bus[6];
 DuckNativeServiceContext c;DuckNativeServiceRequest q;DuckNativeServiceResponse r;
 duck_boot_trace_init(&t);assert(duck_boot_trace_record(&t,"kernel",DUCK_BOOT_STARTED,DUCK_BOOT_INFO,1u,"started")==DUCK_BOOT_OK);
 duck_device_registry_init(&d);pci=make_device("pci0",DUCK_DEVICE_BUS_PCI,"pci","");usb=make_device("usb0",DUCK_DEVICE_BUS_USB,"usb","pci0");
 pci.pci_vendor_id=0x1234u;pci.pci_device_id=0x5678u;pci.pci_class_code=0x03u;pci.pci_subclass=0x00u;pci.pci_bars[0]=0x80000008u;pci.pci_bars[1]=0x0000c001u;
 assert(duck_device_registry_add(&d,&pci,0u)==DUCK_DEVICE_OK);assert(duck_device_registry_add(&d,&usb,1u)==DUCK_DEVICE_OK);
 memset(&c,0,sizeof(c));c.boot_trace=&t;c.devices=&d;c.memory_total_bytes=UINT64_C(8589934592);
 c.memory_available_bytes=UINT64_C(2147483648);c.memory_available_valid=1u;c.cpu_online_count=1u;c.framebuffer_state_known=1u;c.framebuffer_present=1u;c.kernel_ready=1u;c.device_enumeration_complete=1u;c.device_pci_scan_complete=1u;c.device_usb_scan_complete=1u;c.device_acpi_scan_complete=1u;
 q=request_for(75u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_MEMORY));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value0==c.memory_total_bytes);assert(r.value1==c.memory_available_bytes);
 q=request_for(180u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DEVICE));q.output=listed;q.output_capacity=sizeof(listed);
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value0==1u);assert(r.output_bytes==sizeof(duck_device_record));
 assert(listed[0].pci_vendor_id==0x1234u&&listed[0].pci_device_id==0x5678u);
 q=request_for(179u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DEVICE));q.output=listed;q.output_capacity=sizeof(listed);
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==1u);
 q=request_for(181u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DEVICE));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==2u&&r.value1==1u&&r.value2==1u);
 q=request_for(203u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DEVICE));q.output=listed;q.output_capacity=sizeof(listed);
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==1u&&listed[0].pci_class_code==0x03u);
 q.service_id=182u;q.output=bus;q.output_capacity=sizeof(bus);assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(bus[1]==1u&&bus[2]==1u);
 q=request_for(184u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DEVICE));assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value1==2u);
 q=request_for(283u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_DIAGNOSTICS));assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.value0==0u&&r.value1==2u&&r.value2==1u);
}
static void test_native_network_packet_inspection(void){
 uint8_t frame[42]={0};
 DuckNativeServiceContext context;
 DuckNativeServiceRequest request;
 DuckNativeServiceResponse response;
 frame[12]=0x08u;frame[13]=0x00u;
 frame[14]=0x45u;
 frame[16]=0x00u;frame[17]=28u;
 frame[22]=64u;frame[23]=17u;
 frame[26]=192u;frame[27]=0u;frame[28]=2u;frame[29]=1u;
 frame[30]=198u;frame[31]=51u;frame[32]=100u;frame[33]=2u;
 const uint16_t checksum=dak_net_checksum(frame+14u,20u);
 frame[24]=(uint8_t)(checksum>>8u);frame[25]=(uint8_t)checksum;
 frame[34]=0x1fu;frame[35]=0x90u;
 frame[36]=0x00u;frame[37]=0x35u;
 frame[38]=0x00u;frame[39]=0x08u;
 memset(&context,0,sizeof(context));
 request=request_for(162u,DUCK_NATIVE_ACTION_QUERY,
     DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_NETWORK));
 request.input=frame;request.input_size=sizeof(frame);
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_OK);
 assert(response.value0==UINT32_C(0xc0000201));
 assert(response.value1==UINT32_C(0xc6336402));
 assert(response.value2==(((uint64_t)17u<<32u)|((uint64_t)8080u<<16u)|53u));
 frame[24]^=0x01u;
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_INVALID_ARGUMENT);
}
static void test_initramfs_archive_queries(void){
 static uint8_t archive[512];
 static const char payload[]="abc";
 static const char filename[]="boot.txt";
 uint64_t used=0u,entry_count=0u;
 const uint32_t fields[13]={1u,0100644u,0u,0u,1u,0u,3u,0u,0u,0u,0u,(uint32_t)sizeof(filename),0u};
 static const char digits[]="0123456789abcdef";
 DuckNativeServiceContext context;
 DuckNativeServiceRequest request;
 DuckNativeServiceResponse response;
 duck_initramfs_entry_info output[2];
 for(size_t record=0u;record<2u;++record){
  const char *name=record==0u?filename:"TRAILER!!!";
  const size_t name_size=record==0u?sizeof(filename):sizeof("TRAILER!!!");
  uint32_t f[13];
  for(size_t j=0u;j<13u;++j)f[j]=record==0u?fields[j]:(j==11u?(uint32_t)name_size:0u);
  memcpy(archive+used,"070701",6u);used+=6u;
  for(size_t j=0u;j<13u;++j){
   for(int shift=28;shift>=0;shift-=4)archive[used++]=(uint8_t)digits[(f[j]>>(unsigned)shift)&15u];
  }
  memcpy(archive+used,name,name_size);used+=name_size;
  while((used&3u)!=0u)archive[used++]=0u;
  if(record==0u){memcpy(archive+used,payload,3u);used+=3u;while((used&3u)!=0u)archive[used++]=0u;}
 }
 assert(initramfs_validate(archive,used,&entry_count)&&entry_count==1u);
 memset(&context,0,sizeof(context));
 context.initramfs_validated=1u;context.initramfs_archive=archive;context.initramfs_archive_size=used;
 request=request_for(461u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_BACKUP));
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_OK);
 assert(response.value0==1u&&response.value1==used);
 request=request_for(468u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_BACKUP));
 request.output=output;request.output_capacity=sizeof(output);
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_OK);
 assert(response.value0==1u&&response.value1==1u&&response.value2==1u);
 assert(strcmp(output[0].name,"boot.txt")==0&&output[0].file_size==3u);
 assert(output[0].data_offset<used&&output[0].mode==0100644u);
}
static void test_service_registry_queries(void){
 duck_service_registry services;
 DuckNativeServiceContext context;
 DuckNativeServiceRequest request;
 DuckNativeServiceResponse response;
 duck_service_record output[4];
 duck_service_registry_init(&services);
 assert(duck_service_register(&services,1u,"memory",DUCK_SERVICE_READY,1u));
 assert(duck_service_register(&services,2u,"network",DUCK_SERVICE_DEGRADED,2u));
 memset(&context,0,sizeof(context));context.service_registry=&services;
 request=request_for(246u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_SERVICES));
 request.output=output;request.output_capacity=sizeof(output);
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_OK);
 assert(response.value0==2u&&response.value1==2u&&response.value2==1u);
 assert(output[0].id==1u&&output[1].id==2u);
 request=request_for(247u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_SERVICES));
 request.argument0=2u;
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_OK);
 assert(response.value0==DUCK_SERVICE_DEGRADED);
 request=request_for(254u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_SERVICES));
 assert(duck_native_service_call(&context,&request,&response)==DUCK_NATIVE_STATUS_OK);
 assert(response.value0==1u&&response.value1==1u&&response.value2==0u);
}
static void test_process_memory_heap_vfs_and_security_providers(void){
 DuckNativeServiceContext c;
 DuckNativeServiceRequest q;
 DuckNativeServiceResponse r;
 memset(&c,0,sizeof(c));
 DuckNativeProcessSnapshot processes[2];
 memset(processes,0,sizeof(processes));
 processes[0].id=2u;processes[0].parent_id=1u;processes[0].state=DUCKOS_PROCESS_RUNNING;
 processes[1].id=3u;processes[1].parent_id=2u;processes[1].state=DUCKOS_PROCESS_READY;
 c.process_table_ready=1u;c.process_count=4u;c.process_current_id=2u;
 c.process_ready_count=2u;c.process_running_count=1u;c.process_blocked_count=1u;c.process_zombie_count=0u;
 c.process_snapshot=processes;c.process_snapshot_count=2u;
 c.memory_total_pages=10u;c.memory_free_pages=7u;c.memory_used_pages=3u;
 c.heap_ready=1u;c.heap_allocations=3u;c.heap_allocated_bytes=700u;c.heap_peak_allocated_bytes=1024u;
 c.vfs_ready=1u;c.vfs_node_count=3u;c.vfs_descriptor_count=2u;
 c.vfs_used_bytes=17u;c.vfs_capacity_bytes=65536u;c.vfs_empty_files=1u;
 c.security_ready=1u;c.security_event_count=5u;
 q=request_for(38u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_PROCESS));
 DuckNativeProcessSnapshot output[2];q.output=output;q.output_capacity=sizeof(output);
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);
 assert(r.value0==2u&&r.value1==2u&&r.value2==2u);
 assert(output[0].parent_id==1u&&output[1].id==3u);
 q=request_for(39u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_PROCESS));q.argument0=3u;
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);
 assert(r.value0==DUCKOS_PROCESS_READY&&r.value2==2u);
 q=request_for(39u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_PROCESS));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==2u);
 q=request_for(58u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_PROCESS));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==2u&&r.value1==1u&&r.value2==1u);
 q=request_for(77u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_MEMORY));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==10u&&r.value1==7u&&r.value2==3u);
 q=request_for(82u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_MEMORY));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==3u&&r.value1==700u&&r.value2==1024u);
 q=request_for(85u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_MEMORY));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value2==7000u);
 q=request_for(110u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_STORAGE));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==3u&&r.value1==29u);
 q=request_for(132u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_STORAGE));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==2u);
 q=request_for(136u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_STORAGE));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==1u);
 q=request_for(227u,DUCK_NATIVE_ACTION_QUERY,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_SECURITY));
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK&&r.value0==5u&&r.value1==128u);
}
static void test_permissions_and_provider_boundary(void){
 DuckNativeServiceContext c;DuckNativeServiceRequest q;DuckNativeServiceResponse r;uint32_t calls=0u;
 memset(&c,0,sizeof(c));q=request_for(2u,DUCK_NATIVE_ACTION_QUERY,0u);assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_ACCESS_DENIED);
 q=request_for(564u,DUCK_NATIVE_ACTION_INSPECT,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_BOOT));assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_NOT_FOUND);
 q=request_for(304u,DUCK_NATIVE_ACTION_PREPARE,DUCK_NATIVE_CAP_MANAGE(DUCK_NATIVE_GROUP_DIAGNOSTICS));assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_DRY_RUN_REQUIRED);
 q.flags=DUCK_NATIVE_REQUEST_DRY_RUN;assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_PLAN_READY);
 q.action=DUCK_NATIVE_ACTION_APPLY;q.flags=DUCK_NATIVE_REQUEST_OPERATOR_CONSENT;assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_PROVIDER_UNAVAILABLE);
 q=request_for(1u,DUCK_NATIVE_ACTION_INSPECT,DUCK_NATIVE_CAP_OBSERVE(DUCK_NATIVE_GROUP_BOOT));assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(r.native_handler_present==0u);
 c.provider_dispatch=test_provider;c.provider_context=&calls;q.action=DUCK_NATIVE_ACTION_QUERY;
 assert(duck_native_service_call(&c,&q,&r)==DUCK_NATIVE_STATUS_OK);assert(calls==1u&&r.value0==1u);
}
int main(void){test_catalog();test_boot_queries();test_memory_device_and_health_queries();test_process_memory_heap_vfs_and_security_providers();test_permissions_and_provider_boundary();test_native_network_packet_inspection();test_initramfs_archive_queries();test_service_registry_queries();puts("Duck native system service tests passed.");return 0;}
