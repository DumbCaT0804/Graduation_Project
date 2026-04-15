#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PGSIZE 4096

int main(void) {
    printf("\n--- Starting Lazy Allocation Tests ---\n");

    // ==========================================
    // 测试 1: 验证 sbrk 是否为“空头支票”
    // ==========================================
    // 尝试申请 100MB 的内存。
    // xv6 的可用物理内存总共只有大约 128MB。
    // 如果是传统的实时分配，这会耗尽物理内存，导致分配失败或极其缓慢。
    // 如果是延迟分配，它只是修改 p->sz，会瞬间成功。
    uint64 alloc_size = 100 * 1024 * 1024;
    char *heap_base = sbrk(alloc_size);

    if (heap_base == (char *)-1) {
        printf("[FAILED] sbrk(100MB) rejected. Lazy allocation is NOT working.\n");
        exit(1);
    }
    printf("[OK] Test 1: sbrk(100MB) succeeded instantly!\n");

    // ==========================================
    // 测试 2: 验证缺页中断与按需分配
    // ==========================================
    // 我们跳跃性地访问刚才申请的 100MB 空间中的几页。
    // 这将触发 Store Page Fault，并由内核按需分配物理页。
    int pages_to_test[] = {0, 10, 1000, 10000};
    int num_tests = 4;
    
    for (int i = 0; i < num_tests; i++) {
        int page_idx = pages_to_test[i];
        char *target_addr = heap_base + page_idx * PGSIZE;

        // 写入数据：触发缺页中断
        *target_addr = 'A';

        // 读出数据：验证页表映射已经建立并且数据正确
        if (*target_addr != 'A') {
            printf("[FAILED] Memory read/write error at page %d!\n", page_idx);
            exit(1);
        }
        printf("[OK] Test 2: Successfully page-faulted and wrote to page %d.\n", page_idx);
    }

    // ==========================================
    // 测试 3: 验证系统调用 (walkaddr 改造)
    // ==========================================
    // 找一个绝对没有被访问过的全新延迟页
    char *sys_buf = heap_base + 20000 * PGSIZE; 
    
    int fd[2];
    pipe(fd);
    
    // 向管道写入测试数据
    write(fd[1], "xv6-lazy", 8);

    // 调用 read 系统调用，将未映射的 sys_buf 传给内核
    // 如果 walkaddr 没改对，这里会直接引发 kernel panic
    int n = read(fd[0], sys_buf, 8);
    
    if (n == 8) {
        sys_buf[8] = '\0'; // 终结符
        printf("[OK] Test 3: System call triggered lazy allocation successfully. Data: %s\n", sys_buf);
    } else {
        printf("[FAILED] System call failed to write to lazy page.\n");
        exit(1);
    }

    printf("\n--- ALL LAZY ALLOCATION TESTS PASSED! ---\n");
    exit(0);
}