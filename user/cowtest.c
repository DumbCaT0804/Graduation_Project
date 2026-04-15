#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// 验证基本的数据隔离性 (COW 是否触发)
void test_isolation() {
    printf("Test 1: Memory isolation and deep copy...\n");
    
    // 申请一页内存并赋初值
    int *shared_page = (int*)sbrk(4096);
    *shared_page = 114514;

    int pid = fork();
    if (pid < 0) {
        printf("[FAILED] fork failed!\n");
        exit(1);
    }

    if (pid == 0) {
        // 子进程
        // 1. 读操作：不应该触发 COW
        if (*shared_page != 114514) {
            printf("[FAILED] Child read wrong initial value.\n");
            exit(1);
        }
        
        // 2. 写操作：触发 Store Page Fault，内核进行 COW 深拷贝
        *shared_page = 1919810;
        
        // 3. 再次读操作：验证写操作是否成功落入新分配的物理页
        if (*shared_page != 1919810) {
            printf("[FAILED] Child read wrong written value.\n");
            exit(1);
        }
        exit(0);
    } else {
        // 父进程
        wait(0); // 等待子进程执行完毕
        
        // 4. 验证父进程的数据没有被子进程的写入污染
        if (*shared_page != 114514) {
            printf("[FAILED] Parent's memory was overwritten! COW isolation failed.\n");
            exit(1);
        }
        printf("[OK] Test 1 passed! COW correctly isolated memory.\n");
    }
}

// 验证引用计数和物理内存不被过度消耗
void test_ref_count() {
    printf("\nTest 2: Reference counting and memory limits...\n");
    
    // 申请 20MB 内存 (这在 xv6 128MB 的物理内存中占据了相当大的比例)
    // 注意：结合了 Lazy Allocation 后，这里的 sbrk 是空头支票
    uint64 alloc_size = 20 * 1024 * 1024;
    char *big_mem = sbrk(alloc_size);
    
    // 强制触发 Lazy Allocation，让这 20MB 真正分配物理页
    for(int i = 0; i < alloc_size; i += 4096) {
        big_mem[i] = 'X'; 
    }
    printf("Allocated and faulted 20MB of physical memory.\n");

    // 连续 fork 5 个子进程
    // 如果没有 COW，5 * 20MB = 100MB，加上系统原本的开销，极大概率会直接 OOM 导致 fork 失败
    // 如果有 COW，只复制页表，秒级成功。引用计数会变为 6 (父 + 5个子)
    int n = 5;
    for (int i = 0; i < n; i++) {
        int pid = fork();
        if (pid < 0) {
            printf("[FAILED] fork failed! Out of memory. COW is not saving memory.\n");
            exit(1);
        }
        if (pid == 0) {
            // 子进程：只做只读访问，不触发深拷贝
            if (big_mem[0] != 'X' || big_mem[alloc_size - 4096] != 'X') {
                printf("[FAILED] Child data corrupted.\n");
            }
            exit(0); // 退出时触发 uvmunmap 和 kfree，验证引用计数是否正确递减
        }
    }

    // 父进程等待所有子进程退出
    for (int i = 0; i < n; i++) {
        wait(0);
    }

    // 释放内存，验证最后一次 kfree 是否能正确将页面放回 freelist 且不 panic
    sbrk(-alloc_size);

    printf("[OK] Test 2 passed! Memory shared properly and freed correctly.\n");
}

int main(int argc, char *argv[]) {
    printf("\n=== Starting COW Tests ===\n\n");
    
    test_isolation();
    test_ref_count();
    
    printf("\n=== ALL COW TESTS PASSED! ===\n");
    exit(0);
}