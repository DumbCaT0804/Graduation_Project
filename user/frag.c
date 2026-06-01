// // user/frag.c
// #include "kernel/types.h"
// #include "kernel/stat.h"
// #include "user/user.h"

// int main(int argc, char *argv[]) {
//   struct fraginfo info;

//   if (fraginfo(&info) < 0) {
//     printf("fraginfo syscall failed\n");
//     exit(1);
//   }

//   printf("\n=== xv6 Memory Fragmentation Report ===\n");
//   printf("Total Free Memory: %l KB (%l pages)\n", info.total_free_pages * 4, info.total_free_pages);
//   printf("Contiguous Blocks: %l\n", info.num_blocks);
//   printf("Max Block Size:    %l KB (%l pages)\n", info.max_block_size * 4, info.max_block_size);

//   if (info.total_free_pages > 0) {
//     // 放大100倍以计算百分比 (避免浮点运算)
//     uint64 degree = (info.num_blocks * 100) / info.total_free_pages;
//     printf("Fragmentation Degree: %l%%\n", degree);
    

//     if (degree > 50) {
//       printf("[!] Warning: High external fragmentation! Physical pages are highly scattered.\n");
//     } else if (degree < 10) {
//       printf("[+] Good: Physical memory is mostly contiguous.\n");
//     }
//   } else {
//     printf("Memory is completely full!\n");
//   }
//   printf("=======================================\n\n");

//   exit(0);
// }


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
    // 1. 正确的碎片率定义：(总空闲 - 最大连续) / 总空闲
    // 2. 放大 10000 倍以保留两位小数 (例如真实值是 0.0024，计算结果则为 24)
    uint64 frag_rate_base10000 = ((info.total_free_pages - info.max_block_size) * 10000) / info.total_free_pages;
    
    // 3. 拆分整数部分和小数部分
    uint64 integer_part = frag_rate_base10000 / 100;
    uint64 decimal_part = frag_rate_base10000 % 100;

    // 4. 手动格式化输出浮点数效果
    printf("Fragmentation Rate: %l.", integer_part);
    if (decimal_part < 10) {
      printf("0"); // 处理类似 0.05% 丢失前导零的问题
    }
    printf("%l%%\n", decimal_part);
    
    // 给考研党的小贴士分析 (保持你的有趣设计)
    if (integer_part > 50) {
      printf("[!] Warning: High external fragmentation! Physical pages are highly scattered.\n");
    } else if (integer_part < 10) {
      printf("[+] Good: Physical memory is mostly contiguous.\n");
    }
  } else {
    printf("Memory is completely full!\n");
  }
  printf("=======================================\n\n");

  exit(0);
}