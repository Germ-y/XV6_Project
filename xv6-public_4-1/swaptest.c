#include "param.h"
#include "types.h"
#include "stat.h"
#include "user.h"
#include "fs.h"
#include "fcntl.h"
#include "syscall.h"
#include "traps.h"
#include "memlayout.h"


int main () {
	int a,b;

        char *ptrs[650];

        for (int i=0;i<650;i++) {
          ptrs[i]=malloc(4096);
          if (ptrs[i]==0) {
            printf(1,"malloc failed at i=%d\n",i);
            break;
          }
          ptrs[i][0]=i;
          printf(1,"loop %d\n",i);
        }

        swapstat(&a,&b);
        printf(1,"Swap Read Sectors: %d\n",a);
        printf(1,"Swap Write Sectors: %d\n",b);
        return 0;
}
