#include "test.c"

#include "../draw.c"

static void test_count_msg_lines(void) {
  // Empty string
  g_msg[0] = '\0';
  assert_int(count_msg_lines(), ==, 0);

  // Single line, no trailing newline
  strcpy(g_msg, "hello");
  assert_int(count_msg_lines(), ==, 1);

  // Single line, trailing newline
  strcpy(g_msg, "hello\n");
  assert_int(count_msg_lines(), ==, 1);

  // Two lines, no trailing newline
  strcpy(g_msg, "hello\nworld");
  assert_int(count_msg_lines(), ==, 2);

  // Two lines, trailing newline
  strcpy(g_msg, "hello\nworld\n");
  assert_int(count_msg_lines(), ==, 2);

  // Three lines
  strcpy(g_msg, "a\nb\nc");
  assert_int(count_msg_lines(), ==, 3);

  // Three lines, trailing newline
  strcpy(g_msg, "a\nb\nc\n");
  assert_int(count_msg_lines(), ==, 3);

  // Internal empty lines, trailing newlines stripped
  strcpy(g_msg, "hello\n\nworld\n\n");
  assert_int(count_msg_lines(), ==, 3);

  // Only newlines (all empty lines stripped)
  strcpy(g_msg, "\n\n\n");
  assert_int(count_msg_lines(), ==, 0);

  // Single newline
  strcpy(g_msg, "\n");
  assert_int(count_msg_lines(), ==, 0);
}

static void test_ansi_find_seg_end(void) {
  // Stops at tab
  {
    const char *s = "\tdef";
    const char *r = ansi_find_seg_end(s, s + 4);
    assert_int(r - s, ==, 0);
  }

  // Stops at escape
  {
    const char *s = "abc\033[0mdef";
    const char *r = ansi_find_seg_end(s, s + 10);
    assert_int(r - s, ==, 3);
  }

  // Stops at tab before escape
  {
    const char *s = "abc\t\033[0m";
    const char *r = ansi_find_seg_end(s, s + 8);
    assert_int(r - s, ==, 3);
  }

  // Goes to end with plain text
  {
    const char *s = "abcdef";
    const char *r = ansi_find_seg_end(s, s + 6);
    assert_int(r - s, ==, 6);
  }

  // Goes to end with empty string
  {
    const char *s = "";
    const char *r = ansi_find_seg_end(s, s);
    assert_int(r - s, ==, 0);
  }
}

static void test_clear_line(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  for (int i = 0; i < 40; i++)
    tb_set_cell(i, 5, 'X', TB_RED, TB_BLUE);

  clear_line(5);

  for (int i = 0; i < 80; i++) {
    struct tb_cell c = tb_fake_get_cell(i, 5);
    assert_int(c.ch, ==, ' ');
    assert_int(c.fg, ==, 0);
    assert_int(c.bg, ==, 0);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_clear_range(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  for (int y = 2; y < 5; y++)
    for (int x = 10; x < 30; x++)
      tb_set_cell(x, y, '#', TB_RED, TB_BLUE);

  clear_range(10, 20, 2, 5);

  for (int y = 2; y < 5; y++) {
    for (int x = 10; x < 30; x++) {
      struct tb_cell c = tb_fake_get_cell(x, y);
      assert_int(c.ch, ==, ' ');
      assert_int(c.fg, ==, 0);
      assert_int(c.bg, ==, 0);
    }
  }

  // Cell before the cleared range is untouched
  assert_int(tb_fake_get_cell(9, 2).ch, ==, ' ');
  // Row outside the cleared range is untouched
  assert_int(tb_fake_get_cell(10, 5).ch, ==, ' ');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_path_home(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cwd, "/home/user/projects", sizeof g_cwd);
  g_username = "user";
  g_username_len = 4;
  g_hostname = "host";
  g_hostname_len = 4;
  g_homepath = "/home/user";
  g_homepath_len = 10;
  strlcpy(g_cursor.name, "myfile.c", sizeof g_cursor.name);

  draw_path();

  // "user@host" occupies positions 0-8
  assert_int(tb_fake_get_cell(0, 0).fg, ==, COLOR_PATH_USER_HOST);
  assert_int(tb_fake_get_cell(4, 0).ch, ==, '@');

  // Gap between user@host and path (space at position 9)
  assert_int(tb_fake_get_cell(9, 0).ch, ==, ' ');

  // Path starts at offset = g_username_len + g_hostname_len + 2 = 10
  // ":" is written at 10 but immediately overwritten by "~"
  const int offset = g_username_len + g_hostname_len + 2;
  assert_int(tb_fake_get_cell(offset, 0).ch, ==, '~');
  assert_int(tb_fake_get_cell(offset + 1, 0).ch, ==, '/');
  assert_int(tb_fake_get_cell(offset, 0).fg, ==, COLOR_PATH_DIR);

  // Cursor name is printed after the abbreviated home path
  const int cursor_x = (int)(offset + strlen(g_cwd) - g_homepath_len + 2);
  assert_int(tb_fake_get_cell(cursor_x, 0).fg, ==, COLOR_PATH_CURSOR);
  assert_int(tb_fake_get_cell(cursor_x, 0).ch, ==, 'm');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_cursor_poll_event(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // Verify poll_event returns TB_ERR_NO_EVENT when queue is empty
  struct tb_event ev = {0};
  assert_int(tb_poll_event(&ev), ==, TB_ERR_NO_EVENT);

  // Push a key event and verify it's consumed
  tb_fake_push_char('a');
  assert_int(tb_poll_event(&ev), ==, TB_OK);
  assert_int(ev.type, ==, TB_EVENT_KEY);
  assert_int(ev.ch, ==, 'a');

  // Push a resize event
  tb_fake_push_resize(120, 40);
  assert_int(tb_poll_event(&ev), ==, TB_OK);
  assert_int(ev.type, ==, TB_EVENT_RESIZE);
  assert_int(ev.w, ==, 120);
  assert_int(ev.h, ==, 40);

  // Queue empty again
  assert_int(tb_poll_event(&ev), ==, TB_ERR_NO_EVENT);

  tb_shutdown();
  tb_fake_reset();
}

static void test_reload_dir_middle_empty(void) {
  const char *c = __func__;
  char *dir = test_create_dir(c, "empty");

  snprintf(g_cwd, sizeof g_cwd, "%s", dir);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  assert_int(g_items_in_middle_dir, ==, 0);
  assert_int(g_cursor.name[0], ==, '\0');

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_cursor_snapshot_and_jump(void) {
  const char *c = __func__;
  test_create_dir(c, "dir");
  test_create_file(c, "dir/a");
  test_create_file(c, "dir/b");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/dir", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  // snapshot current state
  cursor_snapshot_dir();
  assert_int(g_items_in_snapshot, >=, 2);

  // add a new file that isn't in snapshot
  test_create_file(c, "dir/newfile");

  // jump_to_new should find newfile
  g_update.dir_middle = true;
  g_cursor.idx = 99;
  cursor_jump_to_new();
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "newfile");

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_set_cursor_idx_to_name(void) {
  const char *c = __func__;
  test_create_dir(c, "dir");
  test_create_file(c, "dir/x");
  test_create_file(c, "dir/y");
  test_create_file(c, "dir/z");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/dir", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  set_cursor_idx_to_name("y");
  assert_int(g_cursor.idx, ==, 1);

  // not found: stays at last position
  set_cursor_idx_to_name("w");
  assert_int(g_cursor.idx, ==, 1);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_int_digits(void) {
  assert_int(int_digits(0), ==, 1);
  assert_int(int_digits(9), ==, 1);
  assert_int(int_digits(10), ==, 2);
  assert_int(int_digits(99), ==, 2);
  assert_int(int_digits(100), ==, 3);
  assert_int(int_digits(999), ==, 3);
  assert_int(int_digits(1000), ==, 4);
}

static void test_yank_bg(void) {
  g_yanked_is_move = true;
  assert_int(yank_bg(), ==, COLOR_YANK_MOVE);
  g_yanked_is_move = false;
  assert_int(yank_bg(), ==, COLOR_YANK_COPY);
}

static void test_is_yanked_entry(void) {
  g_yanked_count = 2;
  strlcpy(g_yanked_paths[0], "/tmp/yanked/one", sizeof g_yanked_paths[0]);
  strlcpy(g_yanked_paths[1], "/tmp/yanked/two", sizeof g_yanked_paths[0]);

  assert(is_yanked_entry("/tmp/yanked", "one"));
  assert(is_yanked_entry("/tmp/yanked", "two"));
  assert(!is_yanked_entry("/tmp/yanked", "three"));
  assert(!is_yanked_entry("/tmp/other", "one"));
}

static void test_is_selected_in_dir(void) {
  g_selected_count = 1;
  strlcpy(g_selected_paths[0], "/tmp/sel/file", sizeof g_selected_paths[0]);

  assert(is_selected_in_dir("/tmp/sel", "file"));
  assert(!is_selected_in_dir("/tmp/sel", "other"));
  assert(!is_selected_in_dir("/tmp", "file"));
}

static void test_search_name_matches(void) {
  // case-insensitive match
  strlcpy(g_current_command.chars, "foo", sizeof g_current_command.chars);
  assert(search_name_matches("FooBar"));
  assert(search_name_matches("myfoo"));
  assert(!search_name_matches("bar"));

  // empty pattern: always matches
  g_current_command.chars[0] = '\0';
  assert(search_name_matches("anything"));
}

static void test_search_name_matches_case_sensitive(void) {
  const unsigned int saved = OPT_IGNORE_CASE;
  OPT_IGNORE_CASE = 0;

  strlcpy(g_current_command.chars, "foo", sizeof g_current_command.chars);
  assert(!search_name_matches("FooBar"));
  assert(search_name_matches("myfoo"));
  assert(search_name_matches("foo"));
  assert(!search_name_matches("bar"));

  g_current_command.chars[0] = '\0';
  assert(search_name_matches("anything"));

  OPT_IGNORE_CASE = saved;
}

static void test_set_cursor_idx_to_search_no_wrap_forward(void) {
  const unsigned int saved = OPT_WRAP_SCAN;
  OPT_WRAP_SCAN = 0;

  const char *c = __func__;
  test_create_dir(c, "dir");
  test_create_file(c, "dir/alpha");
  test_create_file(c, "dir/bravo");
  test_create_file(c, "dir/charlie");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/dir", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  strlcpy(g_current_command.chars, "a", sizeof g_current_command.chars);
  g_cursor.idx = 99;
  set_cursor_idx_to_search(true, 3);
  assert_int(g_cursor.idx, ==, 99);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);

  OPT_WRAP_SCAN = saved;
}

static void test_set_cursor_idx_to_search_no_wrap_backward(void) {
  const unsigned int saved = OPT_WRAP_SCAN;
  OPT_WRAP_SCAN = 0;

  const char *c = __func__;
  test_create_dir(c, "dir2");
  test_create_file(c, "dir2/alpha");
  test_create_file(c, "dir2/bravo");
  test_create_file(c, "dir2/charlie");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/dir2", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  strlcpy(g_current_command.chars, "c", sizeof g_current_command.chars);
  g_cursor.idx = 99;
  set_cursor_idx_to_search(false, 0);
  assert_int(g_cursor.idx, ==, 99);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);

  OPT_WRAP_SCAN = saved;
}

static void test_strcasestr_impl(void) {
  // basic match
  assert(strcasestr("Hello World", "world") != NULL);
  // no match
  assert(strcasestr("Hello World", "xyz") == NULL);
  // empty needle matches everything
  assert(strcasestr("anything", "") != NULL);
  assert(*strcasestr("anything", "") == 'a');

  // case-insensitive
  char *r = strcasestr("FooBar", "oba");
  assert(r != NULL);
  assert_int(*r, ==, 'o');
}

static void test_filter_dir(void) {
  g_show_hidden = false;
  const char *c = __func__;
  test_create_dir(c, "filt");
  test_create_file(c, "filt/normal");
  test_create_file(c, "filt/.hidden");

  char dirpath[512];
  snprintf(dirpath, sizeof dirpath, "/tmp/%s/filt", c);

  struct dirent **entries = NULL;
  int n = scandir(dirpath, &entries, NULL, alphasort);
  assert_int(n, >=, 2);

  for (int i = 0; i < n; i++) {
    int r = filter_dir(entries[i]);
    if (strcmp(entries[i]->d_name, ".") == 0 || strcmp(entries[i]->d_name, "..") == 0) {
      assert_int(r, ==, 0);
    } else if (strcmp(entries[i]->d_name, ".hidden") == 0) {
      assert_int(r, ==, 0);
    } else {
      assert_int(r, ==, 1);
    }
    free(entries[i]);
  }
  free(entries);

  g_show_hidden = true;
  entries = NULL;
  n = scandir(dirpath, &entries, NULL, alphasort);
  bool found_hidden = false;
  for (int i = 0; i < n; i++) {
    int r = filter_dir(entries[i]);
    if (strcmp(entries[i]->d_name, ".") == 0 || strcmp(entries[i]->d_name, "..") == 0) {
      assert_int(r, ==, 0);
    } else {
      assert_int(r, ==, 1);
    }
    if (strcmp(entries[i]->d_name, ".hidden") == 0)
      found_hidden = true;
    free(entries[i]);
  }
  free(entries);
  assert(found_hidden);

  test_cleanup_files(c);
}

static void test_draw_status_command_with_completion(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_current_command.chars, "ec", sizeof g_current_command.chars);
  g_current_command.len = 2;
  g_current_command.cursor = 2;
  g_search_idx_before = -1;

  g_completing = true;
  g_match_count = 3;
  g_match_idx = 1;

  draw_status_command();

  assert_int(tb_fake_get_cell(3, 23).ch, ==, ' ');
  assert_int(tb_fake_get_cell(4, 23).ch, ==, '[');
  assert_int(tb_fake_get_cell(5, 23).ch, ==, '2');

  g_completing = false;
  g_match_count = 0;
  g_match_idx = -1;

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_status_command(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_current_command.chars, "cd /tmp", sizeof g_current_command.chars);
  g_current_command.len = 7;
  g_current_command.cursor = 7;
  g_search_idx_before = -1;

  draw_status_command();

  assert_int(tb_fake_get_cell(0, 23).ch, ==, ':');
  assert_int(tb_fake_get_cell(1, 23).ch, ==, 'c');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_status_prompt(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  draw_status_prompt("rename: ", "myfile", 3);

  assert_int(tb_fake_get_cell(0, 23).ch, ==, 'r');
  assert_int(tb_fake_get_cell(6, 23).ch, ==, ':');
  assert_int(tb_fake_get_cell(8, 23).ch, ==, 'm');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_status_running_command(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  draw_status_running_command();

  assert_int(tb_fake_get_cell(0, 23).ch, ==, '>');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_status_confirmation(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  draw_status_confirmation("delete ", "test.txt");

  assert_int(tb_fake_get_cell(0, 23).ch, ==, 'd');

  tb_shutdown();
  tb_fake_reset();
}

static void test_compare_dirs_first(void) {
  // Create simple mock dirent entries: only d_type and d_name matter
  struct dirent *a = calloc(1, sizeof(struct dirent));
  struct dirent *b = calloc(1, sizeof(struct dirent));

  // dir before file
  a->d_type = DT_DIR;
  strcpy(a->d_name, "alpha");
  b->d_type = DT_REG;
  strcpy(b->d_name, "beta");
  assert_int(compare_dirs_first((const struct dirent **)&a, (const struct dirent **)&b), ==, -1);

  // file after dir
  a->d_type = DT_REG;
  b->d_type = DT_DIR;
  assert_int(compare_dirs_first((const struct dirent **)&a, (const struct dirent **)&b), ==, 1);

  // both dirs: alphabetical
  a->d_type = DT_DIR;
  b->d_type = DT_DIR;
  strcpy(a->d_name, "apple");
  strcpy(b->d_name, "banana");
  assert_int(compare_dirs_first((const struct dirent **)&a, (const struct dirent **)&b), <, 0);

  // both files: alphabetical
  a->d_type = DT_REG;
  b->d_type = DT_REG;
  strcpy(a->d_name, "apple");
  strcpy(b->d_name, "banana");
  assert_int(compare_dirs_first((const struct dirent **)&a, (const struct dirent **)&b), <, 0);

  free(a);
  free(b);
}

static void test_selected_index(void) {
  g_selected_count = 0;
  assert_int(selected_index("/tmp/file"), ==, -1);

  g_selected_count = 3;
  strlcpy(g_selected_paths[0], "/tmp/foo", sizeof g_selected_paths[0]);
  strlcpy(g_selected_paths[1], "/tmp/bar", sizeof g_selected_paths[0]);
  strlcpy(g_selected_paths[2], "/tmp/baz", sizeof g_selected_paths[0]);

  assert_int(selected_index("/tmp/foo"), ==, 0);
  assert_int(selected_index("/tmp/bar"), ==, 1);
  assert_int(selected_index("/tmp/baz"), ==, 2);
  assert_int(selected_index("/tmp/nope"), ==, -1);
}

static void test_exec_check_path(void) {
  char buf[PATH_MAX];

  // returns ptr to buf on success
  const char *r = exec_check_path(buf, sizeof buf, "/tmp", "file");
  assert(r != NULL);
  assert(r == buf);
  assert_string_equal(buf, "/tmp/file");

  // buf too small: returns NULL
  r = exec_check_path(buf, 5, "/tmp", "file");
  assert(r == NULL);
}

static void test_exec_check_path_disabled(void) {
  const unsigned int saved = OPT_COLOR_EXEC;
  OPT_COLOR_EXEC = 0;

  char buf[PATH_MAX];
  const char *r = exec_check_path(buf, sizeof buf, "/tmp", "file");
  assert(r == NULL);

  OPT_COLOR_EXEC = saved;
}

static void test_is_selected_in_dir_disabled(void) {
  const unsigned int saved = OPT_MULTISELECT;
  OPT_MULTISELECT = 0;

  g_selected_count = 1;
  strlcpy(g_selected_paths[0], "/tmp/sel/file", sizeof g_selected_paths[0]);

  assert(!is_selected_in_dir("/tmp/sel", "file"));

  OPT_MULTISELECT = saved;
}

static void test_mouse_left_column_idx(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_items_in_left_dir = 10;
  g_left_column_idx = 5;

  // y out of range
  assert_int(mouse_left_column_idx(0), ==, -1);
  assert_int(mouse_left_column_idx(23), ==, -1);

  // valid y: start_idx = 0 (g_left_column_idx < tb_height - 2)
  assert_int(mouse_left_column_idx(1), ==, 0);
  assert_int(mouse_left_column_idx(5), ==, 4);

  // scroll offset: g_left_column_idx >= tb_height - 2
  g_left_column_idx = 30;
  assert_int(mouse_left_column_idx(1), ==, 9); // 30-(24-3) + 0 = 9

  // beyond range
  assert_int(mouse_left_column_idx(22), ==, -1);

  tb_shutdown();
  tb_fake_reset();
}

static void test_mouse_middle_column_idx(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_items_in_middle_dir = 15;

  // y out of range
  assert_int(mouse_middle_column_idx(0), ==, -1);
  assert_int(mouse_middle_column_idx(23), ==, -1);

  // valid y, default g_middle_start_idx = 0
  assert_int(mouse_middle_column_idx(1), ==, 0);
  assert_int(mouse_middle_column_idx(5), ==, 4);

  // beyond file count
  assert_int(mouse_middle_column_idx(20), ==, -1);

  tb_shutdown();
  tb_fake_reset();
}

static void test_mouse_right_column_idx(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_items_in_right_dir = 10;
  g_right_column_idx = 5;

  // y out of range
  assert_int(mouse_right_column_idx(0), ==, -1);
  assert_int(mouse_right_column_idx(23), ==, -1);

  // valid y
  assert_int(mouse_right_column_idx(1), ==, 0);

  // scroll offset
  g_right_column_idx = 30;
  assert_int(mouse_right_column_idx(1), ==, 9);

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_multiline_msg(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // single line
  {
    strcpy(g_msg, "hello world");
    g_msg_type = MSG_TYPE_INFO;
    int r = render_multiline_msg(tb_height() - 1, 1);
    assert_int(r, ==, 1);
    assert_int(tb_fake_get_cell(0, 23).ch, ==, 'h');
  }

  // multiple lines
  {
    strcpy(g_msg, "line1\nline2");
    g_msg_type = MSG_TYPE_INFO;
    int r = render_multiline_msg(tb_height() - 1, 2);
    assert_int(r, ==, 2);
  }

  // empty message
  {
    g_msg[0] = '\0';
    assert_int(render_multiline_msg(tb_height() - 1, 0), ==, 0);
  }

  // display_lines limited by bottom_y
  {
    strcpy(g_msg, "a\nb\nc");
    g_msg_type = MSG_TYPE_INFO;
    int r = render_multiline_msg(2, 3);
    assert_int(r, ==, 2); // only lines 0,1 displayed since bottom_y=2
  }

  // success message type
  {
    strcpy(g_msg, "ok");
    g_msg_type = MSG_TYPE_SUCCESS;
    render_multiline_msg(tb_height() - 1, 1);
    assert_int(tb_fake_get_cell(0, 23).ch, ==, 'o');
  }

  // error message type
  {
    strcpy(g_msg, "something went wrong");
    g_msg_type = MSG_TYPE_ERROR;
    render_multiline_msg(tb_height() - 1, 1);
    assert_int(tb_fake_get_cell(0, 23).ch, ==, 'E');
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_message(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strcpy(g_msg, "test message");
  g_msg_type = MSG_TYPE_INFO;
  draw_message();
  assert_int(g_msg_clear_top, ==, tb_height() - 1);

  // msg cleared after
  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_streaming_msg(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // basic message
  {
    strcpy(g_msg, "streaming output");
    g_msg_type = MSG_TYPE_INFO;
    bool truncated = draw_streaming_msg();
    assert(!truncated); // fits in one line
  }

  // with CWD_MARKER
  {
    strcpy(g_msg, "output--CWD_MARKER--/some/path");
    g_msg_type = MSG_TYPE_INFO;
    bool truncated = draw_streaming_msg();
    assert(!truncated);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_status_normal(void) {
  // empty directory: returns early without drawing
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    g_items_in_middle_dir = 0;
    draw_status_normal(0);
    assert_int(tb_fake_get_cell(0, 23).ch, ==, ' ');

    tb_shutdown();
    tb_fake_reset();
  }

  // basic status line with repeat
  {
    const char *c = __func__;
    test_create_dir(c, "sdir");
    test_create_file(c, "sdir/myfile");

    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/sdir", c);
    strlcpy(g_cursor.name, "myfile", sizeof g_cursor.name);
    g_items_in_middle_dir = 5;
    g_cursor.idx = 2;

    draw_status_normal(42);

    assert_int(tb_fake_get_cell(0, 23).ch, !=, ' ');

    tb_shutdown();
    tb_fake_reset();
    test_cleanup_files(c);
  }
}

static void test_set_cursor_idx_to_search(void) {
  // forward: match charlie via "ch" substring
  {
    const char *c = __func__;
    test_create_dir(c, "srchf");
    test_create_file(c, "srchf/alpha");
    test_create_file(c, "srchf/bravo");
    test_create_file(c, "srchf/charlie");
    test_create_file(c, "srchf/delta");

    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/srchf", c);
    g_cursor.name[0] = '\0';
    g_update.dir_middle = true;
    reload_dir_middle();

    strlcpy(g_current_command.chars, "ch", sizeof g_current_command.chars);
    g_cursor.idx = 99;
    set_cursor_idx_to_search(true, 0);
    assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "charlie");

    // no match: cursor stays
    int saved = g_cursor.idx;
    strlcpy(g_current_command.chars, "xyz", sizeof g_current_command.chars);
    set_cursor_idx_to_search(true, 0);
    assert_int(g_cursor.idx, ==, saved);

    for (int i = 0; i < g_items_in_middle_dir; i++)
      free(g_namelist_middle[i]);
    free(g_namelist_middle);
    g_namelist_middle = NULL;
    test_cleanup_files(c);
  }

  // backward: match charlie via "ch" from end
  {
    const char *c = __func__;
    test_create_dir(c, "srchb2");
    test_create_file(c, "srchb2/alpha");
    test_create_file(c, "srchb2/bravo");
    test_create_file(c, "srchb2/charlie");
    test_create_file(c, "srchb2/delta");

    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/srchb2", c);
    g_cursor.name[0] = '\0';
    g_update.dir_middle = true;
    reload_dir_middle();

    strlcpy(g_current_command.chars, "ha", sizeof g_current_command.chars);
    const int last = g_items_in_middle_dir - 1;
    set_cursor_idx_to_search(false, last);
    // "ha" matches "alpha" (a-l-p-h-a) and "charlie" (c-h-a-r-l-i-e)
    // backward from end would find charlie first at idx 2
    assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "charlie");

    for (int i = 0; i < g_items_in_middle_dir; i++)
      free(g_namelist_middle[i]);
    free(g_namelist_middle);
    g_namelist_middle = NULL;
    test_cleanup_files(c);
  }

  // wrap: forward from idx 2 searches for "bbb", wraps to idx 1
  {
    const char *c = __func__;
    test_create_dir(c, "srchw2");
    test_create_file(c, "srchw2/aaa");
    test_create_file(c, "srchw2/bbb");
    test_create_file(c, "srchw2/ccc");
    test_create_file(c, "srchw2/z01");

    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/srchw2", c);
    g_cursor.name[0] = '\0';
    g_update.dir_middle = true;
    reload_dir_middle();

    // forward wrap: "bbb" from idx 2 -> checks ccc(no), z01(no), wraps: aaa(no), bbb(YES)
    strlcpy(g_current_command.chars, "bbb", sizeof g_current_command.chars);
    set_cursor_idx_to_search(true, 2);
    assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "bbb");

    // backward wrap: "ccc" from idx 1 -> checks bbb(no), aaa(no), wraps: z01(no), ccc(YES)
    strlcpy(g_current_command.chars, "ccc", sizeof g_current_command.chars);
    set_cursor_idx_to_search(false, 1);
    assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "ccc");

    for (int i = 0; i < g_items_in_middle_dir; i++)
      free(g_namelist_middle[i]);
    free(g_namelist_middle);
    g_namelist_middle = NULL;
    test_cleanup_files(c);
  }
}

static void test_cursor_snapshot_dir_disabled(void) {
  const unsigned int saved = OPT_CURSOR_TO_NEW_FILE;
  OPT_CURSOR_TO_NEW_FILE = 0;

  assert(g_namelist_snapshot == NULL);
  cursor_snapshot_dir();
  assert(g_namelist_snapshot == NULL);

  OPT_CURSOR_TO_NEW_FILE = saved;
}

static void test_cursor_jump_to_new_disabled(void) {
  const unsigned int saved = OPT_CURSOR_TO_NEW_FILE;
  OPT_CURSOR_TO_NEW_FILE = 0;

  g_cursor.idx = 42;
  cursor_jump_to_new();
  assert_int(g_cursor.idx, ==, 42);

  OPT_CURSOR_TO_NEW_FILE = saved;
}

static void test_draw_path_root(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cwd, "/", sizeof g_cwd);
  g_hostname = "host";
  g_hostname_len = 4;
  g_username = "user";
  g_username_len = 4;
  strlcpy(g_cursor.name, "rootfile", sizeof g_cursor.name);
  draw_path();

  tb_shutdown();
  tb_fake_reset();
}

static void test_reload_dir_middle_scandir_error(void) {
  const char *c = __func__;
  test_create_dir(c, "");
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s", c);
  test_cleanup_files(c);

  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  assert(g_namelist_middle == NULL);
  assert_int(g_items_in_middle_dir, ==, 0);
  assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
}

static void test_reload_dir_middle_no_mtim(void) {
  const unsigned int saved = OPT_POLL_DIR_CHANGES_MTIME;
  OPT_POLL_DIR_CHANGES_MTIME = 0;

  const char *c = __func__;
  test_create_dir(c, "dir");
  test_create_file(c, "dir/a");
  test_create_file(c, "dir/b");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/dir", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  g_last_mtim_middle = (struct timespec){1, 2};
  reload_dir_middle();
  assert_int(g_last_mtim_middle.tv_sec, ==, 1);
  assert_int(g_last_mtim_middle.tv_nsec, ==, 2);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);

  OPT_POLL_DIR_CHANGES_MTIME = saved;
}

static void test_draw_middle_column_with_numbers(void) {
  const char *c = __func__;
  test_create_dir(c, "dir");
  test_create_file(c, "dir/file");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/dir", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  const unsigned int saved_number = OPT_NUMBER;
  OPT_NUMBER = 1;

  draw_middle_column(15, 24);

  assert_int(tb_fake_get_cell(15, 1).ch, ==, '1');

  OPT_NUMBER = saved_number;

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;

  tb_shutdown();
  tb_fake_reset();
  test_cleanup_files(c);
}

static void test_draw_left_column(void) {
  const char *c = __func__;
  test_create_dir(c, "parent");
  test_create_file(c, "parent/sibling");
  test_create_dir(c, "parent/subdir");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/parent/subdir", c);
  g_update.dir_left = true;

  char prev_cwd[PATH_MAX];
  assert(getcwd(prev_cwd, sizeof prev_cwd) != NULL);
  assert_int(chdir(g_cwd), ==, 0);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  const unsigned int saved_mtime = OPT_POLL_DIR_CHANGES_MTIME;
  OPT_POLL_DIR_CHANGES_MTIME = 1;

  draw_left_column(0, 12);

  assert_int(tb_fake_get_cell(2, 1).ch, ==, 's');

  OPT_POLL_DIR_CHANGES_MTIME = saved_mtime;

  if (g_namelist_left != NULL) {
    for (int i = 0; i < g_items_in_left_dir; i++)
      free(g_namelist_left[i]);
    free(g_namelist_left);
    g_namelist_left = NULL;
  }

  tb_shutdown();
  tb_fake_reset();

  assert_int(chdir(prev_cwd), ==, 0);
  test_cleanup_files(c);
}

static void test_draw_right_column_directory(void) {
  const char *c = __func__;
  test_create_dir(c, "root");
  test_create_file(c, "root/file");
  test_create_dir(c, "root/child");
  test_create_file(c, "root/child/x");
  test_create_file(c, "root/child/y");
  test_create_file(c, "root/child/z");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/root", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  set_cursor_idx_to_name("child");
  strlcpy(g_cursor.name, "child", sizeof g_cursor.name);

  g_update.dir_right = true;

  char prev_cwd[PATH_MAX];
  assert(getcwd(prev_cwd, sizeof prev_cwd) != NULL);
  assert_int(chdir(g_cwd), ==, 0);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  const unsigned int saved_sixel = OPT_IMAGE_SIXEL;
  const unsigned int saved_mtime = OPT_POLL_DIR_CHANGES_MTIME;
  OPT_IMAGE_SIXEL = 1;
  OPT_POLL_DIR_CHANGES_MTIME = 1;

  draw_right_column(40, 38);

  assert_int(tb_fake_get_cell(42, 1).ch, ==, 'x');

  OPT_IMAGE_SIXEL = saved_sixel;
  OPT_POLL_DIR_CHANGES_MTIME = saved_mtime;

  if (g_namelist_right != NULL) {
    for (int i = 0; i < g_items_in_right_dir; i++)
      free(g_namelist_right[i]);
    free(g_namelist_right);
    g_namelist_right = NULL;
  }

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;

  tb_shutdown();
  tb_fake_reset();

  assert_int(chdir(prev_cwd), ==, 0);
  test_cleanup_files(c);
}

static void test_draw_path_nonhome(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cwd, "/etc", sizeof g_cwd);
  g_username = "user";
  g_username_len = 4;
  g_hostname = "host";
  g_hostname_len = 4;
  g_homepath = "/home/user";
  g_homepath_len = 10;
  strlcpy(g_cursor.name, "myfile", sizeof g_cursor.name);

  draw_path();

  const int offset = g_username_len + g_hostname_len + 2;
  assert_int(tb_fake_get_cell(offset, 0).ch, ==, '/');
  assert_int(tb_fake_get_cell(offset + 1, 0).ch, ==, 'e');
  assert_int(tb_fake_get_cell(offset + strlen(g_cwd) + 1, 0).ch, ==, 'm');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_left_column_root(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cwd, "/", sizeof g_cwd);
  draw_left_column(0, 12);

  for (int y = 1; y < tb_height() - 1; y++) {
    for (int x = 0; x < 13; x++) {
      assert_int(tb_fake_get_cell(x, y).ch, ==, ' ');
    }
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_middle_column_empty(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_items_in_middle_dir = 0;
  g_update.dir_middle = false;

  draw_middle_column(15, 24);

  assert_int(tb_fake_get_cell(16, 1).ch, ==, 'e');
  assert_int(tb_fake_get_cell(17, 1).ch, ==, 'm');
  assert_int(tb_fake_get_cell(18, 1).ch, ==, 'p');
  assert_int(tb_fake_get_cell(19, 1).ch, ==, 't');
  assert_int(tb_fake_get_cell(20, 1).ch, ==, 'y');

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_status_normal_lstat_fail(void) {
  memset(g_cwd, 'a', sizeof g_cwd - 1);
  g_cwd[sizeof g_cwd - 1] = '\0';
  strlcpy(g_cursor.name, "x", sizeof g_cursor.name);
  g_items_in_middle_dir = 5;

  g_msg[0] = '\0';
  g_msg_type = MSG_TYPE_INFO;

  draw_status_normal(0);

  assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
  assert(strstr(g_msg, "lstat") != NULL);
}

static void test_draw_status_command_completion_99plus(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_current_command.chars, "ec", sizeof g_current_command.chars);
  g_current_command.len = 2;
  g_current_command.cursor = 2;
  g_search_idx_before = -1;

  g_completing = true;
  g_match_count = COMPLETION_MAX_MATCHES;
  g_match_idx = 0;

  draw_status_command();

  assert_int(tb_fake_get_cell(4, 23).ch, ==, '[');
  assert_int(tb_fake_get_cell(5, 23).ch, ==, '1');
  assert_int(tb_fake_get_cell(6, 23).ch, ==, '/');
  assert_int(tb_fake_get_cell(7, 23).ch, ==, '9');
  assert_int(tb_fake_get_cell(8, 23).ch, ==, '9');
  assert_int(tb_fake_get_cell(9, 23).ch, ==, '+');

  g_completing = false;
  g_match_count = 0;
  g_match_idx = -1;

  tb_shutdown();
  tb_fake_reset();
}

static void test_is_yanked_entry_snprintf_fail(void) {
  char long_base[PATH_MAX];
  memset(long_base, 'a', PATH_MAX - 1);
  long_base[PATH_MAX - 1] = '\0';

  assert(!is_yanked_entry(long_base, "x"));
}

static void test_draw_left_column_scandir_error(void) {
  const char *c = __func__;
  test_create_dir(c, "errparent");
  test_create_dir(c, "errparent/child");

  char parent_path[PATH_MAX];
  snprintf(parent_path, sizeof parent_path, "/tmp/%s/errparent", c);
  char child_path[PATH_MAX];
  snprintf(child_path, sizeof child_path, "/tmp/%s/errparent/child", c);

  char prev_cwd[PATH_MAX];
  assert(getcwd(prev_cwd, sizeof prev_cwd) != NULL);
  assert_int(chdir(child_path), ==, 0);

  assert_int(chmod(parent_path, 0000), ==, 0);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/errparent/child", c);
  g_update.dir_left = true;

  draw_left_column(0, 12);

  assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
  assert(strstr(g_msg, "scandir") != NULL);

  chmod(parent_path, 0700);

  if (g_namelist_left != NULL) {
    for (int i = 0; i < g_items_in_left_dir; i++)
      free(g_namelist_left[i]);
    free(g_namelist_left);
    g_namelist_left = NULL;
  }

  tb_shutdown();
  tb_fake_reset();

  assert_int(chdir(prev_cwd), ==, 0);
  test_cleanup_files(c);
}

static void test_draw_left_column_empty(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_items_in_left_dir = 0;
  g_update.dir_left = false;

  draw_left_column(0, 12);

  for (int y = 1; y < tb_height() - 1; y++) {
    for (int x = 0; x < 13; x++) {
      assert_int(tb_fake_get_cell(x, y).ch, ==, ' ');
    }
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_draw_left_column_scroll(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cwd, "/tmp/testdir", sizeof g_cwd);
  g_items_in_left_dir = 50;
  g_left_column_idx = 45;
  g_update.dir_left = false;

  g_namelist_left = calloc(50, sizeof(*g_namelist_left));
  for (int i = 0; i < 50; i++) {
    g_namelist_left[i] = calloc(1, sizeof(struct dirent));
    g_namelist_left[i]->d_type = DT_REG;
    snprintf(g_namelist_left[i]->d_name, sizeof g_namelist_left[i]->d_name, "file%d", i);
  }

  draw_left_column(0, 12);

  assert_int(tb_fake_get_cell(2, 1).ch, ==, 'f');

  for (int i = 0; i < g_items_in_left_dir; i++)
    free(g_namelist_left[i]);
  free(g_namelist_left);
  g_namelist_left = NULL;

  tb_shutdown();
  tb_fake_reset();
}

static void test_reload_dir_middle_cursor_name_restore(void) {
  const char *c = __func__;
  test_create_dir(c, "namedir");
  test_create_file(c, "namedir/alpha");
  test_create_file(c, "namedir/bravo");
  test_create_file(c, "namedir/charlie");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/namedir", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  assert_int(g_items_in_middle_dir, ==, 3);

  strlcpy(g_cursor.name, "bravo", sizeof g_cursor.name);
  g_cursor.idx = 0;
  g_update.dir_middle = true;

  reload_dir_middle();

  assert_int(g_cursor.idx, ==, 1);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_draw_right_column_enoint(void) {
  const char *c = __func__;
  test_create_dir(c, "renoint");
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/renoint", c);

  char prev_cwd[PATH_MAX];
  assert(getcwd(prev_cwd, sizeof prev_cwd) != NULL);
  assert_int(chdir(g_cwd), ==, 0);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cursor.name, "nonexistent", sizeof g_cursor.name);
  g_update.dir_right = true;

  draw_right_column(40, 38);

  for (int x = 40; x < tb_width(); x++) {
    assert_int(tb_fake_get_cell(x, 1).ch, ==, ' ');
  }

  if (g_namelist_right != NULL) {
    for (int i = 0; i < g_items_in_right_dir; i++)
      free(g_namelist_right[i]);
    free(g_namelist_right);
    g_namelist_right = NULL;
  }

  tb_shutdown();
  tb_fake_reset();

  assert_int(chdir(prev_cwd), ==, 0);
  test_cleanup_files(c);
}

static void test_draw_right_column_scandir_error(void) {
  const char *c = __func__;
  test_create_dir(c, "errrdir");
  test_create_file(c, "errrdir/afile");

  char dir_path[PATH_MAX];
  snprintf(dir_path, sizeof dir_path, "/tmp/%s/errrdir", c);

  assert_int(chmod(dir_path, 0000), ==, 0);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cursor.name, dir_path, sizeof g_cursor.name);
  g_update.dir_right = true;

  draw_right_column(40, 38);

  chmod(dir_path, 0700);

  if (g_namelist_right != NULL) {
    for (int i = 0; i < g_items_in_right_dir; i++)
      free(g_namelist_right[i]);
    free(g_namelist_right);
    g_namelist_right = NULL;
  }

  tb_shutdown();
  tb_fake_reset();

  test_cleanup_files(c);
}

static void test_draw_right_column_scroll(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_cwd, "/tmp/testdir", sizeof g_cwd);
  strlcpy(g_cursor.name, "subdir", sizeof g_cursor.name);
  g_items_in_right_dir = 50;
  g_right_column_idx = 45;
  g_update.dir_right = false;

  g_namelist_right = calloc(50, sizeof(*g_namelist_right));
  for (int i = 0; i < 50; i++) {
    g_namelist_right[i] = calloc(1, sizeof(struct dirent));
    g_namelist_right[i]->d_type = DT_REG;
    snprintf(g_namelist_right[i]->d_name, sizeof g_namelist_right[i]->d_name, "file%d", i);
  }

  draw_right_column(40, 38);

  assert_int(tb_fake_get_cell(42, 1).ch, ==, 'f');

  for (int i = 0; i < g_items_in_right_dir; i++)
    free(g_namelist_right[i]);
  free(g_namelist_right);
  g_namelist_right = NULL;

  tb_shutdown();
  tb_fake_reset();
}

Test draw_tests[] = {
    {"/count_msg_lines", test_count_msg_lines},
    {"/ansi_find_seg_end", test_ansi_find_seg_end},
    {"/clear_line", test_clear_line},
    {"/clear_range", test_clear_range},
    {"/draw_path_home", test_draw_path_home},
    {"/draw/cursor_poll_event", test_draw_cursor_poll_event},
    {"/reload_dir_middle_empty", test_reload_dir_middle_empty},
    {"/cursor_snapshot_and_jump", test_cursor_snapshot_and_jump},
    {"/set_cursor_idx_to_name", test_set_cursor_idx_to_name},
    {"/int_digits", test_int_digits},
    {"/yank_bg", test_yank_bg},
    {"/is_yanked_entry", test_is_yanked_entry},
    {"/is_selected_in_dir", test_is_selected_in_dir},
    {"/search_name_matches", test_search_name_matches},
    {"/search_name_matches_case_sensitive", test_search_name_matches_case_sensitive},
    {"/set_cursor_idx_to_search_no_wrap_forward", test_set_cursor_idx_to_search_no_wrap_forward},
    {"/set_cursor_idx_to_search_no_wrap_backward", test_set_cursor_idx_to_search_no_wrap_backward},
    {"/strcasestr_impl", test_strcasestr_impl},
    {"/filter_dir", test_filter_dir},
    {"/draw_status_command", test_draw_status_command},
    {"/draw_status_command_with_completion", test_draw_status_command_with_completion},
    {"/draw_status_prompt", test_draw_status_prompt},
    {"/draw_status_running_command", test_draw_status_running_command},
    {"/draw_status_confirmation", test_draw_status_confirmation},
    {"/compare_dirs_first", test_compare_dirs_first},
    {"/selected_index", test_selected_index},
    {"/cursor_snapshot_dir_disabled", test_cursor_snapshot_dir_disabled},
    {"/cursor_jump_to_new_disabled", test_cursor_jump_to_new_disabled},
    {"/draw_path_root", test_draw_path_root},
    {"/reload_dir_middle_scandir_error", test_reload_dir_middle_scandir_error},
    {"/reload_dir_middle_no_mtim", test_reload_dir_middle_no_mtim},
    {"/exec_check_path", test_exec_check_path},
    {"/exec_check_path_disabled", test_exec_check_path_disabled},
    {"/is_selected_in_dir_disabled", test_is_selected_in_dir_disabled},
    {"/mouse_left_column_idx", test_mouse_left_column_idx},
    {"/mouse_middle_column_idx", test_mouse_middle_column_idx},
    {"/mouse_right_column_idx", test_mouse_right_column_idx},
    {"/render_multiline_msg", test_render_multiline_msg},
    {"/draw_message", test_draw_message},
    {"/draw_streaming_msg", test_draw_streaming_msg},
    {"/draw_status_normal", test_draw_status_normal},
    {"/set_cursor_idx_to_search", test_set_cursor_idx_to_search},
    {"/draw_middle_column_with_numbers", test_draw_middle_column_with_numbers},
    {"/draw_left_column", test_draw_left_column},
    {"/draw_left_column_empty", test_draw_left_column_empty},
    {"/draw_left_column_root", test_draw_left_column_root},
    {"/draw_left_column_scandir_error", test_draw_left_column_scandir_error},
    {"/draw_left_column_scroll", test_draw_left_column_scroll},
    {"/draw_middle_column_empty", test_draw_middle_column_empty},
    {"/draw_path_nonhome", test_draw_path_nonhome},
    {"/draw_right_column_directory", test_draw_right_column_directory},
    {"/draw_right_column_enoint", test_draw_right_column_enoint},
    {"/draw_right_column_scandir_error", test_draw_right_column_scandir_error},
    {"/draw_right_column_scroll", test_draw_right_column_scroll},
    {"/draw_status_command_completion_99plus", test_draw_status_command_completion_99plus},
    {"/draw_status_normal_lstat_fail", test_draw_status_normal_lstat_fail},
    {"/is_yanked_entry_snprintf_fail", test_is_yanked_entry_snprintf_fail},
    {"/reload_dir_middle_cursor_name_restore", test_reload_dir_middle_cursor_name_restore},
    {NULL, NULL},
};
