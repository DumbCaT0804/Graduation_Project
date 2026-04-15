// user/frag.c
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
  struct fraginfo info;

  if (fraginfo(&info) < 0) {
    printf("fraginfo syscall failed\n");
    exit(1);
  }

  printf("\n=== xv6 Memory Fragmentation Report ===\n");
  printf("Total Free Memory: %l KB (%l pages)\n", info.total_free_pages * 4, info.total_free_pages);
  printf("Contiguous Blocks: %l\n", info.num_blocks);
  printf("Max Block Size:    %l KB (%l pages)\n", info.max_block_size * 4, info.max_block_size);

  if (info.total_free_pages > 0) {
    // 放大100倍以计算百分比 (避免浮点运算)
    uint64 degree = (info.num_blocks * 100) / info.total_free_pages;
    printf("Fragmentation Degree: %l%%\n", degree);
    
    // 给考研党的小贴士分析
    if (degree > 50) {
      printf("[!] Warning: High external fragmentation! Physical pages are highly scattered.\n");
    } else if (degree < 10) {
      printf("[+] Good: Physical memory is mostly contiguous.\n");
    }
  } else {
    printf("Memory is completely full!\n");
  }
  printf("=======================================\n\n");

  exit(0);
}