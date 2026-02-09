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
#include "spinlist.h"

// ベンチマーク設定
// 読み書き比率（簡単に変更可能）
#define READ_RATIO  80
#define WRITE_RATIO 20
// lookup/mixedベンチマーク用の事前セットアップ要素数
#define SETUP_ELEMENTS 10000

// グローバルベンチマーク用リスト（kfork後も共有される）
static struct rwlist rwlist_bench;
static struct rculist rculist_bench;
static struct sleeplist sleeplist_bench;
static struct spinlist spinlist_bench;

// 初期化フラグ
static int rwlist_initialized = 0;
static int rculist_initialized = 0;
static int sleeplist_initialized = 0;
static int spinlist_initialized = 0;

// セットアップ完了フラグ（lookup/mixed用）
static int rwlist_setup_done = 0;
static int rculist_setup_done = 0;
static int sleeplist_setup_done = 0;
static int spinlist_setup_done = 0;

// 初期化用ロック（競合対策）
static struct spinlock init_lock;

// 簡易乱数生成器（線形合同法）
// スレッドセーフ版：各プロセスごとに独立したseedを使用
static uint
simple_rand(void)
{
    struct proc *p = myproc();
    p->rand_seed = p->rand_seed * 1103515245 + 12345;
    return (p->rand_seed >> 16) & 0x7fff;
}

// カーネル起動時に一度だけ呼ばれる初期化関数
void
listbenchinit(void)
{
    initlock(&init_lock, "listbench_init");
    
    // 全リストを初期化
    rwlist_init(&rwlist_bench, "rwlist_bench");
    rculist_init(&rculist_bench, "rculist_bench");
    sleeplist_init(&sleeplist_bench, "sleeplist_bench");
    spinlist_init(&spinlist_bench, "spinlist_bench");
    
    rwlist_initialized = 1;
    rculist_initialized = 1;
    sleeplist_initialized = 1;
    spinlist_initialized = 1;
}

// ============================================
// rwlist用ベンチマーク関数
// ============================================

uint64
rwlist_bench_insert(struct rwlist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        rwlist_insert(list, i, i*10);
    }
    return 0;
}

// rwlist用セットアップ（lookup/mixed前に要素を投入）
static void
rwlist_bench_setup(struct rwlist *list)
{
    int i;
    for(i = 0; i < SETUP_ELEMENTS; i++){
        rwlist_insert(list, i, i*10);
    }
}

// rwlist用lookupベンチマーク（read-only）
uint64
rwlist_bench_lookup(struct rwlist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        int key = simple_rand() % SETUP_ELEMENTS;
        rwlist_lookup(list, key);
    }
    return 0;
}

// rwlist用mixedベンチマーク（read/write混合）
uint64
rwlist_bench_mixed(struct rwlist *list, int cnt)
{
    int i;
    int threshold = READ_RATIO;  // 0-99の範囲でthreshold未満ならread

    for(i = 0; i < cnt; i++){
        int r = simple_rand() % 100;
        if(r < threshold) {
            // 読み取り操作
            int key = simple_rand() % SETUP_ELEMENTS;
            rwlist_lookup(list, key);
        } else {
            // 書き込み操作（insert）
            int key = SETUP_ELEMENTS + i;  // 新しいキーを追加
            rwlist_insert(list, key, key*10);
        }
    }
    return 0;
}

// ============================================
// rculist用ベンチマーク関数
// ============================================

uint64
rculist_bench_insert(struct rculist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        rculist_insert(list, i, i*10);
    }
    return 0;
}

// rculist用セットアップ
static void
rculist_bench_setup(struct rculist *list)
{
    int i;
    for(i = 0; i < SETUP_ELEMENTS; i++){
        rculist_insert(list, i, i*10);
    }
}

// rculist用lookupベンチマーク（read-only）
uint64
rculist_bench_lookup(struct rculist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        int key = simple_rand() % SETUP_ELEMENTS;
        rculist_lookup(list, key);
    }
    return 0;
}

// rculist用mixedベンチマーク（read/write混合）
uint64
rculist_bench_mixed(struct rculist *list, int cnt)
{
    int i;
    int threshold = READ_RATIO;

    for(i = 0; i < cnt; i++){
        int r = simple_rand() % 100;
        if(r < threshold) {
            int key = simple_rand() % SETUP_ELEMENTS;
            rculist_lookup(list, key);
        } else {
            int key = SETUP_ELEMENTS + i;
            rculist_insert(list, key, key*10);
        }
    }
    return 0;
}

// ============================================
// sleeplist用ベンチマーク関数
// ============================================

uint64
sleeplist_bench_insert(struct sleeplist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        sleeplist_insert(list, i, i*10);
    }
    return 0;
}

// sleeplist用lookupベンチマーク（read-only）
uint64
sleeplist_bench_lookup(struct sleeplist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        int key = simple_rand() % SETUP_ELEMENTS;
        sleeplist_lookup(list, key);
    }
    return 0;
}

// sleeplist用mixedベンチマーク（read/write混合）
uint64
sleeplist_bench_mixed(struct sleeplist *list, int cnt)
{
    int i;
    int threshold = READ_RATIO;

    for(i = 0; i < cnt; i++){
        int r = simple_rand() % 100;
        if(r < threshold) {
            int key = simple_rand() % SETUP_ELEMENTS;
            sleeplist_lookup(list, key);
        } else {
            int key = SETUP_ELEMENTS + i;
            sleeplist_insert(list, key, key*10);
        }
    }
    return 0;
}

// ============================================
// spinlist用ベンチマーク関数
// ============================================

uint64
spinlist_bench_insert(struct spinlist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        spinlist_insert(list, i, i*10);
    }
    return 0;
}

// spinlist用セットアップ
static void
spinlist_bench_setup(struct spinlist *list)
{
    int i;
    for(i = 0; i < SETUP_ELEMENTS; i++){
        spinlist_insert(list, i, i*10);
    }
}

// spinlist用lookupベンチマーク（read-only）
uint64
spinlist_bench_lookup(struct spinlist *list, int cnt)
{
    int i;
    for(i = 0; i < cnt; i++){
        int key = simple_rand() % SETUP_ELEMENTS;
        spinlist_lookup(list, key);
    }
    return 0;
}

// spinlist用mixedベンチマーク（read/write混合）
uint64
spinlist_bench_mixed(struct spinlist *list, int cnt)
{
    int i;
    int threshold = READ_RATIO;

    for(i = 0; i < cnt; i++){
        int r = simple_rand() % 100;
        if(r < threshold) {
            int key = simple_rand() % SETUP_ELEMENTS;
            spinlist_lookup(list, key);
        } else {
            int key = SETUP_ELEMENTS + i;
            spinlist_insert(list, key, key*10);
        }
    }
    return 0;
}

// ============================================
// システムコール実装
// ============================================

// op: 0=insert, 1=lookup, 2=mixed
// cnt: 操作回数
// listtype: 0=rwlist, 1=rculist, 2=sleeplist
// 注: マルチスレッド対応はユーザー空間でfork()を使用
uint64
sys_listbench(void)
{
    int op, cnt, listtype;
    int need_setup = 0;

    argint(0, &op);
    argint(1, &cnt);
    argint(2, &listtype);
    
    if(op < 0 || op > 2 || cnt < 0 || listtype < 0 || listtype > 3)
        return -1;

    // lookup/mixed用のセットアップ（必要な場合のみ）
    // フラグチェックのみをスピンロックで保護、実際のセットアップはロック外で実行
    if(op == 1 || op == 2) {
        acquire(&init_lock);
        if(listtype == 0 && !rwlist_setup_done){
            rwlist_setup_done = 1;
            need_setup = 1;
        } else if(listtype == 1 && !rculist_setup_done){
            rculist_setup_done = 1;
            need_setup = 1;
        } else if(listtype == 2 && !sleeplist_setup_done){
            sleeplist_setup_done = 1;
            need_setup = 1;
        } else if(listtype == 3 && !spinlist_setup_done){
            spinlist_setup_done = 1;
            need_setup = 1;
        }
        release(&init_lock);

        // スピンロックを解放してからセットアップ実行
        // 各リストの内部ロックで保護される
        if(need_setup) {
            if(listtype == 0){
                rwlist_bench_setup(&rwlist_bench);
            } else if(listtype == 1){
                rculist_bench_setup(&rculist_bench);
            } else if(listtype == 2){
                // sleeplistはsleeplockを直接使用してセットアップ
                acquiresleep(&sleeplist_bench.lock);
                for(int i = 0; i < SETUP_ELEMENTS; i++){
                    struct listnode *node = (struct listnode *)kalloc();
                    if(node != 0) {
                        node->key = i;
                        node->value = i * 10;
                        node->next = sleeplist_bench.head;
                        sleeplist_bench.head = node;
                    }
                }
                releasesleep(&sleeplist_bench.lock);
            } else if(listtype == 3){
                spinlist_bench_setup(&spinlist_bench);
            }
        }
    }

    // ベンチマーク実行
    if(listtype == 0) {
        switch(op){
            case 0: rwlist_bench_insert(&rwlist_bench, cnt); break;
            case 1: rwlist_bench_lookup(&rwlist_bench, cnt); break;
            case 2: rwlist_bench_mixed(&rwlist_bench, cnt); break;
        }
    } else if(listtype == 1) {
        switch(op){
            case 0: rculist_bench_insert(&rculist_bench, cnt); break;
            case 1: rculist_bench_lookup(&rculist_bench, cnt); break;
            case 2: rculist_bench_mixed(&rculist_bench, cnt); break;
        }
    } else if(listtype == 2) {
        switch(op){
            case 0: sleeplist_bench_insert(&sleeplist_bench, cnt); break;
            case 1: sleeplist_bench_lookup(&sleeplist_bench, cnt); break;
            case 2: sleeplist_bench_mixed(&sleeplist_bench, cnt); break;
        }
    } else if(listtype == 3) {
        switch(op){
            case 0: spinlist_bench_insert(&spinlist_bench, cnt); break;
            case 1: spinlist_bench_lookup(&spinlist_bench, cnt); break;
            case 2: spinlist_bench_mixed(&spinlist_bench, cnt); break;
        }
    }

    return 0;
}