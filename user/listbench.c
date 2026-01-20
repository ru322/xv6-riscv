#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  printf("Starting RWList benchmark...\n");
  
  // システムコールを呼び出してカーネル内でリストテストを実行
  int result = listbench(0, 10000000); // 操作0（挿入）、10000要素
  
  printf("%d", result);
  
  exit(0);
}
