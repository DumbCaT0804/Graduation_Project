typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int  uint32;
typedef unsigned long uint64;

typedef uint64 pde_t;

struct memstat {
    uint64 total_bytes;
    uint64 free_bytes;
    uint64 allocated_bytes;
};

struct fraginfo {
  uint64 total_free_pages; // 总空闲页数
  uint64 num_blocks;       // 连续空闲块的数量
  uint64 max_block_size;   // 最大的连续空闲块大小（以页为单位）
};