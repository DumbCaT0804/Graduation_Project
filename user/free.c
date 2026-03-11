// user/free.c
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  struct memstat m;

  if(meminfo(&m) < 0) {
    printf("free: meminfo failed\n");
    exit(1);
  }

  printf("Total memory:     %d KB\n", m.total_bytes / 1024);
  printf("Allocated memory: %d KB\n", m.allocated_bytes / 1024);
  printf("Free memory:      %d KB\n", m.free_bytes / 1024);

  exit(0);
}