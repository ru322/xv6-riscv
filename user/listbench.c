#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int cnt = 10000000;
  int rwlist_result, rculist_result, sleeplist_result;
  // sleeplistベンチマーク
  sleeplist_result = listbench(0, cnt, 2);
  printf("sleeplist insert %d elements: %d ticks\n", cnt, sleeplist_result);

  // rwlistベンチマーク (listtype=0)
  rwlist_result = listbench(0, cnt, 0);
  printf("rwlist insert %d elements: %d ticks\n", cnt, rwlist_result);

  // rculistベンチマーク (listtype=1)
  rculist_result = listbench(0, cnt, 1);
  printf("rculist insert %d elements: %d ticks\n", cnt, rculist_result);

  exit(0);
}
