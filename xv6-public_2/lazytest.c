#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

#define PROT_READ      0x1
#define PROT_WRITE     0x2
#define MAP_ANONYMOUS  0x1

int main(void)
{
  int size = 4096;
  char *addr = (char*)mmap(0, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS, -1, 0);

  if((int)addr == -1){
    printf(1, "mmap failed\n");
    exit();
  }

  // MAP_POPULATE 없이 접근 → page fault 발생 → trap에서 처리되어야 함
  addr[0] = 'L';
  addr[1] = 'a';
  addr[2] = 'z';
  addr[3] = 'y';
  addr[4] = '\0';

  printf(1, "mmap lazy message: %s\n", addr);

  exit();
}
