#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "rwlock.h"
#include "rwlist.h"
uint64
listbench_insert(struct rwlist *list, int cnt)
{
    int i;
    uint start, end;

    start = ticks;
    for(i = 0; i < cnt; i++){
        rwlist_insert(list, i, i*10);
    }
    end = ticks;
    return end - start;
}

uint64
sys_listbench(void)
{
    int op, cnt;
    static int is_initialized = 0;
    static struct rwlist rwlist_bench;
    

    uint elapsed;
    argint(0, &op);
    argint(1, &cnt);
    
    if(op < 0 || cnt < 0)
        return -1;

    if(!is_initialized){
        rwlist_init(&rwlist_bench, "rwlist_bench");
        is_initialized = 1;
    }

    switch(op){
        case 0:
            elapsed = listbench_insert(&rwlist_bench, cnt);
            break;
        default:
            return -1;

    }
    return elapsed;
}