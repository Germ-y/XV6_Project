#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"
#include "mmu.h"

#define PROT_READ    0x1
#define PROT_WRITE   0x2
#define MAP_ANONYMOUS 0x1
#define MAP_POPULATE  0x2

int
main(void)
{
  int pagesize = 4096;
  int length = pagesize * 3; // 3페이지 할당
  int before, after_mmap, after_munmap;
  char *addr;

  before = freemem();
  printf(1, "[1] freemem before mmap: %d\n", before);

  addr = (char*)mmap(0x1000, length, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
  if (addr == (char*)-1){
    printf(1, "mmap failed\n");
    exit();
  }

  after_mmap = freemem();
  printf(1, "[2] freemem after mmap : %d (expected ↓ by ~3)\n", after_mmap);

  // write test
  addr[0] = 'A';
  addr[pagesize] = 'B';
  addr[2*pagesize] = 'C';
  printf(1, "[3] written values: %c %c %c\n", addr[0], addr[pagesize], addr[2*pagesize]);

  // unmap
  if (munmap((int)addr, length) < 0){
    printf(1, "munmap failed\n");
    exit();
  }

  after_munmap = freemem();
  printf(1, "[4] freemem after munmap: %d (expected ↑ by ~3)\n", after_munmap);

  if (after_munmap == before)
    printf(1, "[5] ✅ freemem restored correctly\n");
  else
    printf(1, "[5] ⚠️  mismatch: expected %d, got %d\n", before, after_munmap);

  exit();
}
