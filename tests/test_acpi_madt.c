#include "acpi_madt.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct madt_fixture {
    uint8_t rsdp[36];
    uint8_t xsdt[44];
    uint8_t madt[90];
} madt_fixture;

static void put_le32(uint8_t *p, uint32_t value) {
    p[0]=(uint8_t)value; p[1]=(uint8_t)(value>>8u);
    p[2]=(uint8_t)(value>>16u); p[3]=(uint8_t)(value>>24u);
}
static void put_le64(uint8_t *p, uint64_t value) {
    put_le32(p,(uint32_t)value); put_le32(p+4u,(uint32_t)(value>>32u));
}
static void put_checksum(uint8_t *p,size_t length,size_t offset) {
    uint8_t sum=0u; p[offset]=0u;
    for(size_t i=0u;i<length;++i) sum=(uint8_t)(sum+p[i]);
    p[offset]=(uint8_t)(0u-sum);
}
static const uint8_t *map_table(void *context,uint64_t physical,size_t length) {
    madt_fixture *f=(madt_fixture *)context;
    if(physical==0x1000u && length<=sizeof(f->xsdt)) return f->xsdt;
    if(physical==0x2000u && length<=sizeof(f->madt)) return f->madt;
    return NULL;
}
static void fixture_init(madt_fixture *f) {
    memset(f,0,sizeof(*f));
    memcpy(f->rsdp,"RSD PTR ",8u);
    f->rsdp[15]=2u; put_le32(f->rsdp+20u,sizeof(f->rsdp));
    put_le64(f->rsdp+24u,0x1000u);
    put_checksum(f->rsdp,20u,8u); put_checksum(f->rsdp,sizeof(f->rsdp),32u);

    memcpy(f->xsdt,"XSDT",4u); put_le32(f->xsdt+4u,sizeof(f->xsdt));
    f->xsdt[8]=1u; put_le64(f->xsdt+36u,0x2000u);
    put_checksum(f->xsdt,sizeof(f->xsdt),9u);

    memcpy(f->madt,"APIC",4u); put_le32(f->madt+4u,sizeof(f->madt));
    f->madt[8]=1u; put_le32(f->madt+36u,0xfee00000u);
    put_le32(f->madt+40u,1u);
    size_t o=44u;
    uint8_t lapic[8]={0u,8u,1u,2u,1u,0u,0u,0u};
    memcpy(f->madt+o,lapic,sizeof(lapic)); o+=sizeof(lapic);
    uint8_t ioapic[12]={1u,12u,3u,0u,0u,0u,0xc0u,0xfeu,0u,0u,0u,0u};
    memcpy(f->madt+o,ioapic,sizeof(ioapic)); o+=sizeof(ioapic);
    uint8_t iso[10]={2u,10u,0u,9u,20u,0u,0u,0u,0u,0u};
    memcpy(f->madt+o,iso,sizeof(iso)); o+=sizeof(iso);
    uint8_t x2apic[16]={9u,16u,0u,0u,0x34u,0x12u,0u,0u,1u,0u,0u,0u,7u,0u,0u,0u};
    memcpy(f->madt+o,x2apic,sizeof(x2apic));
    put_checksum(f->madt,sizeof(f->madt),9u);
}
static int test_madt_inventory(void) {
    madt_fixture f;
    dak_acpi_map_ops map;
    dak_acpi_madt_info info;
    fixture_init(&f); map.context=&f; map.map=map_table;
    CHECK(dak_acpi_madt_discover(f.rsdp,&map,&info)==DAK_ACPI_MCFG_OK);
    CHECK(info.local_apic_address==UINT64_C(0xfee00000));
    CHECK(info.processor_count==2u);
    CHECK(info.ioapic_count==1u);
    CHECK(info.override_count==1u);
    CHECK(info.ioapics[0].mmio_address==0xfec00000u);
    CHECK(info.ioapics[0].global_irq_base==0u);
    CHECK(info.overrides[0].source_irq==9u);
    CHECK(info.overrides[0].global_irq==20u);
    CHECK(info.processors[1].apic_id==0x1234u);
    return 1;
}
int main(void) {
    if(!test_madt_inventory()) return 1;
    puts("DAK ACPI MADT parser tests passed");
    return 0;
}
