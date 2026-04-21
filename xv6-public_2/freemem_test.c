#include "types.h"
#include "user.h"

int
main(void)
{
  int free_pages = freemem();
  printf(1, "Free pages: %d\n", free_pages);
  exit();
}
