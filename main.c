#include "nav.c"

static void main_exit(void) {
  tb_shutdown();
  free(g_username);
  free(g_hostname);
  free(g_homepath);

  if (g_namelist_left != NULL) {
    for (int i = 0; i < g_items_in_left_dir; i++) {
      free(g_namelist_left[i]);
    }
    free(g_namelist_left);
  }

  if (g_namelist_middle != NULL) {
    for (int i = 0; i < g_items_in_middle_dir; i++) {
      free(g_namelist_middle[i]);
    }
    free(g_namelist_middle);
  }

  if (g_namelist_right != NULL) {
    for (int i = 0; i < g_items_in_right_dir; i++) {
      free(g_namelist_right[i]);
    }
    free(g_namelist_right);
  }
}

int main(int argc, char **argv) {
  if (argc == 2 && chdir(argv[1]) == -1) {
    switch (errno) {
    case ENOTDIR: {
      char *p = argv[1] + strlen(argv[1]) - 1;
      while (*p != '/')
        --p;
      *p = '\0';

      if (chdir(argv[1]) == -1) {
        if (errno == ENOTDIR) {
          set_cursor_idx_to_name(argv[1]);
        } else {
          fprintf(stderr, "chdir to %s failed: %s\n", argv[1], strerror(errno));
          return 1;
        }
      } else {
        set_cursor_idx_to_name(p + 1);
      }
      break;
    }
    default:
      fprintf(stderr, "chdir to %s failed: %s\n", argv[1], strerror(errno));
      return 1;
    }
  }

  if (!getcwd(g_cwd, sizeof(g_cwd))) {
    fprintf(stderr, "getcwd failed: %s\n", strerror(errno));
    return 1;
  }

  const char *username = getenv("USER");
  if (!username) {
    fprintf(stderr, "Failed to get username from environment\n");
    return 1;
  }
  g_username = strdup(username);
  assert(g_username);
  g_username_len = strlen(g_username);

  g_hostname = malloc(_POSIX_HOST_NAME_MAX + 1);
  assert(g_hostname);
  if (gethostname(g_hostname, _POSIX_HOST_NAME_MAX + 1) != 0) {
    fprintf(stderr, "Failed to get hostname from environment\n");
    free(g_username);
    free(g_hostname);
    return 1;
  }
  g_hostname_len = strlen(g_hostname);

  const char *home_path = getenv("HOME");
  if (!home_path) {
    fprintf(stderr, "Failed to get home path from environment\n");
    free(g_username);
    free(g_hostname);
    return 1;
  }
  g_homepath = strdup(home_path);
  assert(g_homepath);
  g_homepath_len = strlen(g_homepath);

  int repeat = 0;
  struct tb_event ev;

  tb_init();
  if (OPT_MOUSE)
    tb_set_input_mode(TB_INPUT_ESC | TB_INPUT_MOUSE);
  copy_read_clipboard();

  for (;;) {
    draw_screen(repeat);

    if (OPT_POLL_INTERVAL_MS > 0 && (OPT_POLL_CLIPBOARD || OPT_POLL_DIR_CHANGES)) {
      const int ret = tb_peek_event(&ev, OPT_POLL_INTERVAL_MS);
      if (ret == TB_ERR_NO_EVENT) {
        if (OPT_POLL_CLIPBOARD)
          copy_read_clipboard();
        if (OPT_POLL_DIR_CHANGES) {
          if (OPT_POLL_DIR_CHANGES_MTIME) {
            struct stat _st;

            if (stat(g_cwd, &_st) == 0 && !MTIM_EQ(_st.st_mtim, g_last_mtim_middle))
              g_update.dir_middle = true;

            if (strcmp(g_cwd, "/") != 0) {
              if (stat("../", &_st) == 0 && !MTIM_EQ(_st.st_mtim, g_last_mtim_left))
                g_update.dir_left = true;
            }

            if (g_cursor.name[0] != '\0' && g_namelist_middle != NULL && g_cursor.idx < g_items_in_middle_dir &&
                g_namelist_middle[g_cursor.idx]->d_type == DT_DIR) {
              char _path[PATH_MAX * 2];
              const int n = snprintf(_path, sizeof _path, "%s/%s", g_cwd, g_cursor.name);
              if (n >= 0 && n < (int)sizeof _path) {
                if (stat(_path, &_st) == 0 && !MTIM_EQ(_st.st_mtim, g_last_mtim_right))
                  g_update.dir_right = true;
              }
            }
          } else {
            g_update.dir_left = true;
            g_update.dir_middle = true;
            g_update.dir_right = true;
          }
        }
        continue;
      }
    } else {
      tb_poll_event(&ev);
    }

    switch (nav_handle_event(&ev, &repeat)) {
    case -1:
      main_exit();
      return 0;
    case 0:
      repeat = 0;
    }
  }

  return 0;
}
