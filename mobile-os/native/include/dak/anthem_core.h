#ifndef DAK_ANTHEM_CORE_H
#define DAK_ANTHEM_CORE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define ANTHEM_BOOT_MAGIC UINT64_C(0x414E5448454D4231)
#define ANTHEM_BOOT_ABI_VERSION 1u
#define ANTHEM_MAX_MEM_MAPS 64u
#define ANTHEM_MAX_DTB_DEVICES 48u
#define ANTHEM_MAX_CPUS 16u
#define ANTHEM_CSPACE_SLOTS 64u
#define ANTHEM_MAX_DAMAGE_RECTS 32u
#define ANTHEM_PIPE_MAX_STAGES 32u
#define ANTHEM_PIPE_MAX_LEN 2048u

typedef enum anthem_status { ANTHEM_OK=0, ANTHEM_ERR_NULL, ANTHEM_ERR_INVALID_ARG, ANTHEM_ERR_OUT_OF_BOUNDS, ANTHEM_ERR_OVERFLOW, ANTHEM_ERR_LIMIT_EXCEEDED, ANTHEM_ERR_SYNTAX, ANTHEM_ERR_DENIED, ANTHEM_ERR_OCCUPIED, ANTHEM_ERR_STATE, ANTHEM_ERR_CAPACITY, ANTHEM_ERR_NOT_READY } anthem_status_t;
typedef enum anthem_mem_kind { ANTHEM_MEM_AVAILABLE=1, ANTHEM_MEM_RESERVED, ANTHEM_MEM_MMIO, ANTHEM_MEM_FRAMEBUFFER, ANTHEM_MEM_KERNEL, ANTHEM_MEM_INITRD } anthem_mem_kind_t;
typedef struct anthem_mem_entry { uint64_t phys_base, byte_length; uint32_t kind, cache_flags; } anthem_mem_entry_t;
typedef struct anthem_boot_device { uint64_t mmio_phys_base, mmio_byte_length; uint32_t irq_id, dev_type; } anthem_boot_device_t;
typedef struct anthem_boot_info { uint64_t magic; uint32_t abi_version,cpu_count; uint64_t arch_timer_hz,initrd_phys_base,initrd_byte_length; uint32_t mem_entry_count; anthem_mem_entry_t mem_entries[ANTHEM_MAX_MEM_MAPS]; uint32_t device_count; anthem_boot_device_t devices[ANTHEM_MAX_DTB_DEVICES]; uint64_t fb_phys_base; uint32_t fb_width,fb_height,fb_stride_bytes,fb_bpp; } anthem_boot_info_t;
bool anthem_boot_info_validate(const anthem_boot_info_t *info);

typedef enum anthem_cap_type { ANTHEM_CAP_NONE=0, ANTHEM_CAP_MEMORY=1, ANTHEM_CAP_IPC=2, ANTHEM_CAP_IRQ=3, ANTHEM_CAP_MMIO=4, ANTHEM_CAP_FS=5, ANTHEM_CAP_SENSOR=6, ANTHEM_CAP_POWER=7 } anthem_cap_type_t;
enum { ANTHEM_RIGHT_READ=1u<<0, ANTHEM_RIGHT_WRITE=1u<<1, ANTHEM_RIGHT_EXEC=1u<<2, ANTHEM_RIGHT_MAP=1u<<3, ANTHEM_RIGHT_SEND=1u<<4, ANTHEM_RIGHT_RECV=1u<<5, ANTHEM_RIGHT_INSPECT=1u<<6, ANTHEM_RIGHT_DERIVE=1u<<7 };
typedef struct anthem_cap { uint64_t object_id; uint32_t type,rights,generation; } anthem_cap_t;
typedef struct anthem_cspace { anthem_cap_t slots[ANTHEM_CSPACE_SLOTS]; uint32_t next_generation[ANTHEM_CSPACE_SLOTS]; } anthem_cspace_t;
typedef struct anthem_cap_handle { uint16_t slot,reserved; uint32_t generation; } anthem_cap_handle_t;
void anthem_cspace_init(anthem_cspace_t *cs);
anthem_status_t anthem_cspace_insert(anthem_cspace_t *cs,uint16_t slot,anthem_cap_t cap,anthem_cap_handle_t *out);
anthem_status_t anthem_cspace_check(const anthem_cspace_t *cs,anthem_cap_handle_t h,uint32_t type,uint32_t rights,anthem_cap_t *out);
anthem_status_t anthem_cspace_derive(const anthem_cspace_t *src,anthem_cap_handle_t parent,anthem_cspace_t *dst,uint16_t slot,uint32_t rights,anthem_cap_handle_t *out);
anthem_status_t anthem_cspace_revoke(anthem_cspace_t *cs,anthem_cap_handle_t h);

typedef struct anthem_rect { uint32_t x,y,width,height; } anthem_rect_t;
typedef struct anthem_damage_tracker { uint32_t screen_width,screen_height,rect_count,full_redraw; anthem_rect_t rects[ANTHEM_MAX_DAMAGE_RECTS]; } anthem_damage_tracker_t;
anthem_status_t anthem_damage_init(anthem_damage_tracker_t *t,uint32_t w,uint32_t h);
anthem_status_t anthem_damage_add(anthem_damage_tracker_t *t,anthem_rect_t r);
void anthem_damage_clear(anthem_damage_tracker_t *t);
uint64_t anthem_damage_dirty_pixels(const anthem_damage_tracker_t *t);

typedef enum anthem_thermal_state { ANTHEM_THERMAL_NORMAL=0,ANTHEM_THERMAL_WARM,ANTHEM_THERMAL_THROTTLE,ANTHEM_THERMAL_CRITICAL } anthem_thermal_state_t;
typedef struct anthem_pmic_regs { uint32_t soc_percent,voltage_mv; int32_t current_ma,battery_deci_c,soc_deci_c; uint32_t charger_connected; } anthem_pmic_regs_t;
typedef struct anthem_power_policy { uint32_t thermal_state,brightness_pct,allow_fast_charge,allow_background_batch; int32_t power_mw; } anthem_power_policy_t;
anthem_status_t anthem_evaluate_power_readonly(const anthem_pmic_regs_t *r,anthem_power_policy_t *out);

typedef enum anthem_dimension { ANTHEM_DIM_SCALAR=0,ANTHEM_DIM_PERCENT=1,ANTHEM_DIM_MILLIVOLT=2,ANTHEM_DIM_MILLIAMP=3,ANTHEM_DIM_DECI_C=4 } anthem_dimension_t;
typedef struct anthem_signal { int64_t value; uint32_t dimension,stages_run; } anthem_signal_t;
anthem_status_t anthem_pipeline_run(const char *src,size_t len,anthem_signal_t input,anthem_signal_t *output,size_t *error_pos);
#ifdef __cplusplus
}
#endif
#endif
