#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    printf("test\n");
    printf("mygetpid: %d\n", getpid());
    uint64 val = 0;
    changepointer(&val);
    printf("new val: %ld\n", val);
    exit(0);
}