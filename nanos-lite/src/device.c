#include "common.h"

#define NAME(key) \
  [_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [_KEY_NONE] = "NONE",
  _KEYS(NAME)
};

size_t events_read(void *buf, size_t len) {
  return 0;
}

static char dispinfo[128] __attribute__((used));

void dispinfo_read(void *buf, off_t offset, size_t len) {
  size_t size = strlen(dispinfo);
  if (offset >= size) {
    return;
  }
  if (offset + len > size) {
    len = size - offset;
  }
  memcpy(buf, dispinfo + offset, len);
}

void fb_write(const void *buf, off_t offset, size_t len) {
  int pixel_offset = offset / sizeof(uint32_t);
  int x = pixel_offset % _screen.width;
  int y = pixel_offset / _screen.width;
  int pixels = len / sizeof(uint32_t);
  const uint32_t *src = (const uint32_t *)buf;

  while (pixels > 0 && y < _screen.height) {
    int w = _screen.width - x;
    if (w > pixels) {
      w = pixels;
    }
    _draw_rect(src, x, y, w, 1);
    src += w;
    pixels -= w;
    x = 0;
    y ++;
  }
  _draw_sync();
}

void init_device() {
  _ioe_init();

  // TODO: print the string to array `dispinfo` with the format
  // described in the Navy-apps convention
  sprintf(dispinfo, "WIDTH:%d\nHEIGHT:%d\n", _screen.width, _screen.height);
}
