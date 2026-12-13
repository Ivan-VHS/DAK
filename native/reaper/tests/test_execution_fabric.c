#include "dak/reaper/execution_fabric.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
static void test_atomic_state(void) {
    DakFabricAtomicState state; uint32_t generation=0U,value=0U,next=0U;
    assert(dak_fabric_state_init(&state,1U,DAK_FABRIC_WORKER_IDLE)==DAK_FABRIC_OK);
    assert(dak_fabric_state_load(&state,&generation,&value)==DAK_FABRIC_OK);
    assert(generation==1U && value==DAK_FABRIC_WORKER_IDLE);
    assert(dak_fabric_worker_transition(&state,1U,DAK_FABRIC_WORKER_IDLE,DAK_FABRIC_WORKER_QUEUED,&next)==DAK_FABRIC_OK);
    assert(next==2U);
    assert(dak_fabric_worker_transition(&state,1U,DAK_FABRIC_WORKER_QUEUED,DAK_FABRIC_WORKER_RUNNING,&next)==DAK_FABRIC_STALE_GENERATION);
    assert(dak_fabric_worker_transition(&state,2U,DAK_FABRIC_WORKER_QUEUED,DAK_FABRIC_WORKER_RUNNING,&next)==DAK_FABRIC_OK);
    assert(next==3U);
    assert(dak_fabric_worker_transition(&state,3U,DAK_FABRIC_WORKER_RUNNING,DAK_FABRIC_WORKER_COMPLETED,&next)==DAK_FABRIC_OK);
    assert(dak_fabric_worker_transition(&state,4U,DAK_FABRIC_WORKER_COMPLETED,DAK_FABRIC_WORKER_QUEUED,&next)==DAK_FABRIC_INVALID_STATE);
    assert(dak_fabric_state_init(&state,UINT32_MAX,7U)==DAK_FABRIC_OK);
    assert(dak_fabric_state_transition(&state,UINT32_MAX,7U,8U,&next)==DAK_FABRIC_GENERATION_EXHAUSTED);
    assert(dak_fabric_state_load(&state,&generation,&value)==DAK_FABRIC_OK);
    assert(generation==UINT32_MAX && value==7U);
}
static void test_lock(void) {
    DakFabricLock lock;
    assert(dak_fabric_lock_init(&lock)==DAK_FABRIC_OK);
    assert(dak_fabric_lock_try_acquire(&lock,0U)==DAK_FABRIC_INVALID_ARGUMENT);
    assert(dak_fabric_lock_try_acquire(&lock,11U)==DAK_FABRIC_OK);
    assert(dak_fabric_lock_try_acquire(&lock,12U)==DAK_FABRIC_BUSY);
    assert(dak_fabric_lock_release(&lock,12U)==DAK_FABRIC_PERMISSION_DENIED);
    assert(dak_fabric_lock_try_acquire(&lock,12U)==DAK_FABRIC_BUSY);
    assert(dak_fabric_lock_release(&lock,11U)==DAK_FABRIC_OK);
    assert(dak_fabric_lock_try_acquire(&lock,12U)==DAK_FABRIC_OK);
    assert(dak_fabric_lock_release(&lock,12U)==DAK_FABRIC_OK);
}
static void test_semaphore(void) {
    DakFabricSemaphore semaphore;
    assert(dak_fabric_semaphore_init(&semaphore,1U,2U)==DAK_FABRIC_OK);
    assert(dak_fabric_semaphore_try_wait(&semaphore)==DAK_FABRIC_OK);
    assert(dak_fabric_semaphore_try_wait(&semaphore)==DAK_FABRIC_QUEUE_EMPTY);
    assert(dak_fabric_semaphore_post(&semaphore)==DAK_FABRIC_OK);
    assert(dak_fabric_semaphore_post(&semaphore)==DAK_FABRIC_OK);
    assert(dak_fabric_semaphore_post(&semaphore)==DAK_FABRIC_CAPACITY);
    assert(dak_fabric_semaphore_try_wait(&semaphore)==DAK_FABRIC_OK);
}
static void test_barrier(void) {
    DakFabricBarrier barrier; uint32_t generation=0U; uint8_t released=0U;
    assert(dak_fabric_barrier_init(&barrier,3U,9U)==DAK_FABRIC_OK);
    assert(dak_fabric_barrier_arrive(&barrier,9U,0U,&generation,&released)==DAK_FABRIC_PENDING);
    assert(generation==9U && released==0U);
    assert(dak_fabric_barrier_arrive(&barrier,9U,1U,&generation,&released)==DAK_FABRIC_PENDING);
    assert(dak_fabric_barrier_arrive(&barrier,9U,2U,&generation,&released)==DAK_FABRIC_OK);
    assert(generation==10U && released==1U);
    assert(dak_fabric_barrier_arrive(&barrier,9U,0U,&generation,&released)==DAK_FABRIC_STALE_GENERATION);
    assert(dak_fabric_barrier_arrive(&barrier,10U,1U,&generation,&released)==DAK_FABRIC_PENDING);
    assert(dak_fabric_barrier_arrive(&barrier,10U,1U,&generation,&released)==DAK_FABRIC_INVALID_STATE);
}
static void test_queue(void) {
    DakFabricQueue q; void *slots[3]; void *item=NULL; int a=1,b=2,c=3,d=4;
    assert(dak_fabric_queue_init(&q,slots,3U)==DAK_FABRIC_OK);
    assert(dak_fabric_queue_pop(&q,&item)==DAK_FABRIC_QUEUE_EMPTY);
    assert(dak_fabric_queue_push(&q,&a)==DAK_FABRIC_OK);
    assert(dak_fabric_queue_push(&q,&b)==DAK_FABRIC_OK);
    assert(dak_fabric_queue_push(&q,&c)==DAK_FABRIC_QUEUE_FULL);
    assert(dak_fabric_queue_pop(&q,&item)==DAK_FABRIC_OK && item==&a);
    assert(dak_fabric_queue_push(&q,&c)==DAK_FABRIC_OK);
    assert(dak_fabric_queue_push(&q,&d)==DAK_FABRIC_QUEUE_FULL);
    assert(dak_fabric_queue_pop(&q,&item)==DAK_FABRIC_OK && item==&b);
    assert(dak_fabric_queue_pop(&q,&item)==DAK_FABRIC_OK && item==&c);
    assert(dak_fabric_queue_pop(&q,&item)==DAK_FABRIC_QUEUE_EMPTY);
}
static void test_compute(void) {
    const float lv[]={1,2,3},rv[]={4,5,6}; float dot=0;
    assert(dak_fabric_vector_dot_f32(lv,rv,3U,&dot)==DAK_FABRIC_OK);
    assert(fabsf(dot-32.0F)<0.0001F);
    assert(dak_fabric_vector_dot_f32(NULL,NULL,0U,&dot)==DAK_FABRIC_OK && dot==0.0F);
    const float a[]={1,2,3,4,5,6},b[]={7,8,9,10,11,12}; float out_data[4]={0};
    DakFabricConstMatrixF32 left={a,2U,3U,6U},right={b,3U,2U,6U};
    DakFabricMatrixF32 output={out_data,2U,2U,4U};
    assert(dak_fabric_matmul_f32(&left,&right,&output)==DAK_FABRIC_OK);
    assert(fabsf(out_data[0]-58.0F)<0.0001F && fabsf(out_data[1]-64.0F)<0.0001F);
    assert(fabsf(out_data[2]-139.0F)<0.0001F && fabsf(out_data[3]-154.0F)<0.0001F);
    output.element_capacity=3U; out_data[0]=-1.0F;
    assert(dak_fabric_matmul_f32(&left,&right,&output)==DAK_FABRIC_CAPACITY && out_data[0]==-1.0F);
    output.element_capacity=4U; output.data=(float *)a;
    assert(dak_fabric_matmul_f32(&left,&right,&output)==DAK_FABRIC_INVALID_ARGUMENT);
    output.data=out_data; right.rows=2U;
    assert(dak_fabric_matmul_f32(&left,&right,&output)==DAK_FABRIC_DIMENSION_MISMATCH);
}
int main(void) {
    test_atomic_state(); test_lock(); test_semaphore(); test_barrier(); test_queue(); test_compute();
    puts("DAK Execution Fabric tests passed"); return 0;
}
