#include "cpu/exec.h"

static inline void clear_logic_flags(void) {
  rtl_li(&t0, 0);
  rtl_set_CF(&t0);
  rtl_set_OF(&t0);
}


make_EHelper(test) {
  // TODO();
  rtl_and(&t2, &id_dest->val, &id_src->val);
  clear_logic_flags();
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(test);
}

make_EHelper(and) {
  // TODO();
  rtl_and(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  clear_logic_flags();
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(and);
}

make_EHelper(xor) {
  // TODO();
  rtl_xor(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  clear_logic_flags();
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(xor);
}

make_EHelper(or) {
  // TODO();
  rtl_or(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  clear_logic_flags();
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(or);
}


make_EHelper(rol) {
  uint32_t bits = id_dest->width << 3;
  uint32_t count = (id_src->val & 0x1f) % bits;
  uint32_t val = id_dest->val & rtl_width_mask(id_dest->width);
  if (count == 0) {
    rtl_li(&t2, val);
  }
  else {
    rtl_li(&t2, ((val << count) | (val >> (bits - count))) & rtl_width_mask(id_dest->width));
  }
  operand_write(id_dest, &t2);

  print_asm_template2(rol);
}

make_EHelper(ror) {
  uint32_t bits = id_dest->width << 3;
  uint32_t count = (id_src->val & 0x1f) % bits;
  uint32_t val = id_dest->val & rtl_width_mask(id_dest->width);
  if (count == 0) {
    rtl_li(&t2, val);
  }
  else {
    rtl_li(&t2, ((val >> count) | (val << (bits - count))) & rtl_width_mask(id_dest->width));
  }
  operand_write(id_dest, &t2);

  print_asm_template2(ror);
}


make_EHelper(sar) {
  // TODO();
  rtl_andi(&id_src->val, &id_src->val, 0x1f);
  rtl_sar(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  rtl_update_ZFSF(&t2, id_dest->width);

  // unnecessary to update CF and OF in NEMU

  print_asm_template2(sar);
}

make_EHelper(shl) {
  // TODO();
  rtl_andi(&id_src->val, &id_src->val, 0x1f);
  rtl_shl(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  rtl_update_ZFSF(&t2, id_dest->width);

  // unnecessary to update CF and OF in NEMU

  print_asm_template2(shl);
}

make_EHelper(shr) {
  // TODO();
  rtl_andi(&id_src->val, &id_src->val, 0x1f);
  rtl_shr(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  rtl_update_ZFSF(&t2, id_dest->width);

  // unnecessary to update CF and OF in NEMU

  print_asm_template2(shr);
}

make_EHelper(setcc) {
  uint8_t subcode = decoding.opcode & 0xf;
  rtl_setcc(&t2, subcode);
  operand_write(id_dest, &t2);

  print_asm("set%s %s", get_cc_name(subcode), id_dest->str);
}

make_EHelper(not) {
  // TODO();
  rtl_mv(&t2, &id_dest->val);
  rtl_not(&t2);
  operand_write(id_dest, &t2);

  print_asm_template1(not);
}
