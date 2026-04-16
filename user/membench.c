#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

#define MB (1024 * 1024)

// 测试 1：大内存 Fork 性能 (验证 COW)
void bench_cow() {
    printf("\n--- Benchmark 1: Fork with 10MB Heap (COW) ---\n");
    char *mem = sbrk(10 * MB);
    // 强制触发缺页，分配真实物理内存
    for (int i = 0; i < 10 * MB; i += 4096) mem[i] = 'X'; 

    int start_time = uptime();
    for (int i = 0; i < 10; i++) {
        int pid = fork();
        if (pid == 0) exit(0); // 子进程瞬间退出
        else wait(0);
    }
    int end_time = uptime();
    
    printf("10 Forks of 10MB process took: %d ticks\n", end_time - start_time);
    sbrk(-(10 * MB)); // 恢复内存
}

// 测试 2：海量内存分配性能 (验证 Lazy Allocation)
void bench_lazy() {
    printf("\n--- Benchmark 2: Allocate 100MB Memory (Lazy Alloc) ---\n");
    int start_time = uptime();
    
    // 申请 100MB 内存，但不去访问它
    // 原版 xv6 会在这里卡顿很久并分配真实的物理页；优化版瞬间完成
    char *mem = sbrk(100 * MB);
    if ((uint64)mem == (uint64)-1) {
        printf("Failed to allocate 100MB!\n");
        return;
    }
    
    int end_time = uptime();
    printf("sbrk(100MB) took: %d ticks\n", end_time - start_time);
    sbrk(-(100 * MB));
}

// 测试 3：文件读取性能 (验证 mmap vs read)
void bench_mmap() {
    printf("\n--- Benchmark 3: File I/O (mmap) ---\n");
    char *filename = "bench.txt";
    int fd = open(filename, O_CREATE | O_RDWR);
    
    // 写入 1MB 假数据
    char buf[512];
    memset(buf, 'A', 512);
    for (int i = 0; i < 2048; i++) write(fd, buf, 512);
    close(fd);

    // 测试常规 read
    fd = open(filename, O_RDONLY);
    int start_read = uptime();
    for (int i = 0; i < 2048; i++) read(fd, buf, 512);
    int end_read = uptime();
    close(fd);
    printf("Regular read() 1MB took: %d ticks\n", end_read - start_read);

    
    fd = open(filename, O_RDONLY);
    int start_mmap = uptime();
    char *mapped = mmap(0, MB, 1, 2, fd, 0); // PROT_READ, MAP_PRIVATE
    // 读取内存触发缺页
    int sum = 0;
    for (int i = 0; i < MB; i += 4096) {
        sum += mapped[i]; 
    }
    
    // 核心欺骗技巧：用 if 随便判断一下 sum，告诉编译器“我用到它了，别给我删了！”
    if (sum == -114514) {
        printf(" ");
    }
    
    int end_mmap = uptime();
    munmap(mapped, MB);
    close(fd);
    printf("mmap() 1MB took: %d ticks\n", end_mmap - start_mmap);
    
}

int main(void) {
    printf("\n====== Starting xv6 Memory Benchmark ======\n");
    bench_cow();
    bench_lazy();
    bench_mmap();
    printf("====== Benchmark Complete ======\n\n");
    exit(0);
}