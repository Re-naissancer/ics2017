#include "nemu.h"
#include "monitor/monitor.h"

#include "monitor/watchpoint.h" // 确保引入监视点相关的头文件，以访问 head
#include "monitor/expr.h"       // 确保引入表达式求值相关的头文件，以使用 expr()

/* The assembly code of instructions executed is only output to the screen
 * when the number of instructions executed is less than this value.
 * This is useful when you use the `si' command.
 * You can modify this value as you want.
 */
#define MAX_INSTR_TO_PRINT 10

int nemu_state = NEMU_STOP;

void exec_wrapper(bool);

/* Simulate how the CPU works. */
void cpu_exec(uint64_t n) {
  if (nemu_state == NEMU_END) {
    printf("Program execution has ended. To restart the program, exit NEMU and run again.\n");
    return;
  }
  nemu_state = NEMU_RUNNING;

  bool print_flag = n < MAX_INSTR_TO_PRINT;

  for (; n > 0; n --) {
    /* Execute one instruction, including instruction fetch,
     * instruction decode, and the actual execution. */
    exec_wrapper(print_flag);

#ifdef DEBUG
    /* TODO: check watchpoints here. */
    WP *p = head;
    bool wp_triggered = false; // 用于标记是否触发了监视点

    while (p != NULL) {
      bool success = true;
      uint32_t new_val = expr(p->expr, &success); // 重新计算表达式的值
      
      if (success) {
        // 如果值发生了变化，说明触发了监视点
        if (new_val != p->old_val) {
          printf("\nHit watchpoint %d at address 0x%08x\n", p->NO, cpu.eip);
          printf("expr      = \"%s\"\n", p->expr);
          printf("old value = 0x%08x\n", p->old_val);
          printf("new value = 0x%08x\n", new_val);
          
          p->old_val = new_val; // 更新监视点的值，方便下次继续比对
          wp_triggered = true;
        }
      } else {
        // 容错处理：如果在运行过程中表达式突然无法求值了（理论上较少见）
        printf("\nWarning: Failed to evaluate watchpoint %d expression: %s\n", p->NO, p->expr);
      }
      
      p = p->next; // 检查下一个监视点
    }

    // 只要有任何一个监视点被触发，就将状态设置为 STOP，暂停 NEMU
    if (wp_triggered) {
      nemu_state = NEMU_STOP;
    }

#endif

#ifdef HAS_IOE
    extern void device_update();
    device_update();
#endif

    if (nemu_state != NEMU_RUNNING) { return; }
  }

  if (nemu_state == NEMU_RUNNING) { nemu_state = NEMU_STOP; }
}
