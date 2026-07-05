#pragma once

#include "color.c"
#include "global.h"
#include <errno.h>
#include <poll.h>
#include <string.h>
#include <unistd.h>

static bool g_sixel_active = false;
static unsigned int g_sixel_idle_max = 40;

// Returns: 0 = process ch normally, 1 = skip (ESC consumed), 2 = sixel detected
static int sixel_try_parse_char(bool *esc_waiting, const unsigned char ch, const unsigned char *tail,
                                const size_t tail_len, char *line_buf, size_t *line_len, char **data,
                                size_t *data_len) {
  if (*esc_waiting) {
    *esc_waiting = false;
    if (ch == 'P') {
      *data = malloc(2 + tail_len);
      if (*data) {
        (*data)[0] = 0x1B;
        (*data)[1] = 'P';
        if (tail_len > 0)
          memcpy(*data + 2, tail, tail_len);
        *data_len = 2 + tail_len;
      } else {
        *data_len = 0;
      }
      return 2;
    }
    line_buf[(*line_len)++] = 0x1B;
    return 0;
  }

  if (ch == 0x1B) {
    *esc_waiting = true;
    return 1;
  }

  return 0;
}

static void sixel_clear_active(const int offset_x) {
  if (!g_sixel_active)
    return;
  g_sixel_active = false;
  for (int row = 1; row < tb_height() - 1; row++) {
    char clear_seq[16];
    const int clear_len = snprintf(clear_seq, sizeof clear_seq, "\033[%d;%dH\033[K", row + 1, offset_x + 1);
    for (size_t w = 0; w < (size_t)clear_len;) {
      const ssize_t r = write(global.wfd, clear_seq + w, (size_t)clear_len - w);
      if (r < 0) {
        if (errno == EINTR)
          continue;
        break;
      }
      w += (size_t)r;
    }
  }
}

static bool sixel_display(const int pipefd, char **data, const size_t initial_len, char *read_buf,
                          const size_t read_cap, const unsigned int my_generation, const int preview_x,
                          const int preview_width) {
  size_t cap = initial_len + BUF_SIZE * 16;
  char *buf = realloc(*data, cap);
  if (!buf)
    return true; // treat as stale on OOM
  *data = buf;
  size_t total = initial_len;

  bool stale = false;
  int idle_count = 0;
  for (;;) {
    pthread_mutex_lock(&g_preview_mutex);
    stale = (g_preview_generation != my_generation);
    pthread_mutex_unlock(&g_preview_mutex);
    if (stale)
      break;

    struct pollfd rpfd = {.fd = pipefd, .events = POLLIN | POLLHUP};
    const int rp = poll(&rpfd, 1, 50);
    if (rp > 0) {
      idle_count = 0;
      const ssize_t rn = read(pipefd, read_buf, read_cap);
      if (rn > 0) {
        const size_t need = total + (size_t)rn;
        if (need > cap) {
          cap = need * 2;
          char *tmp = realloc(*data, cap);
          if (!tmp)
            break;
          *data = tmp;
        }
        memcpy(*data + total, read_buf, (size_t)rn);
        total += (size_t)rn;
      } else if (rn == 0) {
        break;
      } else {
        if (errno != EAGAIN && errno != EWOULDBLOCK)
          break;
      }
    } else if (rp == 0) {
      idle_count++;
      if ((unsigned int)idle_count >= g_sixel_idle_max)
        break;
    } else {
      break;
    }
  }

  if (stale)
    return true;

  pthread_mutex_lock(&g_preview_mutex);
  stale = (g_preview_generation != my_generation);
  pthread_mutex_unlock(&g_preview_mutex);

  if (!stale) {
    size_t write_len = total;
    for (size_t k = total; k >= 2; k--) {
      if ((*data)[k - 1] == '\\' && (unsigned char)(*data)[k - 2] == 0x1B) {
        write_len = k;
        break;
      }
    }

    pthread_mutex_lock(&g_tb_mutex);
    const int preview_bottom = tb_height() - (g_msg_line_count ? g_msg_line_count : 1);
    for (int cy = 1; cy < preview_bottom; cy++)
      for (int cx = preview_x; cx < preview_x + preview_width; cx++)
        tb_set_cell(cx, cy, ' ', COLOR_DEFAULT, COLOR_DEFAULT);
    tb_present();
    char pos[16];
    const int pos_len = snprintf(pos, sizeof pos, "\033[%d;%dH", 2, preview_x + 1);
    for (size_t w = 0; w < (size_t)pos_len;) {
      const ssize_t r = write(global.wfd, pos + w, (size_t)pos_len - w);
      if (r < 0) {
        if (errno == EINTR)
          continue;
        break;
      }
      w += (size_t)r;
    }
    for (size_t w = 0; w < write_len;) {
      const ssize_t r = write(global.wfd, *data + w, write_len - w);
      if (r < 0) {
        if (errno == EINTR)
          continue;
        break;
      }
      w += (size_t)r;
    }
    g_sixel_active = true;
    pthread_mutex_unlock(&g_tb_mutex);
  }

  return stale;
}
