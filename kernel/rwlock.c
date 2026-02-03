#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "rwlock.h"

// Reader-writer locks
void
initrwlock(struct rwlock *lk, char *name){
    initlock(&lk->lk, "rwlock");
    lk->name = name;
    lk->locked = 0;
    lk->readers = 0;
    lk->writers = 0;
}

void
acquireread(struct rwlock *lk){
    acquire(&lk->lk);
    // Wait while a writer is active
    while(lk->locked) {
        sleep(lk, &lk->lk);
    }
    lk->readers++;
    release(&lk->lk);
}

void releaseread(struct rwlock *lk){
    acquire(&lk->lk);
    lk->readers--;
    if(lk->readers == 0 && lk->writers > 0){
        // Wake up waiting writers only if there are any
        wakeup(lk);
    }
    release(&lk->lk);
}

void acquirewrite(struct rwlock *lk){
    acquire(&lk->lk);
    lk->writers++;
    // Wait while there are readers or another writer
    while(lk->readers > 0 || lk->locked) {
        sleep(lk, &lk->lk);
    }
    lk->locked = 1;
    lk->pid = myproc()->pid;
    release(&lk->lk);
}

void releasewrite(struct rwlock *lk){
    acquire(&lk->lk);
    lk->locked = 0;
    lk->writers--;
    // Wake up waiting readers and writers only if there are any
    if(lk->writers > 0 || lk->readers > 0){
        wakeup(lk);
    }
    release(&lk->lk);
}