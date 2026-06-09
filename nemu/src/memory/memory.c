#include "nemu.h"
#include "device/mmio.h"
#include "memory/mmu.h"

#define PMEM_SIZE (128 * 1024 * 1024)

#define pmem_rw(addr, type) *(type *)({\
    Assert(addr < PMEM_SIZE, "physical address(0x%08x) is out of bound", addr); \
    guest_to_host(addr); \
    })

uint8_t pmem[PMEM_SIZE];

/* Memory accessing interfaces */

uint32_t paddr_read(paddr_t addr, int len) {
  
  int map_NO = is_mmio(addr);
  if (map_NO != -1) {
    return mmio_read(addr, len, map_NO);
  }

  return pmem_rw(addr, uint32_t) & (~0u >> ((4 - len) << 3));
}

void paddr_write(paddr_t addr, int len, uint32_t data) {
  
  int map_NO = is_mmio(addr);
  if (map_NO != -1) {
    mmio_write(addr, len, data, map_NO);
    return;
  }

  memcpy(guest_to_host(addr), &data, len);
}


static paddr_t page_translate(vaddr_t addr, bool is_write) {
  uint32_t pdir_base = cpu.cr3 & ~PAGE_MASK;
  uint32_t pdir_idx = addr >> 22;
  uint32_t ptab_idx = (addr >> 12) & 0x3ff;
  uint32_t offset = addr & PAGE_MASK;

  paddr_t pde_addr = pdir_base + pdir_idx * 4;
  PDE pde;
  pde.val = paddr_read(pde_addr, 4);
  Assert(pde.present, "page directory entry is not present, va = 0x%08x", addr);
  pde.val |= 0x20;
  paddr_write(pde_addr, 4, pde.val);

  paddr_t pte_addr = (pde.val & ~PAGE_MASK) + ptab_idx * 4;
  PTE pte;
  pte.val = paddr_read(pte_addr, 4);
  Assert(pte.present, "page table entry is not present, va = 0x%08x", addr);
  pte.val |= 0x20;
  if (is_write) {
    pte.val |= 0x40;
  }
  paddr_write(pte_addr, 4, pte.val);

  return (pte.val & ~PAGE_MASK) | offset;
}


uint32_t vaddr_read(vaddr_t addr, int len) {
  // return paddr_read(addr, len);
  if ((cpu.cr0 & 0x80000000) == 0) {
    return paddr_read(addr, len);
  }

  if ((addr & PAGE_MASK) + len <= PAGE_SIZE) {
    return paddr_read(page_translate(addr, false), len);
  }

  uint32_t ret = 0;
  int done = 0;
  while (done < len) {
    int chunk = PAGE_SIZE - ((addr + done) & PAGE_MASK);
    if (chunk > len - done) {
      chunk = len - done;
    }
    ret |= paddr_read(page_translate(addr + done, false), chunk) << (done * 8);
    done += chunk;
  }
  return ret;
}

void vaddr_write(vaddr_t addr, int len, uint32_t data) {
  // paddr_write(addr, len, data);
  if ((cpu.cr0 & 0x80000000) == 0) {
    paddr_write(addr, len, data);
    return;
  }

  if ((addr & PAGE_MASK) + len <= PAGE_SIZE) {
    paddr_write(page_translate(addr, true), len, data);
    return;
  }

  int done = 0;
  while (done < len) {
    int chunk = PAGE_SIZE - ((addr + done) & PAGE_MASK);
    if (chunk > len - done) {
      chunk = len - done;
    }
    paddr_write(page_translate(addr + done, true), chunk, data >> (done * 8));
    done += chunk;
  }
}
