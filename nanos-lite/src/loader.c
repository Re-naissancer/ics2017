#include "common.h"
#include "fs.h"
#include "memory.h"

// #define DEFAULT_ENTRY ((void *)0x4000000)
#define DEFAULT_ENTRY ((void *)0x8048000)
uintptr_t loaded_program_brk = 0;


// void ramdisk_read(void *buf, off_t offset, size_t len);
// size_t get_ramdisk_size();



uintptr_t loader(_Protect *as, const char *filename) {
  // TODO();
  // ramdisk_read(DEFAULT_ENTRY, 0, get_ramdisk_size());
  int fd = fs_open(filename, 0, 0);
  size_t size = fs_filesz(fd);
  // fs_read(fd, DEFAULT_ENTRY, size);

  // if (as == NULL) {
  //   fs_read(fd, DEFAULT_ENTRY, size);
  //   fs_close(fd);
  //   return (uintptr_t)DEFAULT_ENTRY;
  // }

  assert(as != NULL);
  uintptr_t va = (uintptr_t)DEFAULT_ENTRY;
  for (size_t offset = 0; offset < size; offset += PGSIZE) {
    void *pa = new_page();
    memset(pa, 0, PGSIZE);
    _map(as, (void *)(va + offset), pa);

    size_t len = size - offset;
    if (len > PGSIZE) {
      len = PGSIZE;
    }
    fs_read(fd, pa, len);
  }

  loaded_program_brk = PGROUNDUP((uintptr_t)DEFAULT_ENTRY + size);
  fs_close(fd);
  return (uintptr_t)DEFAULT_ENTRY;
}
