#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

#define PROT_READ      0x1
#define PROT_WRITE     0x2
#define MAP_ANONYMOUS  0x1
#define MAP_POPULATE   0x2

int
main(void)
{
  int size = 4096; // 1 page
  char *addr = (char*)mmap(0, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_POPULATE, -1, 0);

  if((int)addr == -1){
    printf(1, "mmap failed\n");
    exit();
  }

  // 테스트: 메모리 쓰기
  addr[0] = 'H';
  addr[1] = 'i';
  addr[2] = '!';
  addr[3] = '\0';

  // 테스트: 메모리 읽기
  printf(1, "mmap addr: %x, message: %s\n", addr, addr);

  exit();
}
