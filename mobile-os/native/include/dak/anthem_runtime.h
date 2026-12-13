#ifndef DAK_ANTHEM_RUNTIME_H
#define DAK_ANTHEM_RUNTIME_H
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <dak/anthem_core.h>
#ifdef __cplusplus
extern "C" {
#endif
#define ANTHEM_PAGE_SIZE 4096u
#define ANTHEM_PAGE_POOL_MAX_PAGES 4096u
#define ANTHEM_SCHED_MAX_TASKS 64u
#define ANTHEM_IPC_CAPACITY 32u
#define ANTHEM_IPC_PAYLOAD_MAX 48u

typedef struct anthem_page_pool { uint64_t allocated[ANTHEM_PAGE_POOL_MAX_PAGES/64u]; uint64_t free_summary[ANTHEM_PAGE_POOL_MAX_PAGES/4096u]; uint32_t owner[ANTHEM_PAGE_POOL_MAX_PAGES]; uint32_t page_count; uint64_t physical_base; } anthem_page_pool_t;
anthem_status_t anthem_page_pool_init(anthem_page_pool_t *pool,uint64_t physical_base,uint32_t page_count);
anthem_status_t anthem_page_alloc(anthem_page_pool_t *pool,uint32_t owner_id,uint64_t *physical_page_out);
anthem_status_t anthem_page_free(anthem_page_pool_t *pool,uint64_t physical_page,uint32_t owner_id);

typedef enum anthem_sched_class { ANTHEM_SCHED_RT_EDF=0,ANTHEM_SCHED_UI=1,ANTHEM_SCHED_SERVICE=2,ANTHEM_SCHED_BATCH=3 } anthem_sched_class_t;
typedef struct anthem_sched_task { uint32_t task_id,task_class,priority,ready; uint64_t deadline_ns,budget_ns,remaining_ns; } anthem_sched_task_t;
typedef struct anthem_scheduler { anthem_sched_task_t tasks[ANTHEM_SCHED_MAX_TASKS]; uint32_t count; } anthem_scheduler_t;
void anthem_scheduler_init(anthem_scheduler_t *scheduler);
anthem_status_t anthem_scheduler_add(anthem_scheduler_t *scheduler,anthem_sched_task_t task);
anthem_status_t anthem_scheduler_remove(anthem_scheduler_t *scheduler,uint32_t task_id);
anthem_status_t anthem_scheduler_pick(const anthem_scheduler_t *scheduler,uint32_t batch_allowed,uint32_t *task_id_out);
anthem_status_t anthem_scheduler_consume(anthem_scheduler_t *scheduler,uint32_t task_id,uint64_t elapsed_ns);

typedef struct anthem_ipc_message { uint32_t endpoint_id,message_type,payload_len; uint8_t payload[ANTHEM_IPC_PAYLOAD_MAX]; } anthem_ipc_message_t;
typedef struct anthem_ipc_ring { _Atomic uint32_t head,tail; anthem_ipc_message_t slots[ANTHEM_IPC_CAPACITY]; } anthem_ipc_ring_t;
void anthem_ipc_ring_init(anthem_ipc_ring_t *ring);
anthem_status_t anthem_ipc_send(anthem_ipc_ring_t *ring,const anthem_ipc_message_t *message);
anthem_status_t anthem_ipc_receive(anthem_ipc_ring_t *ring,anthem_ipc_message_t *message);

typedef struct anthem_arena { uint8_t *memory; size_t capacity,used; } anthem_arena_t;
anthem_status_t anthem_arena_init(anthem_arena_t *arena,void *memory,size_t capacity);
anthem_status_t anthem_arena_alloc(anthem_arena_t *arena,size_t size,size_t alignment,void **out);
void anthem_arena_reset(anthem_arena_t *arena);
#ifdef __cplusplus
}
#endif
#endif
