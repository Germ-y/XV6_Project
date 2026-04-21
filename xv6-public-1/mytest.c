#include "types.h"
#include "stat.h"
#include "user.h"

void cpu_use(int loops) {
  volatile int x=0;
  for (int i=0; i<loops*100000; i++) {
    x+=i%7;
  }
}

int main(void) {
  int pids[4];
  int nices[4]={10,15, 25, 30};

  printf(1, "=== CFS 테스트 ===\n");

  printf(1,"\n==개별 프로세스 현황==\n");
  for (int i=0;i<4;i++) {
    pids[i]=fork();
    if(pids[i]==0) {
      setnice(getpid(),nices[i]);
      ps(getpid());
      for (int j=0;j<4;j++) {
        cpu_use(50);
        ps(getpid());
        sleep(2);
      }
      exit();
    }
  }

  sleep(200);
  printf(1,"\n==Final 현황==\n");
  ps(0);
  for (int i=0;i<4;i++) {
    wait();
  }
  exit();
}
