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

  // empty needle matches everything
  g_current_command.chars[0] = '\0';
  assert(search_name_matches("anything"));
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
    {"/strcasestr_impl", test_strcasestr_impl},
    {"/filter_dir", test_filter_dir},
    {"/draw_status_command", test_draw_status_command},
    {"/draw_status_prompt", test_draw_status_prompt},
    {"/draw_status_running_command", test_draw_status_running_command},
    {"/draw_status_confirmation", test_draw_status_confirmation},
    {NULL, NULL},
};
