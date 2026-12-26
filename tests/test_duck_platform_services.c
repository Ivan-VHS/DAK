#include "duck_acpi.h"
#include "duck_dma.h"
#include "duck_pci_resources.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

typedef struct memory_reader {
    uint64_t base;
    uint8_t bytes[16384];
} memory_reader;

static int read_physical(void *context, uint64_t address, void *buffer, size_t length)
{
    memory_reader *memory = (memory_reader *)context;
    uint64_t offset;
    size_t index;
    if (memory == NULL || buffer == NULL || address < memory->base) return 0;
    offset = address - memory->base;
    if (offset > sizeof(memory->bytes) || length > sizeof(memory->bytes) - (size_t)offset) return 0;
    for (index = 0u; index < length; ++index)
        ((uint8_t *)buffer)[index] = memory->bytes[(size_t)offset + index];
    return 1;
}

static void write_le32(uint8_t *out, uint32_t value)
{
    out[0]=(uint8_t)value; out[1]=(uint8_t)(value>>8u);
    out[2]=(uint8_t)(value>>16u); out[3]=(uint8_t)(value>>24u);
}

static void write_le64(uint8_t *out, uint64_t value)
{
    write_le32(out, (uint32_t)value);
    write_le32(out+4u, (uint32_t)(value>>32u));
}

static void set_checksum(uint8_t *bytes, size_t length, size_t checksum_offset)
{
    uint8_t sum=0u;
    size_t index;
    bytes[checksum_offset]=0u;
    for(index=0u;index<length;++index) sum=(uint8_t)(sum+bytes[index]);
    bytes[checksum_offset]=(uint8_t)(0u-sum);
}

static int test_acpi(void)
{
    memory_reader memory = {0x1000u,{0u}};
    duck_acpi_reader reader = {&memory,read_physical};
    duck_acpi_rsdp rsdp;
    uint64_t rsdp_address = 0u;
    uint8_t *rsdp_bytes = memory.bytes;
    uint8_t *xsdt = memory.bytes + 0x1000u;
    uint8_t *mcfg = memory.bytes + 0x2000u;
    uint8_t mcfg_copy[60];
    size_t mcfg_length = 0u;
    uint32_t root_checksum;
    (void)root_checksum;

    rsdp_bytes[0]='R'; rsdp_bytes[1]='S'; rsdp_bytes[2]='D'; rsdp_bytes[3]=' ';
    rsdp_bytes[4]='P'; rsdp_bytes[5]='T'; rsdp_bytes[6]='R'; rsdp_bytes[7]=' ';
    rsdp_bytes[15]=2u;
    write_le32(rsdp_bytes+16u,0x2000u);
    write_le32(rsdp_bytes+20u,36u);
    write_le64(rsdp_bytes+24u,0x2000u);
    set_checksum(rsdp_bytes,20u,8u);
    set_checksum(rsdp_bytes,36u,32u);

    xsdt[0]='X'; xsdt[1]='S'; xsdt[2]='D'; xsdt[3]='T';
    write_le32(xsdt+4u,44u);
    write_le64(xsdt+36u,0x3000u);
    set_checksum(xsdt,44u,9u);

    mcfg[0]='M'; mcfg[1]='C'; mcfg[2]='F'; mcfg[3]='G';
    write_le32(mcfg+4u,60u);
    write_le64(mcfg+44u,0xe0000000u);
    write_le32(mcfg+52u,0u);
    mcfg[54]=0u; mcfg[55]=0u;
    set_checksum(mcfg,60u,9u);

    CHECK(duck_acpi_find_rsdp(&reader,0x1000u,64u,&rsdp_address,&rsdp)==DUCK_ACPI_OK);
    CHECK(rsdp_address==0x1000u && rsdp.revision==2u && rsdp.xsdt_address==0x2000u);
    CHECK(duck_acpi_read_mcfg(&reader,rsdp_address,mcfg_copy,sizeof(mcfg_copy),&mcfg_length)==DUCK_ACPI_OK);
    CHECK(mcfg_length==60u && memcmp(mcfg_copy,"MCFG",4u)==0);
    CHECK(duck_acpi_find_rsdp(&reader,0x4000u,64u,&rsdp_address,&rsdp)==DUCK_ACPI_NOT_FOUND);
    return 1;
}

static int test_resources(void)
{
    duck_pci_resource_manager manager;
    uint64_t lease=0u, base=0u;
    duck_pci_resource_manager_init(&manager);
    CHECK(duck_pci_resource_add_window(&manager,DUCK_PCI_RESOURCE_MMIO64,
        0x80000000u,0x100000u)==DUCK_PCI_RESOURCE_OK);
    CHECK(duck_pci_resource_add_window(&manager,DUCK_PCI_RESOURCE_MMIO64,
        0x80080000u,0x100000u)==DUCK_PCI_RESOURCE_OVERLAP);
    CHECK(duck_pci_resource_allocate(&manager,DUCK_PCI_RESOURCE_MMIO64,
        0x2000u,0x1000u,7u,&lease,&base)==DUCK_PCI_RESOURCE_OK);
    CHECK(base==0x80000000u && lease!=0u);
    CHECK(duck_pci_resource_release(&manager,lease,8u)==DUCK_PCI_RESOURCE_NOT_FOUND);
    CHECK(duck_pci_resource_release(&manager,lease,7u)==DUCK_PCI_RESOURCE_OK);
    {
        uint64_t next_lease=0u, next_base=0u;
        CHECK(duck_pci_resource_allocate(&manager,DUCK_PCI_RESOURCE_MMIO64,
            0x2000u,0x1000u,7u,&next_lease,&next_base)==DUCK_PCI_RESOURCE_OK);
        CHECK(next_base==base && next_lease!=lease);
        CHECK(duck_pci_resource_release(&manager,next_lease,7u)==DUCK_PCI_RESOURCE_OK);
    }
    return 1;
}

typedef struct fake_dma {
    uint32_t maps;
    uint32_t unmaps;
    uint32_t sync_device;
    uint32_t sync_cpu;
} fake_dma;

static int dma_map(void *context,uint64_t physical,uint64_t iova,uint64_t length,duck_dma_direction direction)
{
    fake_dma *fake=(fake_dma *)context;
    if(fake==NULL||physical==0u||iova==0u||length==0u||direction==0) return 0;
    ++fake->maps; return 1;
}
static int dma_unmap(void *context,uint64_t iova,uint64_t length)
{
    fake_dma *fake=(fake_dma *)context;
    if(fake==NULL||iova==0u||length==0u) return 0;
    ++fake->unmaps; return 1;
}
static int dma_sync_device(void *context,uint64_t physical,uint64_t length,duck_dma_direction direction)
{
    fake_dma *fake=(fake_dma *)context;
    if(fake==NULL||physical==0u||length==0u||direction==0) return 0;
    ++fake->sync_device; return 1;
}
static int dma_sync_cpu(void *context,uint64_t physical,uint64_t length,duck_dma_direction direction)
{
    fake_dma *fake=(fake_dma *)context;
    if(fake==NULL||physical==0u||length==0u||direction==0) return 0;
    ++fake->sync_cpu; return 1;
}

static int test_dma(void)
{
    duck_dma_domain domain;
    duck_dma_domain no_iommu;
    duck_dma_ops ops;
    fake_dma fake={0u,0u,0u,0u};
    uint64_t address=0u;
    ops.context=&fake; ops.map=dma_map; ops.unmap=dma_unmap;
    ops.sync_for_device=dma_sync_device; ops.sync_for_cpu=dma_sync_cpu;
    CHECK(duck_dma_domain_init(&domain,&ops,0x10000000u,0x100000u,1)==DUCK_DMA_OK);
    CHECK(duck_dma_map(&domain,1u,0x200000u,8192u,DUCK_DMA_BIDIRECTIONAL,&address)==DUCK_DMA_OK);
    CHECK(address==0x10000000u && fake.maps==1u);
    CHECK(duck_dma_sync_for_device(&domain,address)==DUCK_DMA_OK);
    CHECK(duck_dma_sync_for_cpu(&domain,address)==DUCK_DMA_OK);
    CHECK(duck_dma_unmap(&domain,address)==DUCK_DMA_OK && fake.unmaps==1u);
    CHECK(duck_dma_unmap(&domain,address)==DUCK_DMA_NOT_FOUND);
    CHECK(duck_dma_domain_init(&domain,&ops,0x10000000u,0x100000u,1)==DUCK_DMA_OK);
    CHECK(duck_dma_map(&domain,2u,0x300000u,4096u,DUCK_DMA_FROM_DEVICE,&address)==DUCK_DMA_OK);
    CHECK(duck_dma_sync_for_device(&domain,address)==DUCK_DMA_INVALID_ARGUMENT);
    CHECK(duck_dma_sync_for_cpu(&domain,address)==DUCK_DMA_OK);
    CHECK(duck_dma_unmap(&domain,address)==DUCK_DMA_OK);
    CHECK(duck_dma_domain_init(&no_iommu,NULL,0x100000u,0x100000u,0)==DUCK_DMA_OK);
    CHECK(duck_dma_map(&no_iommu,1u,0x100000u,4096u,DUCK_DMA_TO_DEVICE,&address)==DUCK_DMA_OK);
    CHECK(address==0x100000u);
    CHECK(duck_dma_map(&no_iommu,1u,0x100000u,4096u,DUCK_DMA_TO_DEVICE,&address)==DUCK_DMA_NO_PROVIDER);
    CHECK(duck_dma_unmap(&no_iommu,0x100000u)==DUCK_DMA_OK);
    CHECK(duck_dma_map(&no_iommu,1u,0x200000u,4096u,DUCK_DMA_TO_DEVICE,&address)==DUCK_DMA_NO_PROVIDER);
    CHECK(duck_dma_domain_init(&no_iommu,NULL,0x10000000u,0x100000u,1)==DUCK_DMA_OK);
    CHECK(duck_dma_map(&no_iommu,1u,0x200000u,4096u,DUCK_DMA_TO_DEVICE,&address)==DUCK_DMA_IOMMU_REQUIRED);
    return 1;
}

int main(void)
{
    if(!test_acpi()||!test_resources()||!test_dma()) return 1;
    puts("Duck platform service tests: ok");
    return 0;
}
