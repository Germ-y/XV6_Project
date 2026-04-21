#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

#define PROT_READ      0x1
#define PROT_WRITE     0x2
#define MAP_ANONYMOUS  0x1

int
main(void)
{
  int size = 4096;
  char *addr = (char*)mmap(0, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS, -1, 0);

  if((int)addr == -1){
    printf(1, "mmap failed\n");
    exit();
  }

  addr[0] = 'X';
  addr[1] = '\0';
  printf(1, "before munmap: %s\n", addr);

  if(munmap((uint)addr, size) < 0){
    printf(1, "munmap failed\n");
    exit();
  }

  //접근 시 trap 발생해야 함
  printf(1, "after munmap access: %c\n", addr[0]);  //page fault

  exit();
}
