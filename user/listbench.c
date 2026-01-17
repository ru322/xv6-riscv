#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  printf("Starting RWList benchmark...\n");
  
  // システムコールを呼び出してカーネル内でリストテストを実行
  int result = listtest();
  
  if(result == 0) {
    printf("RWList benchmark completed successfully!\n");
  } else {
    printf("RWList benchmark failed with error: %d\n", result);
  }
  
  exit(0);
}
