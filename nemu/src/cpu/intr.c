#include "cpu/exec.h"
#include "memory/mmu.h"

void raise_intr(uint8_t NO, vaddr_t ret_addr) {
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * That is, use ``NO'' to index the IDT.
   */

  // TODO();
  rtl_push(&cpu.eflags);
  cpu.IF = 0;
  rtl_li(&t0, 0x8);
  rtl_push(&t0);
  rtl_li(&t0, ret_addr);
  rtl_push(&t0);

  vaddr_t idt_entry = cpu.idtr.base + NO * 8;
  uint32_t low = vaddr_read(idt_entry, 4);
  uint32_t high = vaddr_read(idt_entry + 4, 4);

  Assert(high & (1u << 15), "IDT entry %u is not present", NO);

  decoding.jmp_eip = (low & 0xffff) | (high & 0xffff0000);
  decoding.is_jmp = 1;
}

void dev_raise_intr() {
  cpu.INTR = true;
}
