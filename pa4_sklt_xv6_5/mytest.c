#include "types.h"
#include "stat.h"
#include "user.h"

int
main(void)
{
  int page_count = 1300; // 약 1.2MB, PHYSTOP이 1MB라면 부족함 유도 가능
  char *buf = sbrk(page_count * 4096);

  // 🔹 스왑 아웃 유도: 모든 페이지에 접근
  for (int i = 0; i < page_count * 4096; i += 4096) {
    buf[i] = i % 256;
  }

  printf(1, "[TEST] 초기 접근 완료, 스왑 아웃이 발생했을 수 있음\n");

  // 🔹 스왑 인 유도: 이전에 접근한 페이지 재접근
  for (int i = 0; i < page_count * 4096; i += 4096) {
    buf[i] += 1;  // 다시 접근하여 스왑 인 발생 기대
  }

  printf(1, "[TEST] 재접근 완료, 스왑 인이 발생했을 수 있음\n");

  exit();
}
