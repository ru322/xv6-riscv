#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "proc.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "rwlock.h"

// Reader-writer locks
void
initrwlock(struct rwlock *lk, char *name){
    initlock(&lk->r, "rw lock r");
    initlock(&lk->g, "rw lock g");
    lk->name = name;
    lk->locked = 0;
}

void
acquireread(struct rwlock *lk){
    acquire(&lk->r);
    lk->readers++;
    if(lk->readers == 1){
        acquire(&lk->g);
    }
    release(&lk->r);
}

void releaseread(struct rwlock *lk){
    acquire(&lk->r);
    lk->readers--;
    if(lk->readers == 0){
        release(&lk->g);
    }
    release(&lk->r);
}

void acquirewrite(struct rwlock *lk){
    acquire(&lk->g);
}
void releasewrite(struct rwlock *lk){
    release(&lk->g);
}