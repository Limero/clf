#pragma once

#include "global.h"
#include <assert.h>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#ifndef TB_FAKE
#define TB_IMPL
#include "include/termbox2.h"
#endif

typedef const uint16_t color_t;

const color_t COLOR_DEFAULT = TB_DEFAULT;
const color_t COLOR_REVERSE = TB_REVERSE; // using this in either fg/bg will switch bg and fg
const color_t COLOR_UNDERLINE = TB_UNDERLINE;
const color_t COLOR_LINENUMBER = TB_YELLOW;
const color_t COLOR_SELECT = TB_MAGENTA;
const color_t COLOR_YANK_COPY = TB_YELLOW;
const color_t COLOR_YANK_MOVE = TB_RED;
const color_t COLOR_PATH_USER_HOST = TB_GREEN | TB_BOLD;
const color_t COLOR_PATH_DIR = TB_BLUE | TB_BOLD;
const color_t COLOR_PATH_CURSOR = TB_WHITE | TB_BOLD;
const color_t COLOR_ERROR_BG = TB_RED;
const color_t COLOR_SUCCESS_FG = TB_GREEN;
const color_t COLOR_STATUS_PERM = TB_CYAN;
const color_t COLOR_FILE_DIR = TB_BLUE | TB_BOLD;
const color_t COLOR_FILE_LINK = TB_CYAN;
const color_t COLOR_FILE_NORMAL = TB_WHITE;
const color_t COLOR_FILE_EXEC = TB_GREEN | TB_BOLD;
const color_t COLOR_FILE_ARCHIVE = TB_RED | TB_BOLD;
const color_t COLOR_FILE_IMAGE = TB_MAGENTA | TB_BOLD;
const color_t COLOR_FILE_VIDEO = TB_MAGENTA | TB_BOLD;
const color_t COLOR_FILE_AUDIO = TB_CYAN | TB_BOLD;

// We are using a hardcoded list of extension colors instead of parsing LSCOLORS/LS_COLORS env vars
// since this is faster and will be consistent between users and operating systems
static const struct {
  const char *ext;
  color_t color;
} EXT_COLORS[] = {
    {"7z", COLOR_FILE_ARCHIVE},  {"bz2", COLOR_FILE_ARCHIVE},  {"gz", COLOR_FILE_ARCHIVE},  {"rar", COLOR_FILE_ARCHIVE},
    {"tar", COLOR_FILE_ARCHIVE}, {"tbz2", COLOR_FILE_ARCHIVE}, {"tgz", COLOR_FILE_ARCHIVE}, {"xz", COLOR_FILE_ARCHIVE},
    {"zip", COLOR_FILE_ARCHIVE}, {"zst", COLOR_FILE_ARCHIVE},

    {"bmp", COLOR_FILE_IMAGE},   {"gif", COLOR_FILE_IMAGE},    {"jpg", COLOR_FILE_IMAGE},   {"jpeg", COLOR_FILE_IMAGE},
    {"png", COLOR_FILE_IMAGE},   {"svg", COLOR_FILE_IMAGE},    {"webp", COLOR_FILE_IMAGE},

    {"avi", COLOR_FILE_VIDEO},   {"flv", COLOR_FILE_VIDEO},    {"mkv", COLOR_FILE_VIDEO},   {"mov", COLOR_FILE_VIDEO},
    {"mp4", COLOR_FILE_VIDEO},   {"webm", COLOR_FILE_VIDEO},   {"wmv", COLOR_FILE_VIDEO},

    {"aac", COLOR_FILE_AUDIO},   {"flac", COLOR_FILE_AUDIO},   {"m4a", COLOR_FILE_AUDIO},   {"mp3", COLOR_FILE_AUDIO},
    {"ogg", COLOR_FILE_AUDIO},   {"opus", COLOR_FILE_AUDIO},   {"wav", COLOR_FILE_AUDIO},   {"wma", COLOR_FILE_AUDIO},
};

static uint16_t color_file_ext(const char *path) {
  const char *dot = strrchr(path, '.');
  if (dot == NULL || dot == path)
    return TB_DEFAULT;

  for (size_t i = 0; i < sizeof(EXT_COLORS) / sizeof(EXT_COLORS[0]); i++) {
    if (strcasecmp(dot + 1, EXT_COLORS[i].ext) == 0)
      return EXT_COLORS[i].color;
  }
  return TB_DEFAULT;
}

uint16_t color_file(const unsigned char d_type, const char *path) {
  switch (d_type) {
  case DT_DIR:
    return COLOR_FILE_DIR;
  case DT_LNK:
    return COLOR_FILE_LINK;
  default:
    if (OPT_COLOR_EXT && path != NULL) {
      const uint16_t ec = color_file_ext(path);
      if (ec != TB_DEFAULT)
        return ec;
    }
    return (OPT_COLOR_EXEC && path != NULL && access(path, X_OK) == 0) ? COLOR_FILE_EXEC : COLOR_FILE_NORMAL;
  }
}

// --- ANSI SGR parser ---

typedef struct {
  uint16_t fg;
  uint16_t bg;
} ansi_state_t;

static inline void ansi_state_reset(ansi_state_t *state) {
  state->fg = TB_DEFAULT;
  state->bg = TB_DEFAULT;
}

// Mask to clear basic color (0x00-0x08) and TB_BRIGHT when setting a new foreground/background color
#define TB_COLOR_CLR 0x400fu

// Map ANSI color code to termbox2 attribute.
// code: 0-7 for basic colors (30-37), same 0-7 for bright colors (90-97, caller adds TB_BRIGHT).
static inline uint16_t ansi_idx_to_tb(const int idx) {
  static const uint16_t map[8] = {TB_BLACK, TB_RED, TB_GREEN, TB_YELLOW, TB_BLUE, TB_MAGENTA, TB_CYAN, TB_WHITE};
  return map[idx];
}

// Parse one CSI sequence starting at s (must point to '\033').
// If it is an SGR (Select Graphic Rendition) sequence (final byte 'm'),
// update state accordingly. Non-SGR CSI sequences are silently consumed.
// Returns pointer to the first byte after the entire CSI sequence.
static const char *ansi_parse_csi(const char *s, ansi_state_t *state) {
  ++s; // skip ESC
  if (*s != '[')
    return s;
  ++s; // skip '['

  int params[16];
  int nparams = 0;
  int current = -1;

  for (;;) {
    if (*s == '\0')
      return s;
    if (*s >= '0' && *s <= '9') {
      if (current == -1)
        current = 0;
      current = current * 10 + (*s - '0');
      ++s;
    } else if (*s == ';') {
      if (current != -1) {
        if (nparams < 16)
          params[nparams++] = current;
        current = -1;
      } else {
        // empty parameter means 0
        if (nparams < 16)
          params[nparams++] = 0;
      }
      ++s;
    } else if (*s >= '@' && *s <= '~') {
      // final byte
      if (current != -1 && nparams < 16)
        params[nparams++] = current;

      const char final = *s;
      if (final == 'm') {
        if (nparams == 0) {
          ansi_state_reset(state);
        }
        for (int i = 0; i < nparams; i++) {
          switch (params[i]) {
          case 0:
            ansi_state_reset(state);
            break;
          case 1:
            state->fg |= TB_BOLD;
            break;
          case 4:
            state->fg |= TB_UNDERLINE;
            break;
          case 7:
            state->fg |= TB_REVERSE;
            break;
          case 22:
            state->fg &= ~TB_BOLD;
            break;
          case 24:
            state->fg &= ~TB_UNDERLINE;
            break;
          case 27:
            state->fg &= ~TB_REVERSE;
            break;
          case 30:
          case 31:
          case 32:
          case 33:
          case 34:
          case 35:
          case 36:
          case 37:
            state->fg = (state->fg & ~TB_COLOR_CLR) | ansi_idx_to_tb(params[i] - 30);
            break;
          case 38:
            // extended fg: 38;5;n (256-color) or 38;2;r;g;b (truecolor)
            // We can't represent these in TB_OUTPUT_NORMAL, so just skip sub-params.
            if (i + 1 < nparams && params[i + 1] == 5) {
              i += 2; // skip ;5;n
            } else if (i + 1 < nparams && params[i + 1] == 2) {
              i += 4; // skip ;2;r;g;b
            }
            break;
          case 39:
            state->fg &= ~TB_COLOR_CLR;
            break;
          case 40:
          case 41:
          case 42:
          case 43:
          case 44:
          case 45:
          case 46:
          case 47:
            state->bg = (state->bg & ~TB_COLOR_CLR) | ansi_idx_to_tb(params[i] - 40);
            break;
          case 48:
            // extended bg
            if (i + 1 < nparams && params[i + 1] == 5) {
              i += 2;
            } else if (i + 1 < nparams && params[i + 1] == 2) {
              i += 4;
            }
            break;
          case 49:
            state->bg &= ~TB_COLOR_CLR;
            break;
          case 90:
          case 91:
          case 92:
          case 93:
          case 94:
          case 95:
          case 96:
          case 97:
            state->fg = (state->fg & ~TB_COLOR_CLR) | ansi_idx_to_tb(params[i] - 90) | TB_BRIGHT;
            break;
          case 100:
          case 101:
          case 102:
          case 103:
          case 104:
          case 105:
          case 106:
          case 107:
            state->bg = (state->bg & ~TB_COLOR_CLR) | ansi_idx_to_tb(params[i] - 100) | TB_BRIGHT;
            break;
          }
        }
      }

      return s + 1;
    } else {
      ++s;
    }
  }

  assert(!"unreachable");
  return s;
}

// Count number of UTF-8 code points in the first len bytes
static int utf8_cell_count(const char *s, const int len) {
  int count = 0;
  for (int i = 0; i < len; i++)
    if (((unsigned char)s[i] & 0xC0) != 0x80)
      count++;
  return count;
}

// Skips any ANSI escape sequence starting at p (must point to '\033').
// Updates ANSI state for SGR sequences via ansi_parse_csi.
// Handles CSI, OSC/DCS/SOS/PM/APC, and simple escape sequences.
// Returns pointer to first byte after the escape sequence.
static const char *ansi_skip_escape(const char *p, const char *end, ansi_state_t *state) {
  if (*p != '\033')
    return p;
  if (p + 1 >= end)
    return p + 1;
  const char c = *(p + 1);
  if (c == '[') {
    return ansi_parse_csi(p, state);
  }
  if (c == ']' || c == 'P' || c == 'X' || c == '^' || c == '_') {
    p += 2;
    while (p < end && *p != '\033' && *p != '\a')
      p++;
    if (p < end && *p == '\a')
      p++;
    else if (p < end && *p == '\033')
      p += 2;
    return p;
  }
  return p + 2;
}

// Expands a tab at position x to the next tab stop.
// Writes spaces with given fg/bg to termbox.
// Returns the new x position after expansion.
static inline int ansi_expand_tab(const int x, const int y, const int max_x, const unsigned int tab_width,
                                  const uint16_t fg, const uint16_t bg) {
  int stop = ((x / tab_width) + 1) * tab_width;
  if (stop > max_x)
    stop = max_x;
  int nx = x;
  for (; nx < stop; nx++)
    tb_set_cell(nx, y, ' ', fg, bg);
  return nx;
}

// Finds the end of the next text segment (stops at '\033').
// Returns pointer to the found byte, or end if neither was found.
static inline const char *ansi_find_seg_end(const char *p, const char *end) {
  while (p < end && *p != '\033' && *p != '\t')
    p++;
  return p;
}

// Renders text with ANSI escape support.  If wrap is true, text wraps at max_x
// and y is incremented for each new line (clipped at bottom_y).  If wrap is
// false, text clips at max_x (same-line).  state tracks ANSI attributes across
// calls.  Returns the new x position after rendering.
static int render_ansi_str(const char *start, const int len, int x, int *y, const int max_x, const bool wrap,
                           const unsigned int tab_width, int bottom_y, bool *truncated, ansi_state_t *state) {
  const int x_start = x;
  const char *p = start;
  const char *line_end = start + len;

  while (p < line_end) {
    if (*p == '\033') {
      p = ansi_skip_escape(p, line_end, state);
      continue;
    }
    if (*p == '\t') {
      x = ansi_expand_tab(x, *y, max_x, tab_width, state->fg, state->bg);
      p++;
      continue;
    }

    const char *seg_start = p;
    p = ansi_find_seg_end(p, line_end);

    const int seg_bytes = (int)(p - seg_start);
    if (seg_bytes > 0 && x < max_x) {
      const int seg_chars = utf8_cell_count(seg_start, seg_bytes);
      const int avail = max_x - x;

      if (wrap && avail < seg_chars) {
        const char *chunk = seg_start;
        int remaining = seg_chars;
        while (remaining > 0) {
          if (*truncated)
            return x;
          const int space = max_x - x;
          if (space == 0) {
            (*y)++;
            if (*y >= bottom_y) {
              *truncated = true;
              return x;
            }
            x = x_start;
          }
          const int take = MIN(remaining, space);
          const char *chunk_end = chunk;
          for (int j = 0; j < take; j++)
            chunk_end += tb_utf8_char_length(*chunk_end);
          tb_printf(x, *y, state->fg, state->bg, "%.*s", (int)(chunk_end - chunk), chunk);
          x += take;
          remaining -= take;
          chunk = chunk_end;
        }
      } else {
        const int take = MIN(seg_chars, avail);
        const char *render_end = seg_start;
        for (int j = 0; j < take; j++)
          render_end += tb_utf8_char_length(*render_end);
        const int byte_len = (int)(render_end - seg_start);
        tb_printf(x, *y, state->fg, state->bg, "%.*s", byte_len, seg_start);
        x += take;
      }
    }
  }
  return x;
}
