#include "system_services.h"
#include <stdint.h>

static const DuckNativeServiceDescriptor catalog[] = {
#include "system_services_catalog.inc"
};
static const uint32_t builtin_ids[] = {
 2u,3u,6u,11u,12u,24u,25u,33u,
 38u,39u,58u,75u,82u,85u,
 110u,111u,132u,136u,
 177u,178u,180u,182u,184u,190u,202u,227u,246u,247u,254u,
 162u,179u,181u,203u,281u,283u,284u,289u,296u,311u,314u,461u,468u
};
static void response_clear(DuckNativeServiceResponse *r) {
 r->status=DUCK_NATIVE_STATUS_INVALID_ARGUMENT;r->service_id=0u;r->effect=0u;
 r->native_handler_present=0u;r->value0=0u;r->value1=0u;r->value2=0u;r->output_bytes=0u;
}
size_t duck_native_service_count(void){return sizeof(catalog)/sizeof(catalog[0]);}
const DuckNativeServiceDescriptor *duck_native_service_lookup(uint32_t id){
 if(id==0u||id>duck_native_service_count()||catalog[id-1u].id!=id)return NULL;
 return &catalog[id-1u];
}
size_t duck_native_service_implemented_count(void){return sizeof(builtin_ids)/sizeof(builtin_ids[0]);}
int duck_native_service_is_implemented(uint32_t id){
 size_t i;for(i=0u;i<duck_native_service_implemented_count();++i)if(builtin_ids[i]==id)return 1;
 return 0;
}
int duck_native_service_catalog_valid(void){
 size_t i;if(duck_native_service_count()!=DUCK_NATIVE_SERVICE_COUNT)return 0;
 for(i=0u;i<duck_native_service_count();++i){
  const DuckNativeServiceDescriptor *d=&catalog[i];
  if(d->id!=(uint32_t)(i+1u)||d->name==NULL||d->name[0]=='\\0'||
     d->group<DUCK_NATIVE_GROUP_BOOT||d->group>DUCK_NATIVE_GROUP_MAINTENANCE||
     d->effect<DUCK_NATIVE_EFFECT_READ_ONLY||d->effect>DUCK_NATIVE_EFFECT_POWER)return 0;
 }
 return 1;
}
static int boot_valid(const duck_boot_trace *t){
 size_t i,oldest;uint64_t seq=0u,time=0u;
 if(t==NULL||t->count>DUCK_BOOT_TRACE_CAPACITY||t->head>=DUCK_BOOT_TRACE_CAPACITY)return 0;
 oldest=(t->head+DUCK_BOOT_TRACE_CAPACITY-t->count)%DUCK_BOOT_TRACE_CAPACITY;
 for(i=0u;i<t->count;++i){
  const duck_boot_event *e=&t->events[(oldest+i)%DUCK_BOOT_TRACE_CAPACITY];
  if(e->sequence==0u||(i!=0u&&e->sequence<=seq)||(i!=0u&&e->timestamp<time))return 0;
  seq=e->sequence;time=e->timestamp;
 }
 return 1;
}
static const duck_boot_event *boot_by_seq(const duck_boot_trace *t,uint64_t seq){
 size_t i,oldest;if(!boot_valid(t)||seq==0u)return NULL;
 oldest=(t->head+DUCK_BOOT_TRACE_CAPACITY-t->count)%DUCK_BOOT_TRACE_CAPACITY;
 for(i=0u;i<t->count;++i){const duck_boot_event *e=&t->events[(oldest+i)%DUCK_BOOT_TRACE_CAPACITY];if(e->sequence==seq)return e;}
 return NULL;
}
static size_t devices_by_bus(const duck_device_registry *r,duck_device_bus bus){
 size_t i,n=0u;if(r==NULL||r->count>DUCK_DEVICE_MAX)return 0u;
 for(i=0u;i<r->count;++i)if(r->devices[i].state!=DUCK_DEVICE_REMOVED&&r->devices[i].bus==bus)++n;
 return n;
}
static DuckNativeServiceStatus copy_boot(const duck_boot_trace *t,const DuckNativeServiceRequest *q,DuckNativeServiceResponse *r){
 size_t cap,n;if(!boot_valid(t))return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
 if(t->count==0u)return DUCK_NATIVE_STATUS_OK;
 if(q->output==NULL||((uintptr_t)q->output%_Alignof(duck_boot_event))!=0u||q->output_capacity<sizeof(duck_boot_event))return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
 if(q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
 cap=q->output_capacity/sizeof(duck_boot_event);
 n=duck_boot_trace_copy(t,(duck_boot_event *)q->output,cap);
 r->output_bytes=n*sizeof(duck_boot_event);r->value0=n;r->value1=t->count;
 return DUCK_NATIVE_STATUS_OK;
}
static DuckNativeServiceStatus copy_devices(const duck_device_registry *d,duck_device_bus bus,const DuckNativeServiceRequest *q,DuckNativeServiceResponse *r){
 size_t i,n=0u,cap,out=0u;duck_device_record *records;
 if(d==NULL||d->count>DUCK_DEVICE_MAX)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
 n=devices_by_bus(d,bus);r->value0=n;if(n==0u)return DUCK_NATIVE_STATUS_OK;
 if(q->output==NULL||((uintptr_t)q->output%_Alignof(duck_device_record))!=0u||q->output_capacity<sizeof(duck_device_record))return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
 if(q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
 cap=q->output_capacity/sizeof(duck_device_record);if(cap<n)return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
 records=(duck_device_record *)q->output;
 for(i=0u;i<d->count;++i)if(d->devices[i].state!=DUCK_DEVICE_REMOVED&&d->devices[i].bus==bus)records[out++]=d->devices[i];
 r->output_bytes=out*sizeof(duck_device_record);return DUCK_NATIVE_STATUS_OK;
}
static DuckNativeServiceStatus bus_counts(const duck_device_registry *d,const DuckNativeServiceRequest *q,DuckNativeServiceResponse *r){
 static const duck_device_bus buses[]={DUCK_DEVICE_BUS_UNKNOWN,DUCK_DEVICE_BUS_PCI,DUCK_DEVICE_BUS_USB,DUCK_DEVICE_BUS_ACPI,DUCK_DEVICE_BUS_VIRTIO,DUCK_DEVICE_BUS_PLATFORM};
 uint64_t *out;size_t i,bytes=sizeof(uint64_t)*6u;
 if(d==NULL||d->count>DUCK_DEVICE_MAX)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
 if(q->output==NULL||((uintptr_t)q->output%_Alignof(uint64_t))!=0u||q->output_capacity<bytes)return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
 if(q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
 out=(uint64_t *)q->output;for(i=0u;i<6u;++i)out[i]=(uint64_t)devices_by_bus(d,buses[i]);
 r->output_bytes=bytes;r->value0=out[1];r->value1=out[2];r->value2=out[3];return DUCK_NATIVE_STATUS_OK;
}
static DuckNativeServiceStatus boot_profile(const duck_boot_trace *t,DuckNativeServiceResponse *r){
 size_t oldest;if(!boot_valid(t)||t->count==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
 oldest=(t->head+DUCK_BOOT_TRACE_CAPACITY-t->count)%DUCK_BOOT_TRACE_CAPACITY;
 r->value0=t->events[oldest].timestamp;
 r->value1=t->events[(t->head+DUCK_BOOT_TRACE_CAPACITY-1u)%DUCK_BOOT_TRACE_CAPACITY].timestamp;
 r->value2=t->count;return DUCK_NATIVE_STATUS_OK;
}
static DuckNativeServiceStatus query_native(const DuckNativeServiceContext *c,const DuckNativeServiceRequest *q,DuckNativeServiceResponse *r){
 const duck_boot_trace *t=c->boot_trace;const duck_device_registry *d=c->devices;
 size_t i,bound=0u;
 switch(q->service_id){
 case 2u:{const duck_boot_event *e=boot_by_seq(t,q->argument0);if(e==NULL)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;r->value0=e->timestamp;r->value1=(uint64_t)e->state;r->value2=(uint64_t)e->level;return DUCK_NATIVE_STATUS_OK;}
 case 3u:case 24u:
  if(!boot_valid(t))return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=duck_boot_trace_failed_count(t);r->value1=t->fatal_seen;r->value2=t->dropped_events;return DUCK_NATIVE_STATUS_OK;
 case 6u:
  if(!boot_valid(t))return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=t->count;r->value1=t->next_sequence==0u?0u:t->next_sequence-1u;r->value2=t->dropped_events;return DUCK_NATIVE_STATUS_OK;
 case 11u:case 12u:
  if(c->initramfs_validated==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->initramfs_entries;r->value1=1u;return DUCK_NATIVE_STATUS_OK;
 case 25u:case 289u:return copy_boot(t,q,r);
 case 33u:case 284u:return boot_profile(t,r);
 case 38u:
  if(c->process_table_ready==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  if(c->process_snapshot_count!=0u&&c->process_snapshot==NULL)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value1=c->process_count;r->value2=c->process_ready_count;
  if(q->output==NULL||q->output_capacity==0u){
   r->value0=c->process_snapshot_count;
   return DUCK_NATIVE_STATUS_OK;
  }
  if(((uintptr_t)q->output%_Alignof(DuckNativeProcessSnapshot))!=0u||
     q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)
   return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
  {
   const size_t capacity=q->output_capacity/sizeof(DuckNativeProcessSnapshot);
   if(q->argument0>c->process_snapshot_count)return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
   size_t copied=0u;
   DuckNativeProcessSnapshot *output=(DuckNativeProcessSnapshot *)q->output;
   for(uint64_t index=q->argument0;
       index<c->process_snapshot_count&&copied<capacity;++index)
    output[copied++]=c->process_snapshot[index];
   r->value0=copied;
   r->value1=c->process_snapshot_count;
   r->value2=q->argument0+(uint64_t)copied;
   r->output_bytes=copied*sizeof(DuckNativeProcessSnapshot);
   return DUCK_NATIVE_STATUS_OK;
  }
 case 39u:
  if(c->process_table_ready==0u||c->process_snapshot==NULL)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   const uint64_t process_id=q->argument0!=0u?q->argument0:c->process_current_id;
   for(size_t index=0u;index<c->process_snapshot_count;++index){
    const DuckNativeProcessSnapshot *process=&c->process_snapshot[index];
    if(process->id!=process_id)continue;
    r->value0=process->state;
    r->value1=(uint64_t)process->exit_code;
    r->value2=process->parent_id;
    return DUCK_NATIVE_STATUS_OK;
   }
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  }
 case 58u:
  if(c->process_table_ready==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->process_ready_count;r->value1=c->process_running_count;
  r->value2=c->process_blocked_count;
  return DUCK_NATIVE_STATUS_OK;
 case 82u:
  if(c->heap_ready==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->heap_allocations;r->value1=c->heap_allocated_bytes;r->value2=c->heap_peak_allocated_bytes;
  return DUCK_NATIVE_STATUS_OK;
 case 85u:
  if(c->memory_total_pages==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->memory_total_pages;r->value1=c->memory_free_pages;
  r->value2=(c->memory_free_pages*UINT64_C(10000))/c->memory_total_pages;
  return DUCK_NATIVE_STATUS_OK;
 case 110u:case 111u:case 132u:case 136u:
  if(c->vfs_ready==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->vfs_node_count;r->value1=c->vfs_used_bytes;r->value2=c->vfs_capacity_bytes;
  if(q->service_id==136u)r->value0=c->vfs_empty_files;
  if(q->service_id==110u||q->service_id==111u)
   r->value1=c->vfs_node_count<32u?32u-c->vfs_node_count:0u;
  if(q->service_id==132u)r->value0=c->vfs_descriptor_count;
  return DUCK_NATIVE_STATUS_OK;
 case 227u:
  if(c->security_ready==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->security_event_count;r->value1=128u;
  r->value2=c->security_event_count<128u?128u-c->security_event_count:0u;
  return DUCK_NATIVE_STATUS_OK;
 case 246u:
  if(c->service_registry==NULL)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value1=c->service_registry->count;
  r->value2=duck_service_count_ready(c->service_registry);
  if(q->output==NULL||q->output_capacity==0u){r->value0=c->service_registry->count;return DUCK_NATIVE_STATUS_OK;}
  if(((uintptr_t)q->output%_Alignof(duck_service_record))!=0u||
     q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)
   return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
  {
   const size_t capacity=q->output_capacity/sizeof(duck_service_record);
   const size_t copied=capacity<c->service_registry->count?capacity:c->service_registry->count;
   duck_service_record *out=(duck_service_record *)q->output;
   for(size_t i=0u;i<copied;++i)out[i]=c->service_registry->records[i];
   r->value0=copied;r->output_bytes=copied*sizeof(duck_service_record);
   return DUCK_NATIVE_STATUS_OK;
  }
 case 247u:
  if(c->service_registry==NULL)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   const duck_service_record *record=duck_service_find(c->service_registry,(uint32_t)q->argument0);
   if(record==NULL)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
   r->value0=(uint64_t)record->state;
   r->value1=record->health_code;
   r->value2=record->heartbeat_tick;
   return DUCK_NATIVE_STATUS_OK;
  }
 case 254u:
  if(c->service_registry==NULL)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   uint64_t degraded=0u,failed=0u,starting=0u;
   for(size_t i=0u;i<c->service_registry->count;++i){
    const duck_service_state state=c->service_registry->records[i].state;
    if(state==DUCK_SERVICE_DEGRADED)++degraded;
    else if(state==DUCK_SERVICE_FAILED)++failed;
    else if(state==DUCK_SERVICE_STARTING)++starting;
   }
   r->value0=duck_service_count_ready(c->service_registry);
   r->value1=degraded;
   r->value2=failed+starting;
   return DUCK_NATIVE_STATUS_OK;
  }
 case 461u:
  if(c->initramfs_validated==0u||c->initramfs_archive==NULL)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   uint64_t entry_count=0u;
   if(!initramfs_validate(c->initramfs_archive,c->initramfs_archive_size,&entry_count))
    return DUCK_NATIVE_STATUS_PROVIDER_FAILURE;
   r->value0=entry_count;r->value1=c->initramfs_archive_size;r->value2=1u;
   return DUCK_NATIVE_STATUS_OK;
  }
 case 468u:
  if(c->initramfs_validated==0u||c->initramfs_archive==NULL)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   uint64_t entry_count=0u;
   size_t capacity, copied=0u;
   duck_initramfs_entry_info *output;
   if(!initramfs_validate(c->initramfs_archive,c->initramfs_archive_size,&entry_count))
    return DUCK_NATIVE_STATUS_PROVIDER_FAILURE;
   r->value1=entry_count;
   if(q->argument0>entry_count)return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
   if(q->argument0==entry_count)return DUCK_NATIVE_STATUS_OK;
   if(q->output==NULL||
      ((uintptr_t)q->output%_Alignof(duck_initramfs_entry_info))!=0u||
      q->output_capacity<sizeof(duck_initramfs_entry_info))
    return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
   capacity=q->output_capacity/sizeof(duck_initramfs_entry_info);
   if(q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)
    return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
   output=(duck_initramfs_entry_info *)q->output;
   for(uint64_t index=q->argument0;index<entry_count&&copied<capacity;++index){
    if(!initramfs_entry_at(c->initramfs_archive,c->initramfs_archive_size,index,&output[copied]))
     return DUCK_NATIVE_STATUS_PROVIDER_FAILURE;
    ++copied;
   }
   r->output_bytes=copied*sizeof(duck_initramfs_entry_info);
   r->value0=copied;
   r->value2=q->argument0+(uint64_t)copied;
   return DUCK_NATIVE_STATUS_OK;
  }
 case 162u:
  {
   dak_net_packet packet;
   dak_net_error error;
   if(q->input==NULL||q->input_size==0u||q->input_size>65536u)
    return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
   const dak_net_status net_status=dak_net_parse_ethernet_ipv4(
    q->input,q->input_size,&packet,&error);
   if(net_status!=DAK_NET_OK){
    r->value0=(uint64_t)net_status;
    r->value1=(uint64_t)error.offset;
    return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
   }
   r->value0=packet.source_ipv4;
   r->value1=packet.destination_ipv4;
   r->value2=((uint64_t)packet.protocol<<32u)|
             ((uint64_t)packet.source_port<<16u)|
             (uint64_t)packet.destination_port;
   return DUCK_NATIVE_STATUS_OK;
  }
 case 75u:
  if(c->memory_total_bytes==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->memory_total_bytes;r->value1=c->memory_available_valid?c->memory_available_bytes:0u;r->value2=c->memory_available_valid;return DUCK_NATIVE_STATUS_OK;
 case 177u:
  if(c->device_enumeration_complete==0u||d==NULL||d->count>DUCK_DEVICE_MAX)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=d->event_count;r->value1=d->next_event_sequence;return DUCK_NATIVE_STATUS_OK;
 case 178u:if(c->device_usb_scan_complete==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;return copy_devices(d,DUCK_DEVICE_BUS_USB,q,r);
 case 180u:if(c->device_pci_scan_complete==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;return copy_devices(d,DUCK_DEVICE_BUS_PCI,q,r);
 case 179u:
  if(c->device_pci_scan_complete==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  return copy_devices(d,DUCK_DEVICE_BUS_PCI,q,r);
 case 181u:
  if(c->device_pci_scan_complete==0u||d==NULL||d->count>DUCK_DEVICE_MAX)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   uint64_t bars=0u,io_bars=0u,mmio_bars=0u;
   for(size_t index=0u;index<d->count;++index){
    const duck_device_record *record=&d->devices[index];
    if(record->state==DUCK_DEVICE_REMOVED||record->bus!=DUCK_DEVICE_BUS_PCI)continue;
    for(size_t bar=0u;bar<6u;++bar){
     const uint32_t raw=record->pci_bars[bar];
     if(raw==0u)continue;
     ++bars;
     if((raw&1u)!=0u)++io_bars;else ++mmio_bars;
    }
   }
   r->value0=bars;r->value1=io_bars;r->value2=mmio_bars;
   return DUCK_NATIVE_STATUS_OK;
  }
 case 203u:
  if(c->device_pci_scan_complete==0u||d==NULL||d->count>DUCK_DEVICE_MAX)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  {
   size_t count=0u,capacity=0u,copied=0u;
   duck_device_record *output;
   for(size_t index=0u;index<d->count;++index)
    if(d->devices[index].state!=DUCK_DEVICE_REMOVED&&
       d->devices[index].bus==DUCK_DEVICE_BUS_PCI&&
       d->devices[index].pci_class_code==0x03u)++count;
   r->value0=count;
   if(count==0u)return DUCK_NATIVE_STATUS_OK;
   if(q->output==NULL||((uintptr_t)q->output%_Alignof(duck_device_record))!=0u||
      q->output_capacity<sizeof(duck_device_record))
    return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
   if(q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES)
    return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;
   capacity=q->output_capacity/sizeof(duck_device_record);
   if(capacity<count)return DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL;
   output=(duck_device_record *)q->output;
   for(size_t index=0u;index<d->count;++index){
    const duck_device_record *record=&d->devices[index];
    if(record->state==DUCK_DEVICE_REMOVED||record->bus!=DUCK_DEVICE_BUS_PCI||
       record->pci_class_code!=0x03u)continue;
    output[copied++]=*record;
   }
   r->output_bytes=copied*sizeof(duck_device_record);
   return DUCK_NATIVE_STATUS_OK;
  }

 case 182u:if(c->device_pci_scan_complete==0u||c->device_usb_scan_complete==0u||c->device_acpi_scan_complete==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;return bus_counts(d,q,r);
 case 184u:
  if(c->device_pci_scan_complete==0u||d==NULL||d->count>DUCK_DEVICE_MAX)
   return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  for(i=0u;i<d->count;++i)
   if(d->devices[i].state!=DUCK_DEVICE_REMOVED&&d->devices[i].bus==DUCK_DEVICE_BUS_PCI&&d->devices[i].driver_id[0]!='\\0')++bound;
  r->value0=c->pci_discovered_count;r->value1=bound;
  r->value2=c->pci_unbound_count+c->pci_failed_count;
  return DUCK_NATIVE_STATUS_OK;
 case 190u:
  if(c->acpi_rsdp_valid==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->acpi_processor_count;
  r->value1=c->acpi_ioapic_count;
  r->value2=(c->acpi_mcfg_allocation_count<<32u)|c->acpi_interrupt_override_count;
  return DUCK_NATIVE_STATUS_OK;
 case 202u:
  if(c->framebuffer_state_known==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->framebuffer_present;r->value1=c->framebuffer_present?1u:0u;return DUCK_NATIVE_STATUS_OK;
 case 281u:
  if(c->memory_total_bytes==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->memory_total_bytes;r->value1=c->memory_available_valid?c->memory_available_bytes:0u;r->value2=c->cpu_online_count;return DUCK_NATIVE_STATUS_OK;
 case 283u:
  if(!boot_valid(t))return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=duck_boot_trace_failed_count(t);r->value1=d!=NULL&&d->count<=DUCK_DEVICE_MAX?d->count:0u;r->value2=c->kernel_ready;return DUCK_NATIVE_STATUS_OK;
 case 296u:
  if(c->cpu_online_count==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->cpu_online_count;r->value1=c->cpu_topology_complete;return DUCK_NATIVE_STATUS_OK;
 case 311u:
  if(c->uptime_ticks_valid==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=c->logical_uptime_ticks;return DUCK_NATIVE_STATUS_OK;
 case 314u:
  if(!boot_valid(t)||c->memory_total_bytes==0u)return DUCK_NATIVE_STATUS_DATA_UNAVAILABLE;
  r->value0=duck_boot_trace_failed_count(t);r->value1=c->memory_total_bytes;r->value2=c->kernel_ready;return DUCK_NATIVE_STATUS_OK;
 default:return DUCK_NATIVE_STATUS_PROVIDER_UNAVAILABLE;
 }
}
DuckNativeServiceStatus duck_native_service_call(const DuckNativeServiceContext *c,const DuckNativeServiceRequest *q,DuckNativeServiceResponse *r){
 const DuckNativeServiceDescriptor *d;uint64_t cap;DuckNativeServiceStatus status;
 if(r==NULL)return DUCK_NATIVE_STATUS_INVALID_ARGUMENT;response_clear(r);
 if(c==NULL||q==NULL)return r->status;
 if(q->abi_version!=DUCK_NATIVE_SERVICE_ABI_VERSION){r->status=DUCK_NATIVE_STATUS_UNSUPPORTED_ABI;return r->status;}
 if(q->principal_id==0u||q->principal_generation==0u||(q->flags&~(uint32_t)DUCK_NATIVE_REQUEST_KNOWN_FLAGS)!=0u||q->output_capacity>DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES){r->status=DUCK_NATIVE_STATUS_INVALID_ARGUMENT;return r->status;}
 d=duck_native_service_lookup(q->service_id);if(d==NULL){r->status=DUCK_NATIVE_STATUS_NOT_FOUND;return r->status;}
 r->service_id=d->id;r->effect=(uint32_t)d->effect;r->native_handler_present=(uint32_t)duck_native_service_is_implemented(d->id);
 if(q->action==DUCK_NATIVE_ACTION_INSPECT||q->action==DUCK_NATIVE_ACTION_QUERY)cap=DUCK_NATIVE_CAP_OBSERVE(d->group);
 else if(q->action==DUCK_NATIVE_ACTION_PREPARE||q->action==DUCK_NATIVE_ACTION_APPLY)cap=DUCK_NATIVE_CAP_MANAGE(d->group);
 else {r->status=DUCK_NATIVE_STATUS_INVALID_ARGUMENT;return r->status;}
 if((q->capabilities&cap)!=cap){r->status=DUCK_NATIVE_STATUS_ACCESS_DENIED;return r->status;}
 if(q->action==DUCK_NATIVE_ACTION_INSPECT){r->value0=(uint64_t)d->group;r->value1=(uint64_t)d->effect;r->value2=r->native_handler_present;r->status=DUCK_NATIVE_STATUS_OK;return r->status;}
 if(q->action==DUCK_NATIVE_ACTION_PREPARE){
  if(d->effect==DUCK_NATIVE_EFFECT_READ_ONLY){r->status=DUCK_NATIVE_STATUS_READ_ONLY;return r->status;}
  if((q->flags&DUCK_NATIVE_REQUEST_DRY_RUN)==0u){r->status=DUCK_NATIVE_STATUS_DRY_RUN_REQUIRED;return r->status;}
  r->value0=d->id;r->value1=(uint64_t)d->effect;r->status=DUCK_NATIVE_STATUS_PLAN_READY;return r->status;
 }
 if(q->action==DUCK_NATIVE_ACTION_APPLY){
  if(d->effect==DUCK_NATIVE_EFFECT_READ_ONLY){r->status=DUCK_NATIVE_STATUS_READ_ONLY;return r->status;}
  if((q->flags&DUCK_NATIVE_REQUEST_DRY_RUN)!=0u){r->status=DUCK_NATIVE_STATUS_INVALID_ARGUMENT;return r->status;}
  if((q->flags&DUCK_NATIVE_REQUEST_OPERATOR_CONSENT)==0u){r->status=DUCK_NATIVE_STATUS_CONSENT_REQUIRED;return r->status;}
  if((d->effect==DUCK_NATIVE_EFFECT_PRIVILEGED||d->effect==DUCK_NATIVE_EFFECT_DEVICE||d->effect==DUCK_NATIVE_EFFECT_POWER)&&
     (((q->flags&DUCK_NATIVE_REQUEST_ELEVATED_CONSENT)==0u)||(q->capabilities&DUCK_NATIVE_CAP_ADMIN)==0u)){r->status=DUCK_NATIVE_STATUS_ELEVATION_REQUIRED;return r->status;}
  if(c->provider_dispatch==NULL){r->status=DUCK_NATIVE_STATUS_PROVIDER_UNAVAILABLE;return r->status;}
  status=c->provider_dispatch(c->provider_context,d,q,r);r->status=status;return status;
 }
 status=query_native(c,q,r);
 if(status==DUCK_NATIVE_STATUS_PROVIDER_UNAVAILABLE&&c->provider_dispatch!=NULL)status=c->provider_dispatch(c->provider_context,d,q,r);
 r->status=status;return status;
}
const char *duck_native_service_status_name(DuckNativeServiceStatus s){
 switch(s){
 case DUCK_NATIVE_STATUS_OK:return "ok";case DUCK_NATIVE_STATUS_PLAN_READY:return "plan_ready";
 case DUCK_NATIVE_STATUS_INVALID_ARGUMENT:return "invalid_argument";case DUCK_NATIVE_STATUS_UNSUPPORTED_ABI:return "unsupported_abi";
 case DUCK_NATIVE_STATUS_NOT_FOUND:return "not_found";case DUCK_NATIVE_STATUS_ACCESS_DENIED:return "access_denied";
 case DUCK_NATIVE_STATUS_PROVIDER_UNAVAILABLE:return "provider_unavailable";case DUCK_NATIVE_STATUS_READ_ONLY:return "read_only";
 case DUCK_NATIVE_STATUS_DRY_RUN_REQUIRED:return "dry_run_required";case DUCK_NATIVE_STATUS_CONSENT_REQUIRED:return "consent_required";
 case DUCK_NATIVE_STATUS_ELEVATION_REQUIRED:return "elevation_required";case DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL:return "buffer_too_small";
 case DUCK_NATIVE_STATUS_DATA_UNAVAILABLE:return "data_unavailable";case DUCK_NATIVE_STATUS_PROVIDER_FAILURE:return "provider_failure";
 }
 return "unknown";
}
