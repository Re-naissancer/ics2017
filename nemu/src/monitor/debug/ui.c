#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"

#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

#include <string.h>

void cpu_exec(uint64_t);

extern void isa_reg_display(void);


/* We use the `readline' library to provide more flexibility to read from stdin. */
char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  return -1;
}

static int cmd_help(char *args);


static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_p(char *args);
static int cmd_x(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);


static struct {
  char *name;
  char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display informations about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },

  /* TODO: Add more commands */
  { "si", "Single step N instructions (default N=1)", cmd_si },
  { "info", "Print program status (info r / info w)", cmd_info },
  { "p", "Evaluate the expression EXPR", cmd_p },
  { "x", "Scan memory: x N EXPR (output N 4-byte words)", cmd_x },
  { "w", "Set watchpoint on EXPR", cmd_w },
  { "d", "Delete watchpoint N", cmd_d },
};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}


/* 单步执行 */
static int cmd_si(char *args) {
  int n = 1;
  if (args != NULL) {
    n = atoi(args);
    if (n <= 0) n = 1;  /* 非法输入时默认 1 */
  }
  cpu_exec(n);
  return 0;
}

/* 打印程序状态 */
static int cmd_info(char *args) {
  char *subcmd = strtok(NULL, " ");
  if (subcmd == NULL) {
    printf("Usage: info r (registers) or info w (watchpoints)\n");
    return 0;
  }

  if (strcmp(subcmd, "r") == 0) {
    int i;
    for (i = R_EAX; i <= R_EDI; i++) {
      printf("%-8s = 0x%08x\n", regsl[i], cpu.gpr[i]._32);
    }
    // 打印指令指针EIP
    printf("%-8s = 0x%08x\n", "eip", cpu.eip);
  } else if (strcmp(subcmd, "w") == 0) {
    WP *p = head;
    if (p == NULL) {
      printf("No watchpoints\n");
    } else {
      while (p != NULL) {
        printf("NO=%d  expr=\"%s\"  old_val=0x%08x\n", p->NO, p->expr, p->old_val);
        p = p->next;
      }
    }
  } else {
    printf("Unknown subcommand '%s'\n", subcmd);
  }
  return 0;
}

/* 表达式求值 */
static int cmd_p(char *args) {
  if (args == NULL) {
    printf("No expression given\n");
    return 0;
  }

  bool success = true;
  uint32_t result = expr(args, &success);
  if (success) {
    printf("0x%08x\n", result);
  } else {
    printf("Invalid expression\n");
  }
  return 0;
}

/* 扫描内存 */
static int cmd_x(char *args) {
  if (args == NULL || *args == '\0') {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  int n;
  int offset;
  /* 解析第一个整数 N，%n 记录已读取的字符数 */
  if (sscanf(args, "%d%n", &n, &offset) != 1 || n <= 0) {
    printf("Usage: x N EXPR\n");
    return 0;
  }

  /* 剩余全部字符串就是 EXPR（支持空格、运算符、寄存器等） */
  char *expr_str = args + offset;
  /* 跳过 EXPR 开头的空格 */
  while (*expr_str == ' ' || *expr_str == '\t') expr_str++;

  if (*expr_str == '\0') {
    printf("No expression given\n");
    return 0;
  }

  /* 用 expr() 求出起始地址 */
  bool success = true;
  uint32_t addr = expr(expr_str, &success);
  if (!success) {
    printf("Invalid address expression\n");
    return 0;
  }

  /* 按要求每次输出 4 字节，共输出 N 组 */
  for (int i = 0; i < n; i++) {
    uint32_t val = vaddr_read(addr + i * 4, 4);
    printf("0x%08x: 0x%08x\n", addr + i * 4, val);
  }

  return 0;
}

/* 设置监视点 */
static int cmd_w(char *args) {
  if (args == NULL) {
    printf("No expression given\n");
    return 0;
  }

  bool success = true;
  uint32_t val = expr(args, &success);
  if (!success) {
    printf("Invalid expression\n");
    return 0;
  }

  WP *wp = new_wp();
  if (wp == NULL) {
    printf("No free watchpoint available\n");
    return 0;
  }

  wp->expr = strdup(args);   /* 复制表达式字符串（需 <string.h>） */
  wp->old_val = val;
  printf("Watchpoint %d created\n", wp->NO);
  return 0;
}

/* 删除监视点 */
static int cmd_d(char *args) {
  if (args == NULL) {
    printf("Usage: d N\n");
    return 0;
  }

  int no;
  // sscanf 返回成功匹配的变量个数。如果输入不是合法数字，会返回 0 或 EOF。
  if (sscanf(args, "%d", &no) != 1) {
    printf("Invalid watchpoint number. Please enter a valid integer.\n");
    return 0;
  }

  // 监视点编号通常不可能是负数，所以加上 < 0 的防御性检查
  if (no < 0) {
    printf("Invalid watchpoint number. Watchpoint NO must be >= 0.\n");
    return 0;
  }

  WP *p = head;
  WP *prev = NULL;
  while (p != NULL) {
    if (p->NO == no) {
      if (prev == NULL) {
        head = p->next;
      } else {
        prev->next = p->next;
      }
      free_wp(p);   /* 把 WP 放回空闲池 */
      printf("Watchpoint %d deleted\n", no);
      return 0;
    }
    prev = p;
    p = p->next;
  }
  printf("No such watchpoint %d\n", no);
  return 0;
}


void ui_mainloop(int is_batch_mode) {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  while (1) {
    char *str = rl_gets();
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef HAS_IOE
    extern void sdl_clear_event_queue(void);
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}
