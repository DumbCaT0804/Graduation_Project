#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PGSIZE 4096

int
main(int argc, char *argv[])
{
  char *buf;
  unsigned int abits; // 用于接收访问位图，假设我们测试不超过 32 个页面
  int num_pages = 32;

  printf("pgaccess test starting...\n");

  // 1. 分配 32 个页面的连续内存
  buf = malloc(num_pages * PGSIZE);
  if (buf == 0) {
    printf("pgaccess test failed: malloc error\n");
    exit(1);
  }

  unsigned int dummy_abits = 0;
  pgaccess(buf, num_pages, &dummy_abits);
  // 2. 故意访问（读/写）几个特定的页面
  // 按照硬件机制，这会触发对应页表项的 PTE_A 位置 1
  // 我们这里访问第 1 页、第 5 页和第 30 页（索引从 0 开始）
  buf[1 * PGSIZE] = 'A';
  buf[5 * PGSIZE] = 'B';
  buf[30 * PGSIZE] = 'C';

  // 3. 调用我们新增的系统调用，获取访问状态位图
  abits = 0;
  if (pgaccess(buf, num_pages, &abits) < 0) {
    printf("pgaccess test failed: sys_pgaccess returned error\n");
    exit(1);
  }

  // 4. 验证返回的位图是否符合预期
  // 预期第 1、5、30 位被置为 1
  unsigned int expected_mask = (1 << 1) | (1 << 5) | (1 << 30);

  if (abits == expected_mask) {
    printf("pgaccess test OK!\n");
  } else {
    printf("pgaccess test FAILED: expected bitmask 0x%x, but got 0x%x\n", expected_mask, abits);
  }

  // 释放内存并退出
  free(buf);
  exit(0);
}