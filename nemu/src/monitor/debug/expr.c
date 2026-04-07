#include "nemu.h"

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

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  TODO();

  return 0;
}
