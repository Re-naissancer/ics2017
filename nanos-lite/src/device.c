#include "common.h"

#define NAME(key) \
  [_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [_KEY_NONE] = "NONE",
  _KEYS(NAME)
};


#define KEYDOWN_MASK 0x8000

void switch_game(void);

size_t events_read(void *buf, size_t len) {
  // return 0;
  static char pending[64];
  static size_t pending_len = 0;
  static size_t pending_pos = 0;

  if (pending_pos >= pending_len) {
    int key = _read_key();

    if (key != _KEY_NONE) {
      bool is_keydown = (key & KEYDOWN_MASK) != 0;
      int keycode = key & ~KEYDOWN_MASK;
      if (keycode > _KEY_NONE && keycode < 256 && keyname[keycode] != NULL) {
        if (is_keydown && keycode == _KEY_F12) {
          switch_game();
        }
        sprintf(pending, "%s %s\n", is_keydown ? "kd" : "ku", keyname[keycode]);
      }
      else {
        sprintf(pending, "t %d\n", (int)_uptime());
      }
    }
    else {
      sprintf(pending, "t %d\n", (int)_uptime());
    }
    pending_len = strlen(pending);
    pending_pos = 0;
  }

  size_t nread = pending_len - pending_pos;
  if (nread > len) {
    nread = len;
  }
  memcpy(buf, pending + pending_pos, nread);
  pending_pos += nread;
  return nread;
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
