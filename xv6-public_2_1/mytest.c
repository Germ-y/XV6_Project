#include "types.h"
#include "stat.h"
#include "user.h"

#define NUM_PROCS 5

// 멀티 프로세스 테스트
void multi_test(int parent_pid,int change_val) {
    int nice_val;
    setnice(parent_pid, change_val);
    nice_val=getnice(parent_pid);
    printf(1, "Current nice: %d (By Child %d)\n",nice_val,getpid());
}

int main() {
        int nice_value;
        int pid=getpid();

        // getnice 테스트
        printf(1,"\n==getnice() test==\n");
        nice_value=getnice(pid);
        if (nice_value==-1){
                printf(1,"getnice failed\n");
        }
        else{
                printf(1,"Process ID: %d\n",pid);
                printf(1,"Initial nice value: %d\n",nice_value);
        }

        // setnice 테스트
        printf(1,"\n==setnice() test==\n");
        if (setnice(pid,15)==0){
                nice_value=getnice(pid);
                printf(1,"Process ID: %d\n",pid);
                printf(1,"New nice value: %d\n",nice_value);
        }
        else{
                printf(1,"setnice failed\n");
        }

        // ps 테스트
        // ps(0) 테스트
        printf(1, "\n==ps(0) test==\n");
        ps(0);

        // ps(특정번호) 테스트
        printf(1,"\n==ps(PID) test==\n");
        ps(pid);

        printf(1, "\n==Multi-process test==\n");
        int i;
        for (i=0; i<NUM_PROCS; i++) {
            int child_pid=fork();
            if (child_pid==0) {
                multi_test(pid,i);
                exit();
            }
        }

        for (i = 0; i < NUM_PROCS; i++) {
            wait();
        }

        printf(1, "\n==ps(0) after multi-process test==\n");
        ps(0);

        // 예외 테스트
        // 예외 1: 범위 밖 nice 값
        printf(1,"\n==exception test 1: range over setnice(0~39)==\n");
        printf(1,"=setnice(pid,45)=\n");
        printf(1,"=Before failed setnice=\n");
        printf(1,"Process ID: %d\n",pid);
        printf(1,"Nice value: %d\n",nice_value);

        printf(1,"\n==setnice() exception test==\n");
        if (setnice(pid,45)==0){
                nice_value=getnice(pid);
                printf(1,"Process ID: %d\n",pid);
                printf(1,"New nice value: %d\n",nice_value);
        }
        else{
                printf(1,"setnice failed\n");
        }
        printf(1,"\n=After failed setnice=\n");
        printf(1,"Process ID: %d\n",pid);
        printf(1,"Nice value: %d\n",getnice(pid));

        printf(1,"\n=setnice(pid,-1)=\n");
        printf(1,"=Before failed setnice=\n");
        printf(1,"Process ID: %d\n",pid);
        printf(1,"Nice value: %d\n",nice_value);

        printf(1,"\n==setnice() exception test==\n");
        if (setnice(pid,-1)==0){
                nice_value=getnice(pid);
                printf(1,"Process ID: %d\n",pid);
                printf(1,"Nice value: %d\n",nice_value);
        }
        else{
                printf(1,"setnice failed\n");
        }
        printf(1,"\n=After failed setnice=\n");
        printf(1,"Process ID: %d\n",pid);
        printf(1,"Nice value: %d\n",getnice(pid));

        // 예외 2: 가짜 PID 9999
        printf(1,"\n==exception test 2: fake PID==\n");
        int fake_pid=9999;

        // getnice 예외 테스트
        printf(1,"\n==getnice() exception test==\n");
        nice_value=getnice(fake_pid);
        if (nice_value==-1){
                printf(1,"getnice failed\n");
        }
        else{
                printf(1,"Process ID: %d\n",fake_pid);
                printf(1,"Initial nice value: %d\n",nice_value);
        }

        // setnice 예외 테스트
        printf(1,"\n==setnice() exception test==\n");
        if (setnice(fake_pid,15) == 0) {
                printf(1,"Process ID:%d\n",fake_pid);
                printf(1,"New nice value: %d\n",nice_value);
        }
        else {
                printf(1,"setnice failed\n");
        }

        // ps 예외 테스트
        printf(1,"\n==ps() exception test==\n");
        ps(fake_pid);

        exit();
}
