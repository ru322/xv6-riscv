#include "kernel/types.h" // 
#include "kernel/stat.h"
#include "user/user.h"
int main(int argc, char *argv[]){

    int PtoC[2];
    int CtoP[2];
    char buf[1];
    int pid;

    pipe(PtoC);
    pipe(CtoP);
    pid = fork();
    if(pid < 0){
        fprintf(2, "error: fork error\n");
        exit(1);
    }
    if(pid == 0){
        //子プロセス
        // p[0]: read, p[1]: write
        close(PtoC[1]);
        close(CtoP[0]);
        if(read(PtoC[0], buf, 1) > 0){
            fprintf(2, "%d: received ping\n", getpid());
            write(CtoP[1], buf, 1); 
        }
        close(PtoC[0]);
        close(CtoP[1]);
        exit(0);
    }
    else{
        //親プロセス

        close(PtoC[0]);
        close(CtoP[1]);
        buf[0] = 'p';
        write(PtoC[1], buf, 1);
        if(read(CtoP[0], buf, 1) > 0){
            fprintf(2, "%d: received pong\n", getpid());
        }
        close(PtoC[1]);
        close(CtoP[0]);
        wait(0);
        exit(0);
    }
    return 0;
}