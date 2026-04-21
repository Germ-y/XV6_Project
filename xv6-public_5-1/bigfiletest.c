#include "types.h"
#include "stat.h"
#include "fcntl.h"
#include "user.h"

#define SIZE (8 * 1024 * 1024)  // 8MB
#define CHUNK 512               // 한번에 쓸 크기 (디스크 block 크기)

int memcmp(const void *s1, const void *s2, uint n) {
  const uchar *p1 = s1, *p2 = s2;
  for (uint i = 0; i < n; i++) {
    if (p1[i] != p2[i])
      return p1[i] - p2[i];
  }
  return 0;
}

int
main(void)
{
  int fd, i;
  char buf[CHUNK];

  // buf를 반복적인 값으로 채움
  for (i = 0; i < CHUNK; i++)
    buf[i] = i % 256;

  // 파일 생성 및 open
  fd = open("bigfile", O_CREATE | O_RDWR);
  if (fd < 0) {
    printf(1, "file create failed\n");
    exit();
  }

  // 총 8MB write
  for (i = 0; i < SIZE / CHUNK; i++) {
    if (write(fd, buf, CHUNK) != CHUNK) {
      printf(1, "write failed at block %d\n", i);
      exit();
    }
  }

  close(fd);

  // 읽기 테스트
  fd = open("bigfile", O_RDONLY);
  if (fd < 0) {
    printf(1, "file reopen failed\n");
    exit();
  }

  for (i = 0; i < SIZE / CHUNK; i++) {
    char rbuf[CHUNK];
    if (read(fd, rbuf, CHUNK) != CHUNK) {
      printf(1, "read failed at block %d\n", i);
      exit();
    }
    if (memcmp(buf, rbuf, CHUNK) != 0) {
      printf(1, "data mismatch at block %d\n", i);
      exit();
    }
  }

  printf(1, "bigfile test: passed!\n");
  close(fd);
  exit();
}
