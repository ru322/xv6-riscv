#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static void
usage(void)
{
  fprintf(2, "usage: rcudemo [new_value]\n");
}

int
main(int argc, char *argv[])
{
  if(argc == 1){
    int v = rcuget();
    printf("rcudemo: value %d\n", v);
    exit(0);
  }

  if(argc == 2){
    int newv = atoi(argv[1]);
    int oldv = rcuget();
    rcuset(newv);
    int nowv = rcuget();
    printf("rcudemo: %d -> %d (now %d)\n", oldv, newv, nowv);
    exit(0);
  }

  usage();
  exit(1);
}
