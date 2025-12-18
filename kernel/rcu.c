#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

// A minimal QSBR-based RCU skeleton.
//
// Model:
// - Readers bracket short, non-blocking regions with rcu_read_lock/unlock.
// - Each CPU periodically reports a quiescent state via rcu_quiescent().
// - Writers can wait for a grace period with synchronize_rcu() before freeing
//   old versions.

static struct spinlock rcu_lock;
static uint64 rcu_global_epoch = 1;

// Some builds run QEMU with fewer harts than NCPU.
// Track which CPUs have actually started so synchronize_rcu() doesn't wait
// forever on offline CPUs.
static unsigned char rcu_online[NCPU];

static inline void
rcu_mb(void)
{
  __sync_synchronize();
}

void
rcu_init(void)
{
  initlock(&rcu_lock, "rcu");
  rcu_global_epoch = 1;

  for(int i = 0; i < NCPU; i++)
    rcu_online[i] = 0;
  rcu_online[0] = 1;

  for(int i = 0; i < NCPU; i++){
    cpus[i].rcu_depth = 0;
    cpus[i].rcu_epoch = rcu_global_epoch;
  }
}

void
rcu_cpu_online(void)
{
  // Called once per hart after it has booted far enough that cpuid()/mycpu()
  // work. This marks the CPU as participating in grace periods.
  push_off();
  int id = cpuid();
  rcu_online[id] = 1;
  struct cpu *c = mycpu();
  c->rcu_depth = 0;
  c->rcu_epoch = __atomic_load_n(&rcu_global_epoch, __ATOMIC_ACQUIRE);
  pop_off();
}

void
rcu_read_lock(void)
{
  // Keep the first implementation simple: disable interrupts so the caller
  // can't be involuntarily interrupted in the middle of a read-side region.
  // Read-side regions must not sleep/yield.
  push_off();
  struct cpu *c = mycpu();
  c->rcu_depth++;
  rcu_mb();
}

void
rcu_read_unlock(void)
{
  rcu_mb();
  struct cpu *c = mycpu();
  if(c->rcu_depth < 1)
    panic("rcu_read_unlock");
  c->rcu_depth--;
  pop_off();
}

void
rcu_quiescent(void)
{
  // Mark a quiescent state for this CPU.
  // Safe to call from contexts where interrupts are on/off; we guard with
  // push_off/pop_off to satisfy mycpu()'s expectation.
  push_off();
  struct cpu *c = mycpu();
  if(c->rcu_depth == 0){
    uint64 e = __atomic_load_n(&rcu_global_epoch, __ATOMIC_ACQUIRE);
    __atomic_store_n(&c->rcu_epoch, e, __ATOMIC_RELEASE);
  }
  pop_off();
}

void
synchronize_rcu(void)
{
  // Advance the global epoch and wait for all CPUs to pass through a quiescent
  // state in/after that epoch.
  //
  // Must not be called while holding spinlocks that could block other CPUs from
  // reaching quiescent states.
  acquire(&rcu_lock);
  uint64 target = ++rcu_global_epoch;
  rcu_mb();
  release(&rcu_lock);

  for(;;){
    int done = 1;
    for(int i = 0; i < NCPU; i++){
      if(!__atomic_load_n(&rcu_online[i], __ATOMIC_ACQUIRE))
        continue;
      int depth = __atomic_load_n(&cpus[i].rcu_depth, __ATOMIC_ACQUIRE);
      uint64 seen = __atomic_load_n(&cpus[i].rcu_epoch, __ATOMIC_ACQUIRE);
      if(depth != 0 || seen < target){
        done = 0;
        break;
      }
    }
    if(done)
      return;

    // Let others run.
    yield();
  }
}
