#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PGSIZE 4096

int
main(int argc, char *argv[])
{
  int pid = getpid();
  int num_pages = 10; 
  char *buf;

  buf = malloc(num_pages * PGSIZE);
  if (buf == 0) {
    printf("dummy_work: malloc failed\n");
    exit(1);
  }

  printf("\n[Dummy Work] Started! PID: %d\n", pid);
  printf("[Dummy Work] Base address: 0x%p\n", buf);
  printf("\n\n");

  unsigned int dummy_mask = 0;
  pgaccess(buf, num_pages, &dummy_mask);

  int counter = 0;

  while(1) {

    buf[2 * PGSIZE] = 'A';

    if (counter % 10 == 0) {
      buf[5 * PGSIZE] = 'B';
    }

    if (counter % 50 == 0) {
      buf[8 * PGSIZE] = 'C';
    }

    counter++;
    
    // 稍微睡一会儿 (1个 tick)，防止死循环把单核 CPU 完全占满卡死 xv6
    sleep(1); 
  }

  exit(0);
}