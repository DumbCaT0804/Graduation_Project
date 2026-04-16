#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

#define PGSIZE 4096

// mmap 的标志位与权限（需与内核保持一致）
#define PROT_NONE       0x0
#define PROT_READ       0x1
#define PROT_WRITE      0x2
#define MAP_SHARED      0x01
#define MAP_PRIVATE     0x02

// 声明我们自定义的 mmap 和 munmap 系统调用接口
void *mmap(void *addr, int length, int prot, int flags, int fd, int offset);
int munmap(void *addr, int length);

int main(void) {
    printf("\n=== Starting mmap/munmap Tests ===\n");

    int fd;
    char *filename = "test_mmap.txt";
    char *mapped_mem;

    // 1. 创建并初始化一个文件
    printf("1. Creating test file...\n");
    fd = open(filename, O_CREATE | O_RDWR);
    if (fd < 0) {
        printf("Error: Cannot create file.\n");
        exit(1);
    }
    // 写入初始数据
    char initial_data[] = "Hello xv6 mmap!\n";
    write(fd, initial_data, sizeof(initial_data));
    close(fd);

    // 2. 使用 mmap 映射该文件到内存
    printf("2. Mapping file to memory (MAP_SHARED)...\n");
    fd = open(filename, O_RDWR);
    
    // 调用 mmap：长度 1 页，读写权限，共享映射
    mapped_mem = mmap(0, PGSIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    
    if ((uint64)mapped_mem == (uint64)-1 || mapped_mem == 0) {
        printf("[FAILED] mmap returned invalid address.\n");
        exit(1);
    }
    printf("   Mapped to virtual address: %p\n", mapped_mem);

    // 3. 测试懒加载读取：不调用 read，直接读取内存
    // 这一步会触发 usertrap -> mmap_alloc -> readi
    printf("3. Reading from mapped memory...\n");
    if (mapped_mem[0] != 'H' || mapped_mem[1] != 'e') {
        printf("[FAILED] Memory read incorrect. Got: %c%c\n", mapped_mem[0], mapped_mem[1]);
        exit(1);
    }
    printf("   [OK] Data read directly from memory matches file!\n");

    // 4. 测试脏页回写：直接修改内存
    printf("4. Modifying memory to trigger dirty page write-back...\n");
    // 将 "Hello" 改为 "SUPER"
    mapped_mem[0] = 'S';
    mapped_mem[1] = 'U';
    mapped_mem[2] = 'P';
    mapped_mem[3] = 'E';
    mapped_mem[4] = 'R';
    
    // 5. 解除映射
    printf("5. Unmapping memory...\n");
    if (munmap(mapped_mem, PGSIZE) < 0) {
        printf("[FAILED] munmap error.\n");
        exit(1);
    }

    // 6. 验证磁盘文件是否被更改
    printf("6. Verifying disk file content...\n");
    char buf[16];
    // 此时 fd 还在，将指针移回开头并读取
    close(fd); 
    fd = open(filename, O_RDONLY); // 重新打开以重置读写指针
    
    int n = read(fd, buf, 15);
    buf[n] = '\0';
    
    printf("   File content on disk: %s\n", buf);
    
    if (buf[0] == 'S' && buf[1] == 'U') {
        printf("   [OK] Dirty page successfully written back to disk!\n");
    } else {
        printf("   [FAILED] File on disk was NOT updated.\n");
        exit(1);
    }

    close(fd);
    printf("\n=== ALL MMAP TESTS PASSED! ===\n");
    exit(0);
}