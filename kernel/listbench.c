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
#include "rculist.h"
#include "sleeplist.h"

// rwlist用ベンチマーク関数
uint64
rwlist_bench_insert(struct rwlist *list, int cnt)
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

// rculist用ベンチマーク関数
uint64
rculist_bench_insert(struct rculist *list, int cnt)
{
    int i;
    uint start, end;

    start = ticks;
    for(i = 0; i < cnt; i++){
        rculist_insert(list, i, i*10);
    }
    end = ticks;
    return end - start;
}

// sleeplist用ベンチマーク関数
uint64
sleeplist_bench_insert(struct sleeplist *list, int cnt)
{
    int i;
    uint start, end;

    start = ticks;
    for(i = 0; i < cnt; i++){
        sleeplist_insert(list, i, i*10);
    }
    end = ticks;
    return end - start;
}

uint64
sys_listbench(void)
{
    int op, cnt, listtype;
    static int rwlist_initialized = 0;
    static int rculist_initialized = 0;
    static int sleeplist_initialized = 0;
    static struct rwlist rwlist_bench;
    static struct rculist rculist_bench;
    static struct sleeplist sleeplist_bench;

    uint elapsed;
    argint(0, &op);
    argint(1, &cnt);
    argint(2, &listtype);
    
    if(op < 0 || cnt < 0 || listtype < 0 || listtype > 2)
        return -1;

    if(listtype == 0) {
        // rwlistを使用
        if(!rwlist_initialized){
            rwlist_init(&rwlist_bench, "rwlist_bench");
            rwlist_initialized = 1;
        }

        switch(op){
            case 0:
                elapsed = rwlist_bench_insert(&rwlist_bench, cnt);
                break;
            default:
                return -1;
        }
    } else if(listtype == 1) {
        // rculistを使用
        if(!rculist_initialized){
            rculist_init(&rculist_bench, "rculist_bench");
            rculist_initialized = 1;
        }

        switch(op){
            case 0:
                elapsed = rculist_bench_insert(&rculist_bench, cnt);
                break;
            default:
                return -1;
        }
    } else if(listtype == 2) {
        // sleeplistを使用
        if(!sleeplist_initialized){
            sleeplist_init(&sleeplist_bench, "sleeplist_bench");
            sleeplist_initialized = 1;
        }

        switch(op){
            case 0:
                elapsed = sleeplist_bench_insert(&sleeplist_bench, cnt);
                break;
            default:
                return -1;
        }
    }
    return elapsed;
}