#pragma once

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define BUF_SIZE 4096

#ifndef TEST_CONFIG
#include "config.h"
#endif
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/stat.h>

typedef enum {
  MODE_NORMAL,
  MODE_COMMAND,
} modes_t;

typedef enum {
  MSG_TYPE_INFO,
  MSG_TYPE_SUCCESS,
  MSG_TYPE_ERROR,
} msg_type_t;

static int g_left_column_idx = 0;
static int g_right_column_idx = 0;

#define CURSOR_HISTORY_MAX (PATH_MAX / 2)
static int g_cursor_history[CURSOR_HISTORY_MAX]; // ~8KB on Linux
static int g_cursor_history_count = 0;

static char g_msg[BUF_SIZE] = "";
static msg_type_t g_msg_type;
static int g_msg_line_count = 0;

static char *g_username;
static int g_username_len;
static char *g_hostname;
static int g_hostname_len;
static char *g_homepath;
static int g_homepath_len;

static bool g_show_hidden = false;

static bool g_preview_needs_redraw = false;

static pthread_mutex_t g_preview_mutex = PTHREAD_MUTEX_INITIALIZER;
static unsigned int g_preview_generation = 0;

static struct {
  char name[256];
  int idx;
} g_cursor;

static modes_t g_current_mode = MODE_NORMAL;

static bool g_yanked_is_move = false;

#define MAX_SELECTED 64
static int g_selected_count = 0;
static char g_selected_paths[MAX_SELECTED][PATH_MAX]; // ~256KB on Linux
static int g_yanked_count = 0;
static char g_yanked_paths[MAX_SELECTED][PATH_MAX];

static char g_cwd[PATH_MAX] = ".";
static char g_prev_cwd[PATH_MAX] = "";

static int g_items_in_left_dir = 0;
static int g_items_in_middle_dir = 0;
static int g_items_in_right_dir = 0;
static int g_search_idx_before = -1;

static char **g_namelist_snapshot = NULL;
static int g_items_in_snapshot = 0;

static struct {
  bool dir_left;
  bool dir_middle;
  bool dir_right;
} g_update = {true, true, true};

#define MTIM_EQ(a, b) ((a).tv_sec == (b).tv_sec && (a).tv_nsec == (b).tv_nsec)

static struct timespec g_last_mtim_left;
static struct timespec g_last_mtim_middle;
static struct timespec g_last_mtim_right;

static struct dirent **g_namelist_left = NULL;
static struct dirent **g_namelist_middle = NULL;
static struct dirent **g_namelist_right = NULL;
static pthread_mutex_t g_tb_mutex = PTHREAD_MUTEX_INITIALIZER;

static struct {
  char chars[BUF_SIZE];
  int len; // without NUL-termination
  int cursor;
} g_current_command;
