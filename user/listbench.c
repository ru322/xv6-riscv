#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// ベンチマークパラメータ
#define DEFAULT_CNT     1000
#define DEFAULT_THREADS 4

// リストタイプ名
static char *listtype_names[] = {"rwlist", "rculist", "sleeplist", "spinlist"};
// 操作タイプ名
static char *op_names[] = {"insert", "lookup", "mixed"};

// RISC-Vのcycleカウンタを読み取る
static inline uint64
rdcycle(void)
{
  uint64 x;
  asm volatile("csrr %0, cycle" : "=r" (x));
  return x;
}

// マルチスレッドでベンチマーク実行（ユーザー空間でfork）
// カーネルのグローバルstaticリストは全プロセスで共有される
uint64
run_benchmark_mt(int op, int cnt, int listtype, int nthreads)
{
  int i;
  int cnt_per_thread = cnt / nthreads;
  uint64 start_cycle = rdcycle();

  // 子プロセスを生成
  for(i = 0; i < nthreads; i++) {
    int pid = fork();
    if(pid < 0) {
      printf("fork failed\n");
      return -1;
    }
    if(pid == 0) {
      // 子プロセス: ベンチマーク実行して終了
      listbench(op, cnt_per_thread, listtype);
      exit(0);
    }
  }

  // 親プロセス: 全ての子プロセスの完了を待機
  for(i = 0; i < nthreads; i++) {
    wait(0);
  }

  uint64 end_cycle = rdcycle();
  return end_cycle - start_cycle;
}

void
run_benchmark(int op, int cnt, int listtype, int nthreads)
{
  uint64 cycles;
  
  if(nthreads == 1) {
    // シングルスレッド
    uint64 start_cycle = rdcycle();
    int ret = listbench(op, cnt, listtype);
    uint64 end_cycle = rdcycle();
    if(ret < 0) {
      printf("Error: %s %s failed\n", listtype_names[listtype], op_names[op]);
      return;
    }
    cycles = end_cycle - start_cycle;
  } else {
    // マルチスレッド（ユーザー空間でfork）
    cycles = run_benchmark_mt(op, cnt, listtype, nthreads);
    if(cycles == (uint64)-1) {
      printf("Error: %s %s failed\n", listtype_names[listtype], op_names[op]);
      return;
    }
  }

  printf("%s %s: cnt=%d, threads=%d, cycles=%ld\n",
         listtype_names[listtype], op_names[op], cnt, nthreads, cycles);
}

int
main(int argc, char *argv[])
{
  int cnt = DEFAULT_CNT;
  int nthreads = DEFAULT_THREADS;
  int op = -1;  // -1 means run all
  int listtype = -1;  // -1 means run all

  // コマンドライン引数のパース
  // Usage: listbench [cnt] [nthreads] [op] [listtype]
  if(argc > 1)
    cnt = atoi(argv[1]);
  if(argc > 2)
    nthreads = atoi(argv[2]);
  if(argc > 3)
    op = atoi(argv[3]);
  if(argc > 4)
    listtype = atoi(argv[4]);

  printf("=== List Benchmark ===");
  printf("\nParameters: cnt=%d, threads=%d\n", cnt, nthreads);
  printf("Operations: 0=insert, 1=lookup(read-only), 2=mixed(80%%read/20%%write)\n");
  printf("List types: 0=rwlist, 1=rculist, 2=sleeplist, 3=spinlist\n\n");

  if(op >= 0 && listtype >= 0) {
    // 指定されたベンチマークのみ実行
    run_benchmark(op, cnt, listtype, nthreads);
  } else if(op >= 0) {
    // 指定された操作を全リストタイプで実行
    for(int lt = 0; lt < 4; lt++) {
      run_benchmark(op, cnt, lt, nthreads);
    }
  } else if(listtype >= 0) {
    // 指定されたリストタイプで全操作を実行
    for(int o = 0; o < 3; o++) {
      run_benchmark(o, cnt, listtype, nthreads);
    }
  } else {
    // 全ベンチマーク実行（指定されたスレッド数で）
    printf("--- Benchmarks (threads=%d) ---\n", nthreads);
    for(int lt = 0; lt < 4; lt++) {
      for(int o = 0; o < 3; o++) {
        run_benchmark(o, cnt, lt, nthreads);
      }
      printf("\n");
    }
  }

  exit(0);
}
