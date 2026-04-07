#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#include <stdlib.h>

#define NR_WP 32

static WP wp_pool[NR_WP];
//static WP *head, *free_;

WP *head;
static WP *free_;


void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = &wp_pool[i + 1];
  }
  wp_pool[NR_WP - 1].next = NULL;

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */


WP* new_wp(void) {
  //if (free_ == NULL) return NULL;   // ui.c 里已经有判空
  assert(free_ != NULL);

  WP *wp = free_;
  free_ = free_->next;
  wp->next = head;
  head = wp;
  return wp;
}

void free_wp(WP *wp) {
  // 释放使用 strdup 分配的堆内存，防止内存泄漏
  if (wp->expr != NULL) {
    free(wp->expr);
    wp->expr = NULL; 
  }
  
  // 将节点挂回空闲池
  wp->next = free_;
  free_ = wp;
}