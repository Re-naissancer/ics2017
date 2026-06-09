#include "proc.h"

#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC];
static int nr_proc = 0;
PCB *current = NULL;

static int game_ticks = 0;
static const int GAME_QUOTA = 1024;
static PCB *current_game = NULL;

uintptr_t loader(_Protect *as, const char *filename);
extern uintptr_t loaded_program_brk;

void load_prog(const char *filename) {
  int i = nr_proc ++;
  _protect(&pcb[i].as);

  uintptr_t entry = loader(&pcb[i].as, filename);

  pcb[i].cur_brk = pcb[i].max_brk = loaded_program_brk;

  // TODO: remove the following three lines after you have implemented _umake()
  // _switch(&pcb[i].as);
  // current = &pcb[i];
  // ((void (*)(void))entry)();

  _Area stack;
  stack.start = pcb[i].stack;
  stack.end = stack.start + sizeof(pcb[i].stack);

  pcb[i].tf = _umake(&pcb[i].as, stack, stack, (void *)entry, NULL, NULL);
  if (i == 0) {
    current_game = &pcb[0];
  }
}

void switch_game(void) {
  assert(nr_proc >= 3);
  current_game = (current_game == &pcb[0] ? &pcb[2] : &pcb[0]);
  game_ticks = 0;
}

_RegSet* schedule(_RegSet *prev) {
  // return NULL;
  if (current != NULL) {
    current->tf = prev;
  }

  // current = &pcb[0];
  assert(nr_proc >= 3);
  // current = (current == &pcb[0] ? &pcb[1] : &pcb[0]);
  if (current == &pcb[1]) {
    // current = &pcb[0];
    current = current_game;
  }
  // else if (++ pal_ticks >= PAL_QUOTA) {
  //   pal_ticks = 0;
  else if (++ game_ticks >= GAME_QUOTA) {
    game_ticks = 0;
    current = &pcb[1];
  }
  else {
    // current = &pcb[0];
    current = current_game;
  }
  _switch(&current->as);
  return current->tf;
}
