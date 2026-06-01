#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MB (1024 * 1024)
#define PGSIZE 4096

int main(int argc, char *argv[]) {
    int pid = getpid();
    printf("Offender started (pid=%d), attempting to fork & malloc...\n", pid);

    // 1. 父进程先申请 10MB 内存 (触发 Lazy Allocation 登记)
    char *mem = sbrk(10 * MB);
    if(mem == (char*)-1){
        printf("Initial sbrk(10MB) failed\n");
        exit(1);
    }

    // 2. 循环 fork 多个子进程，制造巨大的内存压力
    for(int i = 1; i <= 15; i++) { 
        int child_pid = fork();
        
        if(child_pid < 0) {
            printf("fork failed!\n");
            break;
        }
        
        if(child_pid == 0) {
            // ----- 这里是子进程逻辑 -----
            printf("Child %d (pid=%d) started, write to memory...\n", i, getpid());

            // 写入父进程申请的内存，强制触发 COW (写时复制) 分配物理页
            for(int j = 0; j < 10 * MB; j += PGSIZE) {
                mem[j] = (char)i; // 按页步进写入，确保每一页都触发缺页
            }

            // 特意让第 10 个子进程去申请极其庞大的内存，触发 OOM 拦截
            if(i == 10) {
                char *more_mem = sbrk(50 * MB);
                if(more_mem != (char*)-1) {
                    // 疯狂写入，触发 Lazy Allocation 分配，直到物理页彻底用光
                    for(int j = 0; j < 50 * MB; j += PGSIZE) {
                        more_mem[j] = 'X';
                    }
                }
            }

            // 子进程挂起一段时间，不要立刻退出，保持对物理内存的占有
            sleep(100); 
            exit(0);
        } else {
            // 父进程稍微让出一点 CPU 时间，让子进程跑起来
            sleep(1);
        }
    }

    // 父进程等待所有子进程结束 (有的子进程会被内核的 OOM 机制强行 killed)
    for(int i = 0; i < 15; i++) {
        wait(0);
    }

    printf("Stress test completed. Surviving processes finished.\n");
    exit(0);
}