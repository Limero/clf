#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* -- Config matching the project's defaults -- */
#define TB_OPT_ATTR_W 16

/* -- Key constants -- */
#define TB_KEY_CTRL_TILDE 0x00
#define TB_KEY_CTRL_2 0x00
#define TB_KEY_CTRL_A 0x01
#define TB_KEY_CTRL_B 0x02
#define TB_KEY_CTRL_C 0x03
#define TB_KEY_CTRL_D 0x04
#define TB_KEY_CTRL_E 0x05
#define TB_KEY_CTRL_F 0x06
#define TB_KEY_CTRL_G 0x07
#define TB_KEY_BACKSPACE 0x08
#define TB_KEY_CTRL_H 0x08
#define TB_KEY_TAB 0x09
#define TB_KEY_CTRL_I 0x09
#define TB_KEY_CTRL_J 0x0a
#define TB_KEY_CTRL_K 0x0b
#define TB_KEY_CTRL_L 0x0c
#define TB_KEY_ENTER 0x0d
#define TB_KEY_CTRL_M 0x0d
#define TB_KEY_CTRL_N 0x0e
#define TB_KEY_CTRL_O 0x0f
#define TB_KEY_CTRL_P 0x10
#define TB_KEY_CTRL_Q 0x11
#define TB_KEY_CTRL_R 0x12
#define TB_KEY_CTRL_S 0x13
#define TB_KEY_CTRL_T 0x14
#define TB_KEY_CTRL_U 0x15
#define TB_KEY_CTRL_V 0x16
#define TB_KEY_CTRL_W 0x17
#define TB_KEY_CTRL_X 0x18
#define TB_KEY_CTRL_Y 0x19
#define TB_KEY_CTRL_Z 0x1a
#define TB_KEY_ESC 0x1b
#define TB_KEY_CTRL_LSQ_BRACKET 0x1b
#define TB_KEY_CTRL_3 0x1b
#define TB_KEY_CTRL_4 0x1c
#define TB_KEY_CTRL_BACKSLASH 0x1c
#define TB_KEY_CTRL_5 0x1d
#define TB_KEY_CTRL_RSQ_BRACKET 0x1d
#define TB_KEY_CTRL_6 0x1e
#define TB_KEY_CTRL_7 0x1f
#define TB_KEY_CTRL_SLASH 0x1f
#define TB_KEY_CTRL_UNDERSCORE 0x1f
#define TB_KEY_SPACE 0x20
#define TB_KEY_BACKSPACE2 0x7f
#define TB_KEY_CTRL_8 0x7f

#define TB_KEY_F1 (0xffff - 0)
#define TB_KEY_F2 (0xffff - 1)
#define TB_KEY_F3 (0xffff - 2)
#define TB_KEY_F4 (0xffff - 3)
#define TB_KEY_F5 (0xffff - 4)
#define TB_KEY_F6 (0xffff - 5)
#define TB_KEY_F7 (0xffff - 6)
#define TB_KEY_F8 (0xffff - 7)
#define TB_KEY_F9 (0xffff - 8)
#define TB_KEY_F10 (0xffff - 9)
#define TB_KEY_F11 (0xffff - 10)
#define TB_KEY_F12 (0xffff - 11)
#define TB_KEY_INSERT (0xffff - 12)
#define TB_KEY_DELETE (0xffff - 13)
#define TB_KEY_HOME (0xffff - 14)
#define TB_KEY_END (0xffff - 15)
#define TB_KEY_PGUP (0xffff - 16)
#define TB_KEY_PGDN (0xffff - 17)
#define TB_KEY_ARROW_UP (0xffff - 18)
#define TB_KEY_ARROW_DOWN (0xffff - 19)
#define TB_KEY_ARROW_LEFT (0xffff - 20)
#define TB_KEY_ARROW_RIGHT (0xffff - 21)
#define TB_KEY_BACK_TAB (0xffff - 22)
#define TB_KEY_MOUSE_LEFT (0xffff - 23)
#define TB_KEY_MOUSE_RIGHT (0xffff - 24)
#define TB_KEY_MOUSE_MIDDLE (0xffff - 25)
#define TB_KEY_MOUSE_RELEASE (0xffff - 26)
#define TB_KEY_MOUSE_WHEEL_UP (0xffff - 27)
#define TB_KEY_MOUSE_WHEEL_DOWN (0xffff - 28)

/* -- Colors and attributes (16-bit) -- */
#define TB_DEFAULT 0x0000
#define TB_BLACK 0x0001
#define TB_RED 0x0002
#define TB_GREEN 0x0003
#define TB_YELLOW 0x0004
#define TB_BLUE 0x0005
#define TB_MAGENTA 0x0006
#define TB_CYAN 0x0007
#define TB_WHITE 0x0008

#define TB_BOLD 0x0100
#define TB_UNDERLINE 0x0200
#define TB_REVERSE 0x0400
#define TB_ITALIC 0x0800
#define TB_BLINK 0x1000
#define TB_HI_BLACK 0x2000
#define TB_BRIGHT 0x4000
#define TB_DIM 0x8000

/* -- Event types -- */
#define TB_EVENT_KEY 1
#define TB_EVENT_RESIZE 2
#define TB_EVENT_MOUSE 3

/* -- Key modifiers -- */
#define TB_MOD_ALT 1
#define TB_MOD_CTRL 2
#define TB_MOD_SHIFT 4
#define TB_MOD_MOTION 8

/* -- Input modes -- */
#define TB_INPUT_CURRENT 0
#define TB_INPUT_ESC 1
#define TB_INPUT_ALT 2
#define TB_INPUT_MOUSE 4

/* -- Return values -- */
#define TB_OK 0
#define TB_ERR -1
#define TB_ERR_NEED_MORE -2
#define TB_ERR_INIT_ALREADY -3
#define TB_ERR_INIT_OPEN -4
#define TB_ERR_MEM -5
#define TB_ERR_NO_EVENT -6
#define TB_ERR_NO_TERM -7
#define TB_ERR_NOT_INIT -8
#define TB_ERR_OUT_OF_BOUNDS -9
#define TB_ERR_READ -10

/* -- Types -- */
typedef uint16_t uintattr_t;

struct tb_cell {
  uint32_t ch;
  uintattr_t fg;
  uintattr_t bg;
};

struct tb_event {
  uint8_t type;
  uint8_t mod;
  uint16_t key;
  uint32_t ch;
  int32_t w;
  int32_t h;
  int32_t x;
  int32_t y;
};

/* -- Internal state -- */
static struct {
  int ttyfd;
  int wfd;
} global = {-1, -1};
static struct tb_cell *tb_fake_cells;
static int tb_fake_w;
static int tb_fake_h;
static int tb_fake_cursor_x;
static int tb_fake_cursor_y;
static bool tb_fake_cursor_hidden;
static bool tb_fake_initialized;
static int tb_fake_present_count;

#define TB_FAKE_MAX_EVENTS 256
static struct tb_event tb_fake_event_queue[TB_FAKE_MAX_EVENTS];
static int tb_fake_event_count;
static int tb_fake_event_read_pos;

/* -- Core termbox functions -- */

static inline int tb_init(void) {
  if (tb_fake_initialized)
    return TB_ERR_INIT_ALREADY;
  if (tb_fake_w <= 0 || tb_fake_h <= 0) {
    tb_fake_w = 80;
    tb_fake_h = 24;
  }
  tb_fake_cells = (struct tb_cell *)calloc((size_t)(tb_fake_w * tb_fake_h), sizeof(struct tb_cell));
  if (!tb_fake_cells)
    return TB_ERR_MEM;
  for (int i = 0; i < tb_fake_w * tb_fake_h; i++) {
    tb_fake_cells[i].ch = ' ';
    tb_fake_cells[i].fg = TB_DEFAULT;
    tb_fake_cells[i].bg = TB_DEFAULT;
  }
  tb_fake_initialized = true;
  tb_fake_present_count = 0;
  tb_fake_cursor_x = 0;
  tb_fake_cursor_y = 0;
  tb_fake_cursor_hidden = false;
  tb_fake_event_count = 0;
  tb_fake_event_read_pos = 0;
  return TB_OK;
}

static inline int tb_shutdown(void) {
  tb_fake_initialized = false;
  free(tb_fake_cells);
  tb_fake_cells = NULL;
  return TB_OK;
}

static inline int tb_width(void) {
  return tb_fake_w;
}

static inline int tb_height(void) {
  return tb_fake_h;
}

static inline int tb_set_cell(const int x, const int y, const uint32_t ch, const uintattr_t fg, const uintattr_t bg) {
  if (!tb_fake_cells || x < 0 || x >= tb_fake_w || y < 0 || y >= tb_fake_h)
    return TB_ERR_OUT_OF_BOUNDS;
  const int idx = y * tb_fake_w + x;
  tb_fake_cells[idx].ch = ch;
  tb_fake_cells[idx].fg = fg;
  tb_fake_cells[idx].bg = bg;
  return TB_OK;
}

static inline int tb_utf8_char_length(const char c) {
  const unsigned char uc = (unsigned char)c;
  if (uc < 0x80)
    return 1;
  if ((uc & 0xE0) == 0xC0)
    return 2;
  if ((uc & 0xF0) == 0xE0)
    return 3;
  if ((uc & 0xF8) == 0xF0)
    return 4;
  if ((uc & 0xFC) == 0xF8)
    return 5;
  return 6;
}

static inline uint32_t tb_fake_utf8_decode(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  const int len = tb_utf8_char_length(*p);
  uint32_t cp = 0;

  switch (len) {
  case 1:
    cp = p[0];
    break;
  case 2:
    cp = (uint32_t)(p[0] & 0x1f) << 6 | (uint32_t)(p[1] & 0x3f);
    break;
  case 3:
    cp = (uint32_t)(p[0] & 0x0f) << 12 | (uint32_t)(p[1] & 0x3f) << 6 | (uint32_t)(p[2] & 0x3f);
    break;
  case 4:
    cp = (uint32_t)(p[0] & 0x07) << 18 | (uint32_t)(p[1] & 0x3f) << 12 | (uint32_t)(p[2] & 0x3f) << 6 |
         (uint32_t)(p[3] & 0x3f);
    break;
  default:
    *s += 1;
    return 0xfffd;
  }
  *s += len;
  return cp;
}

static int tb_print_impl(const int x, const int y, const uintattr_t fg, const uintattr_t bg, const int max_w,
                         const char *str) {
  const char *p = str;
  int cx = x;
  int printed = 0;
  while (*p && cx < x + max_w) {
    const uint32_t ch = tb_fake_utf8_decode(&p);
    tb_set_cell(cx, y, ch, fg, bg);
    cx++;
    printed++;
  }
  return printed;
}

static inline int tb_print(const int x, const int y, const uintattr_t fg, const uintattr_t bg, const char *str) {
  if (!tb_fake_cells || x < 0 || x >= tb_fake_w || y < 0 || y >= tb_fake_h)
    return TB_ERR_OUT_OF_BOUNDS;
  tb_print_impl(x, y, fg, bg, tb_fake_w - x, str);
  return TB_OK;
}

static inline int tb_printf(const int x, const int y, const uintattr_t fg, const uintattr_t bg, const char *fmt, ...) {
  if (!tb_fake_cells || x < 0 || x >= tb_fake_w || y < 0 || y >= tb_fake_h)
    return TB_ERR_OUT_OF_BOUNDS;

  char buf[4096];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof buf, fmt, args);
  va_end(args);

  tb_print_impl(x, y, fg, bg, tb_fake_w - x, buf);
  return TB_OK;
}

static inline int tb_clear(void) {
  if (!tb_fake_cells)
    return TB_ERR_NOT_INIT;
  for (int i = 0; i < tb_fake_w * tb_fake_h; i++) {
    tb_fake_cells[i].ch = ' ';
    tb_fake_cells[i].fg = TB_DEFAULT;
    tb_fake_cells[i].bg = TB_DEFAULT;
  }
  return TB_OK;
}

static inline int tb_present(void) {
  tb_fake_present_count++;
  return TB_OK;
}

static inline int tb_set_cursor(const int cx, const int cy) {
  tb_fake_cursor_x = cx;
  tb_fake_cursor_y = cy;
  tb_fake_cursor_hidden = false;
  return TB_OK;
}

static inline int tb_hide_cursor(void) {
  tb_fake_cursor_hidden = true;
  return TB_OK;
}

static inline int tb_set_input_mode(const int mode) {
  (void)mode;
  return TB_OK;
}

static inline int tb_peek_event(struct tb_event *event, const int timeout_ms) {
  (void)timeout_ms;
  if (tb_fake_event_read_pos >= tb_fake_event_count)
    return TB_ERR_NO_EVENT;
  *event = tb_fake_event_queue[tb_fake_event_read_pos++];
  return TB_OK;
}

static inline int tb_poll_event(struct tb_event *event) {
  if (tb_fake_event_read_pos >= tb_fake_event_count)
    return TB_ERR_NO_EVENT;
  *event = tb_fake_event_queue[tb_fake_event_read_pos++];
  return TB_OK;
}

/* -- Test helper functions -- */

static inline void tb_fake_set_size(const int width, const int height) {
  tb_fake_w = width;
  tb_fake_h = height;
}

static inline void tb_fake_reset(void) {
  free(tb_fake_cells);
  tb_fake_cells = NULL;
  tb_fake_w = 0;
  tb_fake_h = 0;
  tb_fake_cursor_x = 0;
  tb_fake_cursor_y = 0;
  tb_fake_cursor_hidden = false;
  tb_fake_initialized = false;
  tb_fake_present_count = 0;
  tb_fake_event_count = 0;
  tb_fake_event_read_pos = 0;
}

static inline void tb_fake_push_event(const struct tb_event ev) {
  if (tb_fake_event_count < TB_FAKE_MAX_EVENTS)
    tb_fake_event_queue[tb_fake_event_count++] = ev;
}

static inline void tb_fake_push_key(const uint16_t key, const uint32_t ch) {
  const struct tb_event ev = {.type = TB_EVENT_KEY, .key = key, .ch = ch};
  tb_fake_push_event(ev);
}

static inline void tb_fake_push_char(const uint32_t ch) {
  tb_fake_push_key(0, ch);
}

static inline void tb_fake_push_resize(const int w, const int h) {
  const struct tb_event ev = {.type = TB_EVENT_RESIZE, .w = w, .h = h};
  tb_fake_push_event(ev);
}

static inline struct tb_cell tb_fake_get_cell(const int x, const int y) {
  const struct tb_cell empty = {' ', TB_DEFAULT, TB_DEFAULT};
  if (!tb_fake_cells || x < 0 || x >= tb_fake_w || y < 0 || y >= tb_fake_h)
    return empty;
  return tb_fake_cells[y * tb_fake_w + x];
}

static inline int tb_fake_get_cursor_x(void) {
  return tb_fake_cursor_x;
}

static inline int tb_fake_get_cursor_y(void) {
  return tb_fake_cursor_y;
}

static inline bool tb_fake_is_cursor_hidden(void) {
  return tb_fake_cursor_hidden;
}

static inline bool tb_fake_is_initialized(void) {
  return tb_fake_initialized;
}

static inline int tb_fake_present_count_val(void) {
  return tb_fake_present_count;
}
