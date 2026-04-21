#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"
#include "mmu.h"

#define PROT_READ     0x1
#define PROT_WRITE    0x2
#define MAP_ANONYMOUS 0x1
#define MAP_POPULATE  0x2

int main(void)
{
  int pagesize = 4096;
  int before, after;
  char *addr;

  printf(1, "\n===== [ANONYMOUS] mmap 테스트 시작 =====\n");

  before=freemem();
  printf(1,"freemem (before): %d\n", before);

  // ANONYMOUS + POPULATE 테스트
  addr=(char*) mmap(0, pagesize*2, PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_POPULATE, -1, 0);
  if (addr==(char*) 0){
    printf(1,"mmap failed (ANONYMOUS)\n");
    exit();
  }

  addr[0]='A';
  addr[pagesize]='B';
  printf(1, "written: %c %c\n", addr[0], addr[pagesize]);

  after= freemem();
  printf(1, "freemem (after): %d (약 2개 free)\n",after);

  if (munmap((uint)addr)!=1){
    printf(1,"munmap failed\n");
  }
  else{
    printf(1, "munmap success\n");
  }
  printf(1, "freemem (after unmap): %d\n",freemem());

  printf(1, "\n===== [FILEMAP] mmap 테스트 시작 =====\n");

  int fd=open("README",O_RDONLY);
  if (fd<0) {
    printf(1,"open 실패\n");
    exit();
  }

  // FILE MAP + MAP_POPULATE 테스트
  char *faddr=(char*) mmap(0, pagesize*2, PROT_READ,MAP_POPULATE, fd, 0);
  if (faddr==(char*)0) {
    printf(1,"mmap failed (FILEMAP populate)\n");
    close(fd);
    exit();
  }

  printf(1,"README 첫 글자: %c\n", faddr[0]);
  munmap((uint)faddr);

  // FILE MAP (lazy)
  char *lazy=(char*) mmap(pagesize*4, pagesize*2, PROT_READ,0, fd, 0);
  printf(1, "lazy mapping-page fault\n");
  char ch=lazy[0];
  printf(1, "페이지 폴트 후 첫 글자: %c\n", ch);
  munmap((uint)lazy);
  close(fd);

  printf(1, "\n===== [FORK] 테스트 시작 =====\n");

  char *fmap=(char*) mmap(0, pagesize*2, PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_POPULATE, -1, 0);
  fmap[0]='Z';

  int pid=fork();
  if (pid==0) {
    // child
    printf(1,"mmap 상속 확인: %c\n", fmap[0]);
    exit();
  }
  else {
    wait();
    munmap((uint)fmap);
  }
  exit();
}
