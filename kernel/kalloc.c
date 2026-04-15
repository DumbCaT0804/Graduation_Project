// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem"); // initialize the spinlock for the kernel memory allocator
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}

void
kmeminfo(struct memstat *stat)
{
  struct run *r;
  uint64 free_pages = 0;

  // Acquire the lock to safely traverse the freelist
  acquire(&kmem.lock);
  r = kmem.freelist;
  while(r) {
    free_pages++;
    r = r->next;
  }
  release(&kmem.lock);

  stat->free_bytes = free_pages * PGSIZE;
  // Total managed memory is from the end of kernel data/code to PHYSTOP
  stat->total_bytes = (uint64)PHYSTOP - PGROUNDUP((uint64)end);
  stat->allocated_bytes = stat->total_bytes - stat->free_bytes;
}

void
calc_frag(struct fraginfo *info)
{
  info->total_free_pages = 0;
  info->num_blocks = 0;
  info->max_block_size = 0;

  // 1. 临时分配一个页面作为 Bitmap (4096字节)
  uint8 *bitmap = (uint8*)kalloc();
  if(bitmap == 0){
    // 如果内存完全耗尽，直接返回
    return;
  }
  memset(bitmap, 0, PGSIZE);

  // 2. 遍历 freelist，在位图中标记空闲页
  acquire(&kmem.lock);
  struct run *r = kmem.freelist;
  while(r){
    uint64 pa = (uint64)r;
    if(pa >= KERNBASE && pa < PHYSTOP){
      uint64 page_idx = (pa - KERNBASE) / PGSIZE;
      bitmap[page_idx / 8] |= (1 << (page_idx % 8));
    }
    r = r->next;
  }
  release(&kmem.lock);

  // 3. 扫描位图，统计连续块
  uint64 max_pages = (PHYSTOP - KERNBASE) / PGSIZE;
  int in_block = 0;
  uint64 current_block_size = 0;

  for(uint64 i = 0; i < max_pages; i++){
    int is_free = bitmap[i / 8] & (1 << (i % 8));
    
    if(is_free){
      info->total_free_pages++;
      if(!in_block){
        in_block = 1;            // 遇到新的连续块起点
        info->num_blocks++;
        current_block_size = 1;
      } else {
        current_block_size++;    // 块继续延伸
      }
    } else {
      if(in_block){
        // 连续块断开，更新最大块记录
        if(current_block_size > info->max_block_size){
          info->max_block_size = current_block_size;
        }
        in_block = 0;
      }
    }
  }
  // 处理物理内存末尾正好是空闲块的情况
  if(in_block && current_block_size > info->max_block_size){
    info->max_block_size = current_block_size;
  }

  // 4. 释放位图页面
  kfree((void*)bitmap);
}