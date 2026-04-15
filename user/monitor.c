#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PGSIZE 4096


void
print_bar(int count)
{
  int bar_len = count / 2; 
  if (count > 0 && bar_len == 0) bar_len = 1; 

  for (int i = 0; i < bar_len; i++) {
    printf("#");
  }
}

void
fake_clear_screen()
{
  // \x1b 是 ESC 字符的十六进制表示
  // [2J 清除屏幕，[H 将光标移至左上角
  printf("\x1b[2J\x1b[H");
}

int
main(int argc, char *argv[])
{
  if (argc != 3) {
    printf("Usage: monitor <pid> <base_address>\n");
    exit(1);
  }

  int target_pid = atoi(argv[1]);
  uint64 base_addr = atoi(argv[2]);
  int num_pages = 10; 
  int sample_times = 50; 
  
  int counts[64] = {0}; 
  unsigned int mask = 0;

  printf("Monitoring PID %d. Starting visualizaion...\n", target_pid);
  sleep(20); 

  for (int i = 0; i < sample_times; i++) {
    mask = 0;
    
    if (pgstat(target_pid, (void*)base_addr, num_pages, &mask) < 0) {
      printf("\nTarget process exited.\n");
      exit(1);
    }

    for (int j = 0; j < num_pages; j++) {
      if (mask & (1 << j)) {
        counts[j]++;
      }
    }

    
    fake_clear_screen();

    printf("=== HOT PAGES REAL-TIME MONITOR (PID: %d) ===\n", target_pid);
    printf("Sample: %d/%d (1 sample/sec)\n", i + 1, sample_times);
    printf("--------------------------------------------\n");
    printf("PAGE | ADDR    | ACCESS COUNT | VISUALIZATION\n");
    printf("--------------------------------------------\n");

    for (int j = 0; j < num_pages; j++) {
      uint64 va = base_addr + j * PGSIZE;
      printf("P%d   | 0x%x | %d", j, (unsigned int)(va & 0xFFFF), counts[j]);
      
      if (counts[j] < 10) printf("  ");
      else if (counts[j] < 100) printf(" ");
      printf(" | ");

      print_bar(counts[j]);
      
      printf("\n");
    }
    printf("--------------------------------------------\n");

    // ==========================================

    sleep(10); 
  }
  int max_count = -1;
  int hot_page_idx = -1;

  for (int j = 0; j < num_pages; j++) {
    if (counts[j] > max_count) {
      max_count = counts[j];
      hot_page_idx = j;
    }
  }

  printf("============================================\n");
  printf("             MONITORING FINISHED            \n");
  printf("============================================\n");

  if (max_count > 0) {
    uint64 hot_va = base_addr + hot_page_idx * PGSIZE;
    printf("\nTHE HOTTEST PAGE IS:\n");
    printf("-> Page %d (Virtual Address: 0x%x)\n", hot_page_idx, (unsigned int)(hot_va & 0xFFFF));
    printf("-> Total Accesses: %d times\n\n", max_count);
  } else {
    printf("\nNo pages were accessed during the monitoring period.\n\n");
  }
  printf("============================================\n");


  
  printf("\nMonitoring finished.\n");
  exit(0);
}

