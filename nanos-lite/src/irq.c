#include "common.h"


_RegSet* do_syscall(_RegSet *r);
_RegSet* schedule(_RegSet *prev);

static _RegSet* do_event(_Event e, _RegSet* r) {
  switch (e.event) {

    
    // case _EVENT_SYSCALL: return do_syscall(r);
    case _EVENT_SYSCALL:
      // do_syscall(r);
      // return schedule(r);
      return do_syscall(r);
    case _EVENT_TRAP:
      Log("kernel trap: switch to user process");
      return schedule(r);
    case _EVENT_IRQ_TIME:{
      static int ticks = 0;
      if ((++ticks % 100) == 0) {
        Log("timer interrupt");
      }
      return schedule(r);
    }
    default: panic("Unhandled event ID = %d", e.event);
  }

  return NULL;
}

void init_irq(void) {
  _asye_init(do_event);
}
