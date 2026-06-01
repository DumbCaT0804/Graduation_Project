#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MB (1024 * 1024)

int main(int argc, char *argv[]) {
    printf("Out_of_bounds test (pid=%d) starting...\n", getpid());

    // 使用 sbrk(0) 获取当前堆的末尾地址 (底层 p->sz)
    char *old_sz = sbrk(0);
    printf("Current heap bottom (old_p_sz): %p\n", old_sz);

    printf("Calling sbrk(10MB)...\n");
    // 向上扩展 10MB 空间
    char *new_mem = sbrk(10 * MB);
    if(new_mem == (char*)-1){
        printf("sbrk(10MB) failed\n");
        exit(1);
    }

    // 再次获取堆顶地址，此时 new_sz 应当等于老地址 + 10MB
    char *new_sz = sbrk(0);
    printf("New heap top (p->sz): %p\n", new_sz);

    // 重点来了：我们构造一个非法地址，恰好在 p->sz 之外（+1 字节）
    char *invalid_addr = new_sz + 1;
    printf("Attempting to ACCESS invalid address at %p... (Heap Top + 1Byte)\n", invalid_addr);

    // 【危险操作】向这个尚未申请的、绝对非法的地址写入数据！
    // 这一行一定会触发 CPU 的 Store Page Fault (15号异常)
    // 你的内核 usertrap 应该在这里把它拦住，并标记 p->killed = 1
    *invalid_addr = 'X';

    // 如果程序能打印出下面这句话，说明你的内核防护失败了！
    printf("\n[ERROR] TEST FAILED! Kernel did not trap the out-of-bounds access.\n");

    exit(0);
}