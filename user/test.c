#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    printf("test\n");
    printf("mygetpid: %d\n", getpid());
    exit(0);
}