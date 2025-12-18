#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "defs.h"

// A tiny read-mostly object protected by RCU.
//
// Readers: rcu_read_lock() + atomic load of pointer.
// Writers: allocate new object, swap pointer, synchronize_rcu(), free old.

struct rcudemo {
  int value;
};

static struct spinlock rcudemo_lock;
static struct rcudemo *rcudemo_p;

void
rcudemo_init(void)
{
  initlock(&rcudemo_lock, "rcudemo");

  struct rcudemo *p = (struct rcudemo*)kalloc();
  if(p == 0)
    panic("rcudemo_init: kalloc");

  p->value = 0;
  __atomic_store_n(&rcudemo_p, p, __ATOMIC_RELEASE);
}

int
rcudemo_get(void)
{
  int v;

  rcu_read_lock();
  struct rcudemo *p = __atomic_load_n(&rcudemo_p, __ATOMIC_ACQUIRE);
  v = p->value;
  rcu_read_unlock();

  return v;
}

void
rcudemo_set(int newv)
{
  struct rcudemo *newp = (struct rcudemo*)kalloc();
  if(newp == 0)
    panic("rcudemo_set: kalloc");
  newp->value = newv;

  acquire(&rcudemo_lock);
  struct rcudemo *oldp = __atomic_load_n(&rcudemo_p, __ATOMIC_RELAXED);
  __atomic_store_n(&rcudemo_p, newp, __ATOMIC_RELEASE);
  release(&rcudemo_lock);

  synchronize_rcu();

  // Safe: all pre-existing readers have completed.
  kfree(oldp);
}
