#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

extern struct proc proc[NPROC];
struct fraginfo;

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64 sys_sbrk(void) {
  int n;
  argint(0, &n);
  
  struct proc *p = myproc();
  uint64 addr = p->sz; // 记录旧的堆顶地址，作为系统调用的返回值

  // 轻量化改造：如果是申请内存，仅增加进程虚拟地址空间的记录，不实际分配物理页
  if (n > 0) {
    p->sz += n; 
  } else if (n < 0) {
    // 如果是释放内存，依然需要立即解除页表映射并回收物理内存，防止泄漏
    p->sz = uvmdealloc(p->pagetable, p->sz, p->sz + n);
  }

  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_meminfo(void)
{
  uint64 st_addr; 
  struct memstat stat;
  struct proc *p = myproc();

  argaddr(0, &st_addr);

  kmeminfo(&stat);

  if(copyout(p->pagetable, st_addr, (char *)&stat, sizeof(stat)) < 0)
    return -1;

  return 0;
}

uint64
sys_pgstat(void)
{
  int target_pid;
  uint64 base_addr, mask_addr;
  int num_pages;
  
  argint(0, &target_pid);
  argaddr(1, &base_addr);
  argint(2, &num_pages);
  argaddr(3, &mask_addr);

  if (num_pages < 0 || num_pages > 64)
    return -1;

  struct proc *target_p = 0;
  struct proc *p;

  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == target_pid){
      target_p = p;
      break; 
    }
    release(&p->lock);
  }

  // 没找到目标进程，或者目标进程已经变成僵尸进程
  if(target_p == 0 || target_p->state == ZOMBIE){
    if(target_p) release(&target_p->lock);
    return -1;
  }

  uint64 access_mask = 0;

  for (int i = 0; i < num_pages; i++) {
    uint64 va = base_addr + i * PGSIZE;
    if (va >= MAXVA) break;

    // 注意这里传的是 target_p->pagetable
    pte_t *pte = walk(target_p->pagetable, va, 0);

    if (pte != 0 && (*pte & PTE_V) && (*pte & PTE_U)) {
      if (*pte & PTE_A) {
        access_mask |= (1L << i);
        *pte &= ~PTE_A; // 清除访问位，为下一周期做准备
      }
    }
  }

  release(&target_p->lock);

  if (copyout(myproc()->pagetable, mask_addr, (char *)&access_mask, sizeof(access_mask)) < 0) {
    return -1;
  }

  return 0;
}

uint64
sys_pgaccess()
{
  uint64 base_addr;
  int num_pages;    
  uint64 mask_addr; 

  argaddr(0, &base_addr);
  argint(1, &num_pages);
  argaddr(2, &mask_addr);

  if (num_pages < 0 || num_pages > 64)
    return -1;

  uint64 access_mask = 0; 
  struct proc *p = myproc(); 

  for (int i = 0; i < num_pages; i++) {
    uint64 va = base_addr + i * PGSIZE; // 计算当前页的虚拟地址
    
    // 检查地址是否超出用户进程的最大内存范围
    if (va >= MAXVA)
      break;

    // walk 函数用于在页表中查找对应的页表项 (PTE)
    // 第三个参数 0 表示如果页表不存在，不要分配新的物理页
    pte_t *pte = walk(p->pagetable, va, 0);

    // 检查 PTE 是否存在，且 V 位 (有效位) 和 U 位 (用户可访问) 是否被置 1
    if (pte != 0 && (*pte & PTE_V) && (*pte & PTE_U)) {
      // 检查 A 位 (访问位)
      if (*pte & PTE_A) {
        access_mask |= (1L << i); // 将位图的第 i 位置 1
        *pte &= ~PTE_A;           // 核心：清除 A 位，以便统计下一周期的访问情况
      }
    }
  }

  // p->pagetable: 当前进程的页表
  // mask_addr: 目标用户虚拟地址
  // (char *)&access_mask: 源内核数据的指针
  // sizeof(access_mask): 拷贝的字节数
  if (copyout(p->pagetable, mask_addr, (char *)&access_mask, sizeof(access_mask)) < 0) {
    return -1; // 如果拷贝失败（例如用户传入了非法的 mask_addr），返回错误
  }

  return 0; // 成功返回 0
}

uint64
sys_fraginfo(void)
{
  uint64 info_addr; // 用户态指针
  struct fraginfo info;
  
  // 获取系统调用的第一个参数
  argaddr(0, &info_addr);
  
  // 调用底层的碎片分析逻辑
  calc_frag(&info);
  
  // 将结果安全地拷贝到用户空间
  struct proc *p = myproc();
  if(copyout(p->pagetable, info_addr, (char *)&info, sizeof(info)) < 0)
    return -1;
    
  return 0;
}