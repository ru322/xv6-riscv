#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "rwlock.h"

uint64 rcu_gp_ctr = 1;
struct spinlock rcu_gp_lock;

void rcu_init(void){
    initlock(&rcu_gp_lock, "rcu gp lock");
}
void
rcu_read_lock(void){
    push_off();
}

void
rcu_read_unlock(void){
    pop_off();
}

void
rcu_write_lock(void){
    acquire(&rcu_gp_lock);
}
void
rcu_write_unlock(void){
    release(&rcu_gp_lock);
}


void synchronize_rcu(void){
    int t;
    struct cpu *c;
    uint64 curr_gp;
    __sync_synchronize();
    acquire(&rcu_gp_lock);
    // __atomic_store_n(&rcu_gp_ctr, rcu_gp_ctr + 2, __ATOMIC_RELEASE);
    curr_gp = __atomic_load_n(&rcu_gp_ctr, __ATOMIC_ACQUIRE);
    curr_gp++;
    __atomic_store_n(&rcu_gp_ctr, curr_gp, __ATOMIC_RELEASE);
    __sync_synchronize();
    for (t = 0; t < NCPU; t++){
        c = &cpus[t];
        while(__atomic_load_n(&c->rcu_qs_gp, __ATOMIC_ACQUIRE) < rcu_gp_ctr){}
    }
    release(&rcu_gp_lock);
    __sync_synchronize();
}