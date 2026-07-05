#pragma once

struct {
  unsigned char key1;
  unsigned char key2;
  const char *cmd;
} KEY_COMMANDS[] = {
    {'k', 0, "nav_up"},
    {'j', 0, "nav_down"},
    {'h', 0, "nav_left"},
    {'l', 0, "nav_right"},
    {'g', 0, "nav_goto"},
    {'G', 0, "nav_bottom"},
    {' ', 0, "multi_select"},
    {'y', 0, "yank_copy"},
    {'d', 0, "yank_cut"},
    {'D', 0, "delete"},
    {'p', 0, "paste"},
    {'r', 0, "rename"},
    {'n', 0, "search_next"},
    {'N', 0, "search_prev"},
    {'/', 0, "search"},
    {'?', 0, "search"},
    {'f', 0, "find"},
    {'F', 0, "find_back"},
    {':', 0, "command"},
    {'S', 0, "shell"},
    {'q', 0, "quit"},
    {'-', 0, "nav_cd_prev"},
    {'c', 'h', ":cd ~"},
    {'c', 't', ":cd /tmp"},
    {'c', 'd', ":cd ~/Downloads"},
};

char *CMD_PREVIEW = "scope";
char *CMD_OPEN = "opener";
char *CMD_DELETE = "rm -rf";
char *CMD_MOVE = "mv";
char *CMD_COPY = "cp";

unsigned int TAB_WIDTH = 4;
unsigned int OPT_WRAP_SCROLL = 1;
unsigned int OPT_WRAP_SCAN = 1;
unsigned int OPT_NUMBER = 1;
unsigned int OPT_RELATIVE_NUMBER = 1;
unsigned int OPT_IGNORE_CASE = 1;
unsigned int OPT_INCSEARCH = 1;
unsigned int OPT_CMD_INDICATOR_DELAY_MS = 80;
unsigned int OPT_POLL_DIR_CHANGES_MTIME = 1;
unsigned int OPT_CURSOR_TO_NEW_FILE = 1;
unsigned int OPT_FULL_SHELL = 1;
unsigned int OPT_CMD_COMPLETE = 1;
unsigned int OPT_MULTISELECT = 1;
unsigned int OPT_CMD_HISTORY = 1;
unsigned int OPT_CURSOR_HISTORY = 1;
unsigned int OPT_POLL_INTERVAL_MS = 500;
unsigned int OPT_POLL_DIR_CHANGES = 1;
unsigned int OPT_POLL_CLIPBOARD = 1;
unsigned int OPT_COLOR_EXEC = 1;
unsigned int OPT_COLOR_EXT = 1;
unsigned int OPT_MOUSE = 1;
unsigned int OPT_IMAGE_SIXEL = 1;
