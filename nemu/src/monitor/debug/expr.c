#include "nemu.h"

// 1. 引入标准库头文件，解决 strtoul 报错
#include <stdlib.h>


/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>

enum {
  TK_NOTYPE = 256, TK_EQ,

  /* TODO: Add more token types */
  TK_NEQ, TK_AND, TK_OR, TK_DEC, TK_HEX, TK_REG, TK_DEREF, TK_NEG
};

static struct rule {
  char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"\\+", '+'},         // plus
  {"==", TK_EQ},         // equal

  {"-", '-'},                  // 减号
  {"\\*", '*'},                // 乘号/指针解引用
  {"/", '/'},                  // 除号
  {"\\(", '('},                // 左括号
  {"\\)", ')'},                // 右括号
  {"!=", TK_NEQ},              // 不等号
  {"!", '!'},                  // 逻辑非
  {"&&", TK_AND},              // 逻辑与
  {"\\|\\|", TK_OR},           // 逻辑或：| 是正则元字符，需要转义
  {"0x[0-9a-fA-F]+", TK_HEX},  // 十六进制整数：以 0x 开头
  {"[0-9]+", TK_DEC},          // 十进制整数
  {"\\$[a-zA-Z]+", TK_REG}     // 寄存器名字：以 $ 开头
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          // default: TODO();
          case TK_NOTYPE:
            // 空格串并不参加求值过程，识别出来之后就可以将它们丢弃了
            break;

          case TK_DEC:
          case TK_HEX:
          case TK_REG:
            // 记录数字和寄存器的具体字符串，因为后续求值需要用到它的实际数值
            // 根据 KISS 法则，如果发现缓冲区将要溢出，直接使用 assert(0) 终止程序
            if (substr_len >= 32) {
                assert(0); 
            }
            tokens[nr_token].type = rules[i].token_type;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0'; // 确保字符串以 \0 结尾
            nr_token++;
            break;

          default:
            // 大部分 token (比如 +, -, *, /, == 等) 只要记录类型就可以了
            tokens[nr_token].type = rules[i].token_type;
            nr_token++;
            break;
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}



// 1. 检查表达式是否被一对匹配的括号完全包围
static bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')') return false;
  int count = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') count++;
    else if (tokens[i].type == ')') count--;
    // 如果还没到最后，括号匹配计数就归零了，说明最外层不是一对全局括号
    if (count == 0 && i < q) return false;
  }
  return count == 0;
}

// 2. 获取运算符的优先级 (数字越小，优先级越低，最后结合)
static int get_precedence(int type) {
  switch(type) {
    case TK_OR: return 1;
    case TK_AND: return 2;
    case TK_EQ: case TK_NEQ: return 3;
    case '+': case '-': return 4;
    case '*': case '/': return 5;
    case TK_NEG: case TK_DEREF: case '!': return 6; // 单目运算符优先级最高
    default: return 0;
  }
}

// 根据 ui.c 改进的寄存器取值函数
static uint32_t get_reg_val(const char *reg_name, bool *success) {
  *success = true;
  
  // 1. 独立判断 eip
  if (strcmp(reg_name, "eip") == 0) {
    return cpu.eip;
  }

  // 2. 遍历通用寄存器数组进行匹配
  // R_EAX 和 R_EDI 是枚举常量，定义了通用寄存器的范围
  for (int i = R_EAX; i <= R_EDI; i++) {
    // regsl 数组里存放着寄存器的名字串
    if (strcmp(reg_name, regsl[i]) == 0) {
      return cpu.gpr[i]._32;
    }
  }

  // 3. 如果循环结束还没找到，说明寄存器名字写错了
  *success = false;
  printf("Unknown register: $%s\n", reg_name);
  return 0;
}

// 3. 寻找主运算符 (最后被执行的运算符)
static int find_dominant_operator(int p, int q) {
  int op = -1;
  int min_prec = 10;  // 初始一个比较高的优先级
  int count = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') count++;
    else if (tokens[i].type == ')') count--;
    else if (count == 0) { // 只考虑不在括号内的运算符
      int prec = get_precedence(tokens[i].type);
      if (prec > 0) {
        // 单目运算符是右结合的，左边的主导（严格小于才更新）
        // 双目运算符是左结合的，右边的主导（小于等于就更新）
        bool is_right_assoc = (prec == 6); 
        
        if (is_right_assoc ? (prec < min_prec) : (prec <= min_prec)) {
          min_prec = prec;
          op = i;
        }
      }
    }
  }
  return op;
}

// 4. 递归求值核心函数
static uint32_t eval(int p, int q) {
  if (p > q) {
    assert(0); // Bad expression
    return 0;
  } else if (p == q) {
    // 只有一个 Token，它要么是数字，要么是寄存器
    if (tokens[p].type == TK_DEC) return strtoul(tokens[p].str, NULL, 10);
    else if (tokens[p].type == TK_HEX) return strtoul(tokens[p].str, NULL, 16);
    else if (tokens[p].type == TK_REG) {
      bool success = false;
      // tokens[p].str + 1 是为了跳过寄存器名字前面的 '$' 符号
      uint32_t val = get_reg_val(tokens[p].str + 1, &success);
      if (!success) assert(0);
      return val;
    }
    assert(0);
  } else if (check_parentheses(p, q) == true) {
    return eval(p + 1, q - 1); // 丢掉外层括号，继续求值
  } else {
    // 寻找主运算符并分裂
    int op = find_dominant_operator(p, q);
    if (op == -1) assert(0);

    // 处理单目运算符
    if (tokens[op].type == TK_NEG) {
      return -eval(op + 1, q);
    } else if (tokens[op].type == TK_DEREF) {
      uint32_t addr = eval(op + 1, q);
      return vaddr_read(addr, 4); // NEMU提供的内存读取接口
    } else if (tokens[op].type == '!') {      // 处理逻辑非
      return !eval(op + 1, q); 
    }

    //处理双目运算符
    uint32_t val1 = eval(p, op - 1);
    uint32_t val2 = eval(op + 1, q);

    switch (tokens[op].type) {
      case '+': return val1 + val2;
      case '-': return val1 - val2;
      case '*': return val1 * val2;
      case '/': return val1 / val2;
      case TK_EQ: return val1 == val2;
      case TK_NEQ: return val1 != val2;
      case TK_AND: return val1 && val2;
      case TK_OR: return val1 || val2;
      default: assert(0);
    }
  }
  return 0;
}



uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  // TODO();


  // 区分乘法与指针解引用，减法与负号
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == '*' && (i == 0 || (tokens[i - 1].type != TK_DEC && 
        tokens[i - 1].type != TK_HEX && tokens[i - 1].type != TK_REG && 
        tokens[i - 1].type != ')'))) {
      tokens[i].type = TK_DEREF;
    }
    else if (tokens[i].type == '-' && (i == 0 || (tokens[i - 1].type != TK_DEC && 
        tokens[i - 1].type != TK_HEX && tokens[i - 1].type != TK_REG && 
        tokens[i - 1].type != ')'))) {
      tokens[i].type = TK_NEG;
    }
  }

  /* 调用递归求值函数，范围是从第 0 个 token 到最后一个 token */
  *success = true;
  return eval(0, nr_token - 1);

  return 0;
}
