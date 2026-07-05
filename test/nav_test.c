#include "test.c"

#include "../nav.c"

static void test_locate_forward(void) {
  const char *c = __func__;

  test_create_dir(c, "files");
  test_create_file(c, "files/apple");
  test_create_file(c, "files/avocado");
  test_create_file(c, "files/banana");
  test_create_file(c, "files/blueberry");
  test_create_file(c, "files/cherry");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  // Forward from start finds first 'a' (apple, alphabetically)
  assert(set_cursor_idx_to_locate(true, 0, 'a'));
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "apple");

  // Forward from next finds second 'a' (avocado)
  assert(set_cursor_idx_to_locate(true, g_cursor.idx + 1, 'a'));
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "avocado");

  // Forward from beyond last wraps to first 'a'
  assert(set_cursor_idx_to_locate(true, g_cursor.idx + 1, 'a'));
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "apple");

  // Forward find 'c'
  assert(set_cursor_idx_to_locate(true, 0, 'c'));
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "cherry");

  // No match returns false
  assert(!set_cursor_idx_to_locate(true, 0, 'z'));

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_locate_backward(void) {
  const char *c = __func__;

  test_create_dir(c, "files");
  test_create_file(c, "files/apple");
  test_create_file(c, "files/avocado");
  test_create_file(c, "files/banana");
  test_create_file(c, "files/blueberry");
  test_create_file(c, "files/cherry");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  // Backward from end finds first 'a' going backward (avocado at idx 1)
  const int last = g_items_in_middle_dir - 1;
  assert(set_cursor_idx_to_locate(false, last, 'a'));
  assert(g_cursor.idx == 1);
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "avocado");

  // Backward from 0 with 'a' finds apple at 0 (before wrapping)
  assert(set_cursor_idx_to_locate(false, g_cursor.idx - 1, 'a'));
  assert(g_cursor.idx == 0);
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "apple");

  // Backward from 0 with 'b' wraps to last 'b' (blueberry at idx 3)
  assert(set_cursor_idx_to_locate(false, 0, 'b'));
  assert(g_cursor.idx == 3);
  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "blueberry");

  // No match returns false
  assert(!set_cursor_idx_to_locate(false, last, 'z'));

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_cursor_history_multi_back(void) {
  const char *c = __func__;
  test_create_dir(c, "root");
  test_create_dir(c, "root/L1a");
  test_create_file(c, "root/L1a/f1b");
  test_create_file(c, "root/L1a/f1c");
  test_create_file(c, "root/L1a/f1d");
  test_create_dir(c, "root/L1a/L2a");
  test_create_file(c, "root/L1a/L2a/f2b");
  test_create_file(c, "root/L1a/L2a/f2c");
  test_create_dir(c, "root/L1a/L2a/L3a");
  test_create_file(c, "root/L1a/L2a/L3a/file3a");
  test_create_file(c, "root/L1a/L2a/L3a/file3b");

  char path[500];
  snprintf(path, sizeof path, "/tmp/%s/root/L1a/L2a/L3a", c);
  assert_int(chdir(path), ==, 0);
  strlcpy(g_cwd, path, sizeof g_cwd);

  g_cursor.name[0] = '\0';
  g_cursor.idx = 1;       // on file3b in L3a listing
  g_right_column_idx = 3; // synthetic deeper cursor position
  g_left_column_idx = 0;  // L3a is at idx 0 in L2a listing
  nav_cursor_history_clear();
  assert_int(g_cursor_history_count, ==, 0);

  // Back 1: from L3a to L2a
  nav_dir_back();
  assert_int(g_cursor.idx, ==, 0);       // cursor on L3a in L2a
  assert_int(g_right_column_idx, ==, 1); // cursor on file3b in L3a listing
  assert_int(g_cursor_history_count, ==, 1);

  strlcpy(g_cursor.name, "L3a", sizeof g_cursor.name);
  g_left_column_idx = 0; // L2a at idx 0 in L1a

  // Back 2: from L2a to L1a
  nav_dir_back();
  assert_int(g_cursor.idx, ==, 0);       // cursor on L2a in L1a
  assert_int(g_right_column_idx, ==, 0); // cursor on L3a in L2a listing
  assert_int(g_cursor_history_count, ==, 2);

  // Forward 1: into L2a
  strlcpy(g_cursor.name, "L2a", sizeof g_cursor.name);
  nav_dir_enter();
  assert_int(g_cursor.idx, ==, 0);       // cursor on L3a in L2a
  assert_int(g_right_column_idx, ==, 1); // cursor on file3b in L3a listing
  assert_int(g_cursor_history_count, ==, 1);

  // Forward 2: into L3a
  strlcpy(g_cursor.name, "L3a", sizeof g_cursor.name);
  nav_dir_enter();
  assert_int(g_cursor.idx, ==, 1);       // cursor on file3b in L3a
  assert_int(g_right_column_idx, ==, 3); // restored deeper cursor
  assert_int(g_cursor_history_count, ==, 0);

  // Restore cwd and state for following tests
  assert_int(chdir("/tmp"), ==, 0);
  nav_cursor_history_clear();
  g_right_column_idx = 0;
  test_cleanup_files(c);
}

static void test_cursor_history_clear_on_move(void) {
  const char *c = __func__;
  test_create_dir(c, "root");
  test_create_dir(c, "root/aaa");
  test_create_file(c, "root/aaa/bbb");
  test_create_file(c, "root/zzz");

  char path[500];
  snprintf(path, sizeof path, "/tmp/%s/root/aaa", c);
  assert_int(chdir(path), ==, 0);
  strlcpy(g_cwd, path, sizeof g_cwd);

  g_cursor.name[0] = '\0';
  g_cursor.idx = 0;       // on bbb
  g_right_column_idx = 7; // synthetic
  g_left_column_idx = 0;  // aaa at idx 0 in root
  nav_cursor_history_clear();

  // Back: stack gains one entry
  nav_dir_back();
  assert_int(g_cursor_history_count, ==, 1);

  // Moving cursor in middle column should clear the stack
  nav_move_down(1);
  assert_int(g_cursor_history_count, ==, 0);
  assert_int(g_right_column_idx, ==, 0);

  assert_int(chdir("/tmp"), ==, 0);
  test_cleanup_files(c);
}

static void test_reload_dir_right_restores_cursor_by_name_same_dir(void) {
  const char *c = __func__;
  test_create_dir(c, "A");
  test_create_dir(c, "A/sub");  // dir, idx 0
  test_create_file(c, "A/zzz"); // file, idx 1

  char root[500];
  snprintf(root, sizeof root, "/tmp/%s", c);
  assert_int(chdir(root), ==, 0);
  strlcpy(g_cwd, root, sizeof g_cwd);

  strlcpy(g_cursor.name, "A", sizeof g_cursor.name);
  g_update.dir_right = true;
  g_right_column_idx = 0; // on "sub"
  assert_int(reload_dir_right(), ==, 0);
  assert_int(g_items_in_right_dir, ==, 2);
  assert_string_equal(g_namelist_right[0]->d_name, "sub");
  assert_string_equal(g_namelist_right[g_right_column_idx]->d_name, "sub");

  // Add a dir that sorts before "sub" so "sub" shifts from idx 0 to idx 1
  test_create_dir(c, "A/ahead");
  g_update.dir_right = true;
  // Keep g_right_column_idx = 0 (now stale, will point at "ahead" after reload)
  assert_int(reload_dir_right(), ==, 0);
  assert_int(g_items_in_right_dir, ==, 3);
  // Cursor must be restored by name to "sub" at its new index
  assert_int(g_right_column_idx, ==, 1);
  assert_string_equal(g_namelist_right[g_right_column_idx]->d_name, "sub");

  for (int i = 0; i < g_items_in_right_dir; i++)
    free(g_namelist_right[i]);
  free(g_namelist_right);
  g_namelist_right = NULL;
  g_items_in_right_dir = 0;
  assert_int(chdir("/tmp"), ==, 0);
  test_cleanup_files(c);
}

static void test_reload_dir_right_no_name_reuse_across_dirs(void) {
  const char *c = __func__;
  // A: dirs first then files. dirs: "clf" @0. files: "zzz" @1.
  test_create_dir(c, "A");
  test_create_dir(c, "A/clf");  // dir at idx 0 (namesake source)
  test_create_file(c, "A/zzz"); // file at idx 1
  // B: dirs first then files. dirs: "include" @0, "middle" @1. files: "clf" @2.
  // "clf" the file shares its name with A's "clf" directory.
  test_create_dir(c, "B");
  test_create_dir(c, "B/include"); // dir, intended cursor position
  test_create_dir(c, "B/middle");
  test_create_file(c, "B/clf"); // file, same name as A's dir

  char root[500];
  snprintf(root, sizeof root, "/tmp/%s", c);
  assert_int(chdir(root), ==, 0);
  strlcpy(g_cwd, root, sizeof g_cwd);

  // First scan A with cursor on "clf" (the dir, idx 0).
  strlcpy(g_cursor.name, "A", sizeof g_cursor.name);
  g_update.dir_right = true;
  g_right_column_idx = 0;
  assert_int(reload_dir_right(), ==, 0);
  assert_string_equal(g_namelist_right[g_right_column_idx]->d_name, "clf");
  assert(g_namelist_right[g_right_column_idx]->d_type == DT_DIR);

  // Navigate into B (different directory)
  strlcpy(g_cursor.name, "B", sizeof g_cursor.name);
  g_update.dir_right = true;
  g_right_column_idx = 0; // intended cursor on "include" in B
  assert_int(reload_dir_right(), ==, 0);
  assert_int(g_items_in_right_dir, ==, 3);
  assert_int(g_right_column_idx, ==, 0);
  assert_string_equal(g_namelist_right[g_right_column_idx]->d_name, "include");
  // Namesake file is present at a different index and untouched
  assert_string_equal(g_namelist_right[2]->d_name, "clf");
  assert(g_namelist_right[2]->d_type != DT_DIR);

  for (int i = 0; i < g_items_in_right_dir; i++)
    free(g_namelist_right[i]);
  free(g_namelist_right);
  g_namelist_right = NULL;
  g_items_in_right_dir = 0;
  assert_int(chdir("/tmp"), ==, 0);
  test_cleanup_files(c);
}

static void test_nav_handle_input_key(void) {
  char buf[32];
  int cursor, len;
  struct tb_event ev = {0};

  // ENTER
  {
    strcpy(buf, "test");
    cursor = 4;
    len = 4;
    ev.key = TB_KEY_ENTER;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 1);
  }

  // ESC
  {
    ev.key = TB_KEY_ESC;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, -1);
  }

  // ARROW_LEFT at cursor > 0
  {
    strcpy(buf, "test");
    cursor = 2;
    len = 4;
    ev.key = TB_KEY_ARROW_LEFT;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 1);
  }

  // ARROW_LEFT at cursor == 0 (no-op)
  {
    cursor = 0;
    ev.key = TB_KEY_ARROW_LEFT;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 0);
  }

  // ARROW_RIGHT at cursor < len
  {
    cursor = 1;
    len = 4;
    ev.key = TB_KEY_ARROW_RIGHT;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 2);
  }

  // ARROW_RIGHT at cursor == len (no-op)
  {
    cursor = 4;
    ev.key = TB_KEY_ARROW_RIGHT;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 4);
  }

  // CTRL_A -> move cursor to 0
  {
    cursor = 3;
    ev.key = TB_KEY_CTRL_A;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 0);
  }

  // HOME -> move cursor to 0
  {
    cursor = 2;
    ev.key = TB_KEY_HOME;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 0);
  }

  // CTRL_E -> move cursor to end
  {
    cursor = 0;
    len = 4;
    ev.key = TB_KEY_CTRL_E;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 4);
  }

  // END -> move cursor to end
  {
    cursor = 0;
    ev.key = TB_KEY_END;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 4);
  }

  // CTRL_U -> clear buffer
  {
    strcpy(buf, "hello");
    cursor = 3;
    len = 5;
    ev.key = TB_KEY_CTRL_U;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(buf[0], ==, '\0');
    assert_int(cursor, ==, 0);
    assert_int(len, ==, 0);
  }

  // BACKSPACE at cursor > 0
  {
    strcpy(buf, "abc");
    cursor = 1;
    len = 3;
    ev.key = TB_KEY_BACKSPACE;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 0);
    assert_int(len, ==, 2);
    assert_int(buf[0], ==, 'b');
    assert_int(buf[1], ==, 'c');
  }

  // BACKSPACE at cursor == 0 (no-op)
  {
    strcpy(buf, "abc");
    cursor = 0;
    len = 3;
    ev.key = TB_KEY_BACKSPACE;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(len, ==, 3);
    assert_int(cursor, ==, 0);
  }

  // BACKSPACE2 same as BACKSPACE
  {
    strcpy(buf, "abc");
    cursor = 1;
    len = 3;
    ev.key = TB_KEY_BACKSPACE2;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(len, ==, 2);
  }

  // default: insert character
  {
    strcpy(buf, "ab");
    cursor = 1;
    len = 2;
    ev.key = 0;
    ev.ch = 'X';
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(cursor, ==, 2);
    assert_int(len, ==, 3);
    assert_int(buf[1], ==, 'X');
  }

  // default: buffer full (len >= cap - 1) -> no insert
  {
    strcpy(buf, "abc");
    cursor = 0;
    len = 3;
    ev.key = 0;
    ev.ch = 'X';
    assert_int(nav_handle_input_key(&ev, buf, 3, &cursor, &len), ==, 0);
    assert_int(len, ==, 3);
    assert_int(cursor, ==, 0);
  }

  // default: ev.ch == 0 -> no insert
  {
    strcpy(buf, "abc");
    cursor = 0;
    len = 3;
    ev.key = 0;
    ev.ch = 0;
    assert_int(nav_handle_input_key(&ev, buf, 32, &cursor, &len), ==, 0);
    assert_int(len, ==, 3);
  }
}

static void test_nav_move_functions(void) {
  // nav_move_top
  {
    g_cursor.idx = 5;
    g_update.dir_right = false;
    nav_move_top();
    assert_int(g_cursor.idx, ==, 0);
    assert(g_update.dir_right);
  }

  // nav_move_to_line: same line (no update)
  {
    g_cursor.idx = 3;
    g_update.dir_right = false;
    g_right_column_idx = 99;
    nav_move_to_line(3);
    assert_int(g_cursor.idx, ==, 3);
    assert(!g_update.dir_right);
    assert_int(g_right_column_idx, ==, 99);
  }

  // nav_move_to_line: different line
  {
    nav_move_to_line(7);
    assert_int(g_cursor.idx, ==, 7);
    assert(g_update.dir_right);
    assert_int(g_right_column_idx, ==, 0);
  }

  // nav_move_bottom
  {
    g_items_in_middle_dir = 10;
    nav_move_bottom();
    assert_int(g_cursor.idx, ==, 9);
    assert(g_update.dir_right);
  }

  // nav_move_up: normal
  {
    g_cursor.idx = 5;
    g_items_in_middle_dir = 20;
    g_update.dir_right = false;
    nav_move_up(1);
    assert_int(g_cursor.idx, ==, 4);
    assert(g_update.dir_right);
  }

  // nav_move_up: at top, n=1, wrap sends to bottom
  {
    g_cursor.idx = 0;
    g_items_in_middle_dir = 5;
    g_update.dir_right = false;
    nav_move_up(1);
    assert_int(g_cursor.idx, ==, 4);
    assert(g_update.dir_right);
  }

  // nav_move_up: at top, n>1 -> move to top
  {
    g_cursor.idx = 0;
    g_items_in_middle_dir = 5;
    nav_move_up(2);
    assert_int(g_cursor.idx, ==, 0);
  }

  // nav_move_down: normal
  {
    g_cursor.idx = 3;
    g_items_in_middle_dir = 10;
    g_update.dir_right = false;
    nav_move_down(1);
    assert_int(g_cursor.idx, ==, 4);
    assert(g_update.dir_right);
  }

  // nav_move_down: at bottom, n=1, wrap sends to top
  {
    g_cursor.idx = 4;
    g_items_in_middle_dir = 5;
    g_update.dir_right = false;
    nav_move_down(1);
    assert_int(g_cursor.idx, ==, 0);
    assert(g_update.dir_right);
  }

  // nav_move_down: at bottom, n>1 -> move to bottom
  {
    g_cursor.idx = 4;
    g_items_in_middle_dir = 5;
    nav_move_down(2);
    assert_int(g_cursor.idx, ==, 4);
  }

  g_namelist_middle = NULL;
}

static void test_cursor_history_disabled(void) {
  const unsigned int saved = OPT_CURSOR_HISTORY;
  OPT_CURSOR_HISTORY = 0;

  g_cursor_history_count = 0;

  nav_cursor_history_push(5);
  assert_int(g_cursor_history_count, ==, 0);

  assert_int(nav_cursor_history_pop(), ==, 0);
  assert_int(g_cursor_history_count, ==, 0);

  OPT_CURSOR_HISTORY = saved;
}

static void test_nav_move_up_no_wrap(void) {
  const unsigned int saved = OPT_WRAP_SCROLL;
  OPT_WRAP_SCROLL = 0;

  g_cursor.idx = 0;
  g_items_in_middle_dir = 5;
  g_update.dir_right = false;
  nav_move_up(1);
  assert_int(g_cursor.idx, ==, 0);

  OPT_WRAP_SCROLL = saved;
}

static void test_nav_move_down_no_wrap(void) {
  const unsigned int saved = OPT_WRAP_SCROLL;
  OPT_WRAP_SCROLL = 0;

  g_cursor.idx = 4;
  g_items_in_middle_dir = 5;
  g_update.dir_right = false;
  nav_move_down(1);
  assert_int(g_cursor.idx, ==, 4);

  OPT_WRAP_SCROLL = saved;
}

static void test_nav_multi_select_disabled(void) {
  const char *c = __func__;
  test_create_dir(c, "msfiles");
  test_create_file(c, "msfiles/a");
  test_create_file(c, "msfiles/b");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/msfiles", c);
  g_selected_count = 0;
  g_cursor.name[0] = '\0';
  g_cursor.idx = 0;
  g_right_column_idx = 0;
  g_update.dir_middle = true;
  reload_dir_middle();

  const unsigned int saved = OPT_MULTISELECT;
  OPT_MULTISELECT = 0;

  assert_int(nav_multi_select(0), ==, 0);
  assert_int(g_selected_count, ==, 0);

  OPT_MULTISELECT = saved;

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_move_page_functions(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // nav_move_page_up
  {
    g_cursor.idx = 20;
    g_update.dir_right = false;
    nav_move_page_up();
    assert_int(g_cursor.idx, ==, 8); // 20 - 12 = 8
    assert(g_update.dir_right);
  }

  // nav_move_page_up clamps at 0
  {
    g_cursor.idx = 5;
    nav_move_page_up();
    assert_int(g_cursor.idx, ==, 0);
  }

  // nav_move_page_down
  {
    g_cursor.idx = 5;
    g_items_in_middle_dir = 30;
    g_update.dir_right = false;
    nav_move_page_down();
    assert_int(g_cursor.idx, ==, 17); // 5 + 12 = 17
    assert(g_update.dir_right);
  }

  // nav_move_page_down clamps at last item
  {
    g_cursor.idx = 25;
    g_items_in_middle_dir = 30;
    nav_move_page_down();
    assert_int(g_cursor.idx, ==, 29); // MIN(37, 29) = 29
  }

  tb_shutdown();
  tb_fake_reset();
  g_namelist_middle = NULL;
}

static void test_nav_handle_event_normal(void) {
  struct tb_event ev = {0};
  int repeat = 0;

  // ARROW_UP: moves up
  {
    g_cursor.idx = 5;
    g_items_in_middle_dir = 10;
    ev.key = TB_KEY_ARROW_UP;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 4);
  }

  // ARROW_DOWN: moves down
  {
    ev.key = TB_KEY_ARROW_DOWN;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 5);
  }

  // ARROW_UP with repeat
  {
    repeat = 3;
    g_cursor.idx = 10;
    ev.key = TB_KEY_ARROW_UP;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 7);
  }

  // ESC: clears msg if lines > 0
  {
    g_msg[0] = 'x';
    g_msg_line_count = 3;
    ev.key = TB_KEY_ESC;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_msg[0], ==, '\0');
    assert_int(g_msg_line_count, ==, 0);
  }

  // ENTER with msg line count > 0: clears msg, no dir enter
  {
    g_msg[0] = 'x';
    g_msg_line_count = 1;
    ev.key = TB_KEY_ENTER;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_msg[0], ==, '\0');
    assert_int(g_msg_line_count, ==, 0);
  }

  // ARROW_RIGHT with msg line count > 0: clears msg
  {
    g_msg[0] = 'x';
    g_msg_line_count = 2;
    ev.key = TB_KEY_ARROW_RIGHT;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_msg[0], ==, '\0');
    assert_int(g_msg_line_count, ==, 0);
  }

  // HOME: moves to top
  {
    g_cursor.idx = 5;
    ev.key = TB_KEY_HOME;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 0);
  }

  // END: moves to bottom
  {
    g_items_in_middle_dir = 10;
    ev.key = TB_KEY_END;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 9);
  }

  // CTRL_U: page up
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    g_cursor.idx = 20;
    ev.key = TB_KEY_CTRL_U;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 8);
    tb_shutdown();
    tb_fake_reset();
  }

  // PGUP: page up
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    g_cursor.idx = 20;
    ev.key = TB_KEY_PGUP;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 8);
    tb_shutdown();
    tb_fake_reset();
  }

  // CTRL_D: page down
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    g_cursor.idx = 5;
    g_items_in_middle_dir = 30;
    ev.key = TB_KEY_CTRL_D;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 17);
    tb_shutdown();
    tb_fake_reset();
  }

  // PGDN: page down
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    g_cursor.idx = 5;
    g_items_in_middle_dir = 30;
    ev.key = TB_KEY_PGDN;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 17);
    tb_shutdown();
    tb_fake_reset();
  }

  g_namelist_middle = NULL;
}

static void test_nav_handle_event(void) {
  struct tb_event ev = {0};
  int repeat = 0;

  // TB_EVENT_RESIZE
  {
    g_update.dir_right = false;
    g_preview_needs_redraw = false;
    ev.type = TB_EVENT_RESIZE;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    assert(g_update.dir_right);
    assert(g_preview_needs_redraw);
  }

  // TB_KEY_CTRL_H toggles show_hidden
  {
    g_show_hidden = false;
    g_update.dir_middle = false;
    g_update.dir_right = false;
    ev.type = TB_EVENT_KEY;
    ev.key = TB_KEY_CTRL_H;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    assert(g_show_hidden);
    assert(g_update.dir_middle);
    assert(g_update.dir_right);

    // toggle back off
    g_show_hidden = true;
    g_update.dir_middle = false;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    assert(!g_show_hidden);
  }

  // TB_KEY_CTRL_R forces refresh
  {
    g_update.dir_left = false;
    g_update.dir_middle = false;
    g_update.dir_right = false;
    g_preview_needs_redraw = false;
    ev.key = TB_KEY_CTRL_R;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    assert(g_update.dir_left);
    assert(g_update.dir_middle);
    assert(g_update.dir_right);
    assert(g_preview_needs_redraw);
  }

  // TB_KEY_CTRL_C returns -1 (quit)
  {
    ev.key = TB_KEY_CTRL_C;
    assert_int(nav_handle_event(&ev, &repeat), ==, -1);
  }

  // MODE_NORMAL delegates to nav_handle_event_normal
  {
    g_current_mode = MODE_NORMAL;
    g_cursor.idx = 5;
    g_items_in_middle_dir = 10;
    ev.key = TB_KEY_ARROW_UP;
    ev.ch = 0;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 4);
  }

  // TB_EVENT_MOUSE without OPT_MOUSE is no-op
  {
    ev.type = TB_EVENT_MOUSE;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
  }
}

static void test_nav_dir_back_root(void) {
  // nav_dir_back from "/" is a no-op
  {
    strlcpy(g_cwd, "/", sizeof g_cwd);
    int saved_idx = g_cursor.idx;
    nav_dir_back();
    assert_int(g_cursor.idx, ==, saved_idx);
  }
}

static void test_nav_search_next_prev(void) {
  // search_next with no search active
  {
    g_search_idx_before = -1;
    assert_int(nav_search_next(0), ==, 0);
  }

  // search_prev with no search active
  {
    g_search_idx_before = -1;
    assert_int(nav_search_prev(0), ==, 0);
  }
}

static void test_nav_cd_prev(void) {
  // no previous directory
  {
    g_prev_cwd[0] = '\0';
    assert_int(nav_cd_prev(0), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
  }

  // previous directory is the current cwd (valid)
  {
    strlcpy(g_cwd, "/tmp", sizeof g_cwd);
    strlcpy(g_prev_cwd, "/tmp", sizeof g_prev_cwd);
    g_cursor.idx = 5;
    g_right_column_idx = 3;
    assert_int(nav_cd_prev(0), ==, 0);
    assert_int(g_cursor.idx, ==, 0);
    assert_int(g_right_column_idx, ==, 0);
    assert(g_update.dir_left);
    assert(g_update.dir_middle);
    assert(g_update.dir_right);
  }
}

static void test_nav_multi_select(void) {
  const char *c = __func__;
  test_create_dir(c, "msfiles");
  test_create_file(c, "msfiles/a");
  test_create_file(c, "msfiles/b");
  test_create_file(c, "msfiles/c");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/msfiles", c);
  g_selected_count = 0;
  g_cursor.name[0] = '\0';
  g_cursor.idx = 0;
  g_right_column_idx = 0;

  g_update.dir_middle = true;
  reload_dir_middle();
  assert(g_namelist_middle != NULL);
  assert_int(g_items_in_middle_dir, ==, 3);

  // select item
  {
    g_cursor.idx = 0;
    assert_int(nav_multi_select(0), ==, 0);
    assert_int(g_selected_count, ==, 1);
  }

  // deselect same item
  {
    g_cursor.idx = 0;
    g_update.dir_middle = true;
    assert_int(nav_multi_select(0), ==, 0);
    assert_int(g_selected_count, ==, 0);
  }

  // max selected reached
  {
    g_selected_count = MAX_SELECTED;
    g_cursor.idx = 2;
    g_update.dir_middle = true;
    assert_int(nav_multi_select(0), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    test_assert_string_contains(g_msg, "max");
    g_selected_count = 0;
  }

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_get_confirmation(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // 'y' confirms
  {
    tb_fake_push_char('y');
    assert(nav_get_confirmation("delete ", "test") == true);
  }

  // 'Y' confirms
  {
    tb_fake_push_char('Y');
    assert(nav_get_confirmation("delete ", "test") == true);
  }

  // 'n' denies
  {
    tb_fake_push_char('n');
    assert(nav_get_confirmation("delete ", "test") == false);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_nav_get_prompt_char(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // basic prompt
  {
    g_msg[0] = '\0';
    tb_fake_push_char('f');
    assert_int(nav_get_prompt_char("find: "), ==, 'f');
  }

  // prompt with existing g_msg
  {
    strcpy(g_msg, "some message");
    g_msg_line_count = 0;
    tb_fake_push_char('b');
    assert_int(nav_get_prompt_char("find-back: "), ==, 'b');
    assert_int(g_msg_line_count, ==, 0);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_nav_find(void) {
  const char *c = __func__;
  test_create_dir(c, "files");
  test_create_file(c, "files/apple");
  test_create_file(c, "files/banana");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  g_left_column_idx = 0;

  // find forward matches 'a' -> apple
  {
    g_cursor.idx = 0;
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    tb_fake_push_char('a');
    assert_int(nav_find(0, true), ==, 0);
    assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "apple");
    tb_shutdown();
    tb_fake_reset();
  }

  // find no match shows error
  {
    g_cursor.idx = 0;
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    tb_fake_push_char('z');
    assert_int(nav_find(0, true), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    test_assert_string_contains(g_msg, "pattern not found");
    tb_shutdown();
    tb_fake_reset();
  }

  // find backward with no match
  {
    g_cursor.idx = 0;
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    tb_fake_push_char('z');
    assert_int(nav_find_backward(0), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    tb_shutdown();
    tb_fake_reset();
  }

  // find with empty dir
  {
    g_items_in_middle_dir = 0;
    assert_int(nav_find_forward(0), ==, 0);
  }

  g_items_in_middle_dir = 2;
  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_switch_mode(void) {
  // to command mode
  {
    g_current_mode = MODE_NORMAL;
    g_current_command.len = 0;
    g_current_command.cursor = 0;
    nav_switch_mode(MODE_COMMAND);
    assert_int(g_current_mode, ==, MODE_COMMAND);
  }

  // to normal mode
  {
    g_current_mode = MODE_COMMAND;
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    nav_switch_mode(MODE_NORMAL);
    assert_int(g_current_mode, ==, MODE_NORMAL);
    tb_shutdown();
    tb_fake_reset();
  }
}

static void test_nav_execute_cmd(void) {
  // builtin action
  {
    g_cursor.idx = 5;
    g_items_in_middle_dir = 10;
    assert_int(nav_execute_cmd("nav_up", 0), ==, false);
    assert_int(g_cursor.idx, ==, 4);
  }

  // builtin action that quits
  {
    assert_int(nav_execute_cmd("quit", 0), ==, true);
  }

  // unknown action
  {
    assert_int(nav_execute_cmd("nonexistent", 0), ==, false);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    test_assert_string_contains(g_msg, "unknown action");
  }
}

static void test_nav_execute_cmd_command(void) {
  // command starting with ':' runs os_exec_output_deferred
  {
    const unsigned int saved = OPT_CURSOR_TO_NEW_FILE;
    OPT_CURSOR_TO_NEW_FILE = 0;
    g_update.dir_left = false;
    g_update.dir_middle = false;
    g_update.dir_right = false;
    assert(nav_execute_cmd(":echo test", 0) == false);
    assert(g_update.dir_left);
    assert(g_update.dir_middle);
    assert(g_update.dir_right);
    OPT_CURSOR_TO_NEW_FILE = saved;
  }
}

static void test_nav_handle_event_char_normal(void) {
  struct tb_event ev = {0};
  int repeat = 0;

  // digit accumulates repeat
  {
    repeat = 0;
    ev.ch = '3';
    ev.key = 0;
    assert_int(nav_handle_event_character_normal(&ev, &repeat), ==, 1);
    assert_int(repeat, ==, 3);

    ev.ch = '2';
    assert_int(nav_handle_event_character_normal(&ev, &repeat), ==, 1);
    assert_int(repeat, ==, 32);
  }

  // unknown character shows error
  {
    repeat = 0;
    ev.ch = '#';
    ev.key = 0;
    assert_int(nav_handle_event_character_normal(&ev, &repeat), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    test_assert_string_contains(g_msg, "unknown mapping");
  }
}

static void test_nav_handle_event_char_normal_prefix(void) {
  // matching prefix: 'c' + 'h' executes ":cd ~"
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.ch = 'c';
    ev.key = 0;
    int repeat = 0;

    tb_fake_push_char('h');

    const unsigned int saved = OPT_CURSOR_TO_NEW_FILE;
    OPT_CURSOR_TO_NEW_FILE = 0;

    g_update.dir_left = false;
    g_update.dir_middle = false;
    g_update.dir_right = false;
    assert_int(nav_handle_event_character_normal(&ev, &repeat), ==, 0);
    assert(g_update.dir_left);
    assert(g_update.dir_middle);
    assert(g_update.dir_right);

    OPT_CURSOR_TO_NEW_FILE = saved;

    tb_shutdown();
    tb_fake_reset();
  }

  // non-matching prefix: 'c' + 'x' shows error
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.ch = 'c';
    ev.key = 0;
    int repeat = 0;

    tb_fake_push_char('x');

    g_msg[0] = '\0';
    g_msg_type = MSG_TYPE_INFO;
    assert_int(nav_handle_event_character_normal(&ev, &repeat), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    test_assert_string_contains(g_msg, "unknown mapping: cx");

    tb_shutdown();
    tb_fake_reset();
  }
}

static void test_nav_handle_event_char_normal_single_key(void) {
  // 'j' maps to nav_down (key2==0 match)
  {
    struct tb_event ev = {0};
    ev.ch = 'j';
    ev.key = 0;
    int repeat = 0;
    g_cursor.idx = 5;
    g_items_in_middle_dir = 10;
    assert_int(nav_handle_event_character_normal(&ev, &repeat), ==, 0);
    assert_int(g_cursor.idx, ==, 6);
  }

  g_namelist_middle = NULL;
}

static void test_nav_handle_event_command(void) {
  struct tb_event ev = {0};

  g_search_idx_before = -1;

  // ENTER with "q" -> returns -1 (quit)
  {
    g_current_command.chars[0] = 'q';
    g_current_command.chars[1] = '\0';
    g_current_command.len = 1;
    g_current_command.cursor = 1;
    ev.key = TB_KEY_ENTER;
    assert_int(nav_handle_event_command(&ev), ==, -1);
  }

  // ESC on empty -> return to normal mode
  {
    g_current_mode = MODE_COMMAND;
    g_current_command.len = 0;
    g_current_command.chars[0] = '\0';
    g_current_command.cursor = 0;
    ev.key = TB_KEY_ESC;
    assert_int(nav_handle_event_command(&ev), ==, 0);
    assert_int(g_current_mode, ==, MODE_NORMAL);
  }

  // backspace on empty -> return to normal
  {
    g_current_mode = MODE_COMMAND;
    g_current_command.len = 0;
    g_current_command.chars[0] = '\0';
    g_current_command.cursor = 0;
    ev.key = TB_KEY_BACKSPACE;
    assert_int(nav_handle_event_command(&ev), ==, 0);
    assert_int(g_current_mode, ==, MODE_NORMAL);
  }
}

static void test_nav_handle_event_normal_more(void) {
  struct tb_event ev = {0};
  int repeat = 0;

  // ARROW_LEFT -> nav_dir_back
  // We can't easily test this without real directories, but let's verify the codepath
  // at least doesn't crash
  {
    ev.key = TB_KEY_ARROW_LEFT;
    ev.ch = 0;
    // nav_dir_back will try chdir("../") from wherever we are
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
  }

  // unknown key returns 0
  {
    ev.key = 9999;
    ev.ch = 0;
    assert_int(nav_handle_event_normal(&ev, &repeat), ==, 0);
  }
}

static void test_nav_handle_event_more(void) {
  struct tb_event ev = {0};
  int repeat = 0;

  // MODE_COMMAND delegates
  {
    g_current_mode = MODE_COMMAND;
    g_current_command.len = 0;
    g_current_command.chars[0] = '\0';
    ev.type = TB_EVENT_KEY;
    ev.key = TB_KEY_ESC;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    assert_int(g_current_mode, ==, MODE_NORMAL);
  }
}

static void test_nav_handle_event_default(void) {
  // fallthrough return when mode is neither NORMAL nor COMMAND
  {
    struct tb_event ev = {0};
    int repeat = 0;
    ev.type = TB_EVENT_KEY;
    ev.key = 9999;
    g_current_mode = 999;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    g_current_mode = MODE_NORMAL;
  }
}

static void test_nav_yank(void) {
  // yank with no cursor name and no selection -> error
  {
    g_cursor.name[0] = '\0';
    g_selected_count = 0;
    assert_int(nav_yank(0, false), ==, 0);
    assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
    test_assert_string_contains(g_msg, "no file selected");
  }

  // yank with selected items
  {
    g_selected_count = 1;
    strlcpy(g_selected_paths[0], "/tmp/testfile", sizeof g_selected_paths[0]);
    assert_int(nav_yank_cut(0), ==, 0);
    assert_int(g_selected_count, ==, 0);
    assert(g_update.dir_middle);
  }
}

static void test_nav_goto(void) {
  g_items_in_middle_dir = 10;
  g_cursor.idx = 5;
  assert_int(nav_goto(3), ==, 0); // repeat 3 -> line 2 (0-indexed)
  assert_int(g_cursor.idx, ==, 2);

  assert_int(nav_goto(0), ==, 0); // repeat 0 -> line 0
  assert_int(g_cursor.idx, ==, 0);
}

static void test_nav_bottom(void) {
  g_items_in_middle_dir = 10;
  g_right_column_idx = 99;
  assert_int(nav_bottom(0), ==, 0);
  assert_int(g_cursor.idx, ==, 9);
  assert(g_update.dir_right);
}

static void test_nav_page_up(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_cursor.idx = 20;
  g_right_column_idx = 99;
  assert_int(nav_page_up(0), ==, 0);
  assert_int(g_cursor.idx, ==, 8);
  assert(g_update.dir_right);

  tb_shutdown();
  tb_fake_reset();
}

static void test_nav_page_down(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_cursor.idx = 5;
  g_items_in_middle_dir = 30;
  assert_int(nav_page_down(0), ==, 0);
  assert_int(g_cursor.idx, ==, 17);

  tb_shutdown();
  tb_fake_reset();
}

static void test_nav_search(void) {
  g_cursor.idx = 5;
  g_search_idx_before = -1;
  assert_int(nav_search(0), ==, 0);
  assert_int(g_search_idx_before, ==, 5);
  assert_int(g_current_mode, ==, MODE_COMMAND);
}

static void test_nav_command(void) {
  assert_int(nav_command(0), ==, 0);
  assert_int(g_search_idx_before, ==, -1);
  assert_int(g_current_mode, ==, MODE_COMMAND);
}

static void test_nav_yank_copy_wrapper(void) {
  g_cursor.name[0] = '\0';
  g_selected_count = 0;
  assert_int(nav_yank_copy(0), ==, 0);
  assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
}

static void test_nav_handle_event_mouse_normal_wrapper(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  struct tb_event ev = {0};
  ev.type = TB_EVENT_MOUSE;
  g_current_mode = MODE_NORMAL;

  // TB_KEY_MOUSE_WHEEL_UP
  {
    g_cursor.idx = 10;
    g_items_in_middle_dir = 20;
    ev.key = TB_KEY_MOUSE_WHEEL_UP;
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
    assert_int(g_cursor.idx, ==, 7);
  }

  // TB_KEY_MOUSE_WHEEL_DOWN
  {
    g_cursor.idx = 5;
    ev.key = TB_KEY_MOUSE_WHEEL_DOWN;
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
    assert_int(g_cursor.idx, ==, 8);
  }

  // TB_KEY_MOUSE_RIGHT -> nav_dir_back
  {
    ev.key = TB_KEY_MOUSE_RIGHT;
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
  }

  // TB_KEY_MOUSE_MIDDLE -> nav_dir_enter
  {
    ev.key = TB_KEY_MOUSE_MIDDLE;
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
  }

  // TB_KEY_MOUSE_LEFT on middle column: click at cursor position -> enter
  {
    ev.key = TB_KEY_MOUSE_LEFT;
    ev.y = 1;
    // Place cursor in middle area (column 1-2 out of 6 divisions)
    ev.x = 80 / 6 * 1 + 2; // in middle area
    g_items_in_middle_dir = 5;
    g_cursor.idx = 0;
    // y=1 implies mouse idx 0 -> same as cursor idx -> enter
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_nav_delete_single_confirm(void) {
  const char *c = __func__;
  test_create_dir(c, "del");
  test_create_file(c, "del/file");

  g_namelist_middle = NULL;
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/del", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  const int count = g_items_in_middle_dir;
  g_selected_count = 0;
  strlcpy(g_cursor.name, "file", sizeof g_cursor.name);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();
  tb_fake_push_char('y');
  g_cursor.idx = 1;
  assert_int(nav_delete(0), ==, 0);
  assert(g_update.dir_middle);
  assert(g_update.dir_right);
  assert_int(g_cursor.idx, ==, 0);

  for (int i = 0; i < count; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;

  tb_shutdown();
  tb_fake_reset();
  test_cleanup_files(c);
}

static void test_nav_delete(void) {
  // no items in directory: early return
  {
    g_namelist_middle = NULL;
    g_items_in_middle_dir = 0;
    assert_int(nav_delete(0), ==, 0);
  }

  // single selected with deny confirmation
  {
    const char *c = __func__;
    test_create_dir(c, "deldir");
    test_create_file(c, "deldir/f1");

    g_namelist_middle = NULL;
    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/deldir", c);
    g_cursor.name[0] = '\0';
    g_update.dir_middle = true;
    reload_dir_middle();

    const int count = g_items_in_middle_dir;
    g_selected_count = 1;
    strlcpy(g_selected_paths[0], "/tmp/nonexistent_xyz", sizeof g_selected_paths[0]);
    g_items_in_middle_dir = 2;

    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    tb_fake_push_char('n');
    assert_int(nav_delete(0), ==, 0);
    assert_int(g_selected_count, ==, 1);

    for (int i = 0; i < count; i++)
      free(g_namelist_middle[i]);
    free(g_namelist_middle);
    g_namelist_middle = NULL;

    tb_shutdown();
    tb_fake_reset();
    test_cleanup_files(c);
  }

  // cursor on file, deny confirmation
  {
    const char *c = __func__;
    test_create_dir(c, "delcur2");
    test_create_file(c, "delcur2/file");

    g_namelist_middle = NULL;
    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/delcur2", c);
    g_cursor.name[0] = '\0';
    g_update.dir_middle = true;
    reload_dir_middle();

    const int count = g_items_in_middle_dir;
    g_selected_count = 0;
    g_items_in_middle_dir = 2;
    strlcpy(g_cursor.name, "nonexistent", sizeof g_cursor.name);

    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    tb_fake_push_char('n');
    assert_int(nav_delete(0), ==, 0);

    for (int i = 0; i < count; i++)
      free(g_namelist_middle[i]);
    free(g_namelist_middle);
    g_namelist_middle = NULL;

    tb_shutdown();
    tb_fake_reset();
    test_cleanup_files(c);
  }

  // multiple selected with confirm
  {
    const char *c = __func__;
    test_create_dir(c, "delmulti2");

    g_namelist_middle = NULL;
    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/delmulti2", c);
    g_cursor.name[0] = '\0';
    g_update.dir_middle = true;
    reload_dir_middle();

    const int count = g_items_in_middle_dir;
    g_selected_count = 2;
    strlcpy(g_selected_paths[0], "/tmp/nonexist1", sizeof g_selected_paths[0]);
    strlcpy(g_selected_paths[1], "/tmp/nonexist2", sizeof g_selected_paths[0]);
    g_items_in_middle_dir = 1;

    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();
    tb_fake_push_char('Y');
    assert_int(nav_delete(0), ==, 0);
    assert_int(g_selected_count, ==, 0);

    for (int i = 0; i < count; i++)
      free(g_namelist_middle[i]);
    free(g_namelist_middle);
    g_namelist_middle = NULL;

    tb_shutdown();
    tb_fake_reset();
    test_cleanup_files(c);
  }
}

static void test_nav_paste(void) {
  // no clipboard file: returns 0, no flags set
  {
    unlink(CLIPBOARD_FILE);
    g_update.dir_middle = false;
    assert_int(nav_paste(0), ==, 0);
    assert(!g_update.dir_middle);
  }

  // with clipboard file: returns 0, flags set
  {
    const char *c = __func__;
    test_create_dir(c, "paste_src");
    test_create_dir(c, "paste_dst");
    test_create_file(c, "paste_src/f1");

    char path[500];
    snprintf(path, sizeof path, "/tmp/%s/paste_src/f1", c);

    g_update.dir_left = false;
    g_update.dir_middle = false;
    g_update.dir_right = false;

    unlink(CLIPBOARD_FILE);
    copy_yank((const char *[]){path}, 1, false);

    snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/paste_dst", c);
    assert_int(nav_paste(0), ==, 0);
    assert(g_update.dir_left);
    assert(g_update.dir_middle);
    assert(g_update.dir_right);

    unlink(CLIPBOARD_FILE);
    test_cleanup_files(c);
  }
}

static void test_nav_handle_event_mouse_normal(void) {
  const int cw = 80 / 6;

  // WHEEL_UP
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_WHEEL_UP;
    g_cursor.idx = 10;
    g_items_in_middle_dir = 20;
    g_current_mode = MODE_NORMAL;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
    assert_int(g_cursor.idx, ==, 7);

    tb_shutdown();
    tb_fake_reset();
  }

  // WHEEL_DOWN
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_WHEEL_DOWN;
    g_cursor.idx = 5;
    g_items_in_middle_dir = 20;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
    assert_int(g_cursor.idx, ==, 8);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_RIGHT -> nav_dir_back
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_RIGHT;
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_MIDDLE -> nav_dir_enter
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_MIDDLE;
    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_LEFT: double-click on same row -> enter
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_LEFT;
    ev.y = 1;
    ev.x = cw + 2;
    g_items_in_middle_dir = 5;
    g_cursor.idx = 0;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_LEFT: different row -> move to that line
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_LEFT;
    ev.y = 5;
    ev.x = cw + 2;
    g_items_in_middle_dir = 10;
    g_cursor.idx = 0;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);
    assert_int(g_cursor.idx, ==, 4);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_LEFT: middle column but y out of range
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_LEFT;
    ev.y = 22;
    ev.x = cw + 2;
    g_items_in_middle_dir = 3;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_LEFT: left column click -> goes back
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_LEFT;
    ev.y = 1;
    ev.x = cw - 1;
    g_items_in_left_dir = 5;
    g_left_column_idx = 5;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);

    tb_shutdown();
    tb_fake_reset();
  }

  // MOUSE_LEFT: right column click -> sets right_column_idx
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    struct tb_event ev = {0};
    ev.key = TB_KEY_MOUSE_LEFT;
    ev.y = 1;
    ev.x = cw * 3 + 5;
    g_items_in_right_dir = 5;
    g_right_column_idx = 99;

    assert_int(nav_handle_event_mouse_normal(&ev), ==, 0);

    tb_shutdown();
    tb_fake_reset();
  }
}

static void test_nav_handle_event_mouse(void) {
  struct tb_event ev = {0};
  int repeat = 0;

  // TB_EVENT_MOUSE with OPT_MOUSE disabled (default) -> no-op
  {
    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    ev.type = TB_EVENT_MOUSE;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);

    // in MODE_COMMAND, mouse events ignored too
    g_current_mode = MODE_COMMAND;
    assert_int(nav_handle_event(&ev, &repeat), ==, 0);
    g_current_mode = MODE_NORMAL;

    tb_shutdown();
    tb_fake_reset();
  }
}

static void test_nav_handle_event_command_incsearch(void) {
  const unsigned int saved = OPT_INCSEARCH;
  OPT_INCSEARCH = 1;

  const char *c = __func__;
  test_create_dir(c, "files");
  test_create_file(c, "files/apple");
  test_create_file(c, "files/banana");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  g_search_idx_before = 0;
  g_current_mode = MODE_COMMAND;
  g_current_command.chars[0] = '\0';
  g_current_command.len = 0;
  g_current_command.cursor = 0;

  struct tb_event ev = {0};
  ev.ch = 'a';
  g_update.dir_right = false;
  nav_handle_event_command(&ev);

  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "apple");
  assert(g_update.dir_right);

  OPT_INCSEARCH = saved;

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_handle_event_command_not_incsearch(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  const char *c = __func__;
  test_create_dir(c, "files");
  test_create_file(c, "files/apple");
  test_create_file(c, "files/banana");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();

  g_search_idx_before = 0;
  g_current_mode = MODE_COMMAND;
  g_current_command.cursor = 0;
  strlcpy(g_current_command.chars, "app", sizeof g_current_command.chars);
  g_current_command.len = 3;

  const unsigned int saved = OPT_INCSEARCH;
  OPT_INCSEARCH = 0;

  struct tb_event ev = {0};
  ev.key = TB_KEY_ENTER;
  nav_handle_event_command(&ev);

  assert_string_equal(g_namelist_middle[g_cursor.idx]->d_name, "apple");
  assert_int(g_current_mode, ==, MODE_NORMAL);

  OPT_INCSEARCH = saved;

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);

  tb_shutdown();
  tb_fake_reset();
}

static void test_nav_down_wrapper(void) {
  // nav_down with repeat=0 uses default 1
  g_items_in_middle_dir = 10;
  g_cursor.idx = 3;
  assert_int(nav_down(0), ==, 0);
  assert_int(g_cursor.idx, ==, 4);

  // nav_down with explicit repeat
  assert_int(nav_down(2), ==, 0);
  assert_int(g_cursor.idx, ==, 6);
}

static void test_nav_left_wrapper(void) {
  // nav_left calls nav_dir_back
  const char *c = __func__;
  test_create_dir(c, "sub");
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/sub", c);
  char saved_prev[PATH_MAX] = "";
  strlcpy(saved_prev, g_prev_cwd, sizeof saved_prev);
  strlcpy(g_prev_cwd, g_cwd, sizeof g_prev_cwd);
  assert_int(nav_left(0), ==, 0);
  strlcpy(g_prev_cwd, saved_prev, sizeof g_prev_cwd);
  test_cleanup_files(c);
}

static void test_nav_right_wrapper(void) {
  // nav_right calls nav_dir_enter
  const char *c = __func__;
  test_create_dir(c, "sub");
  g_namelist_middle = NULL;
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();
  g_cursor.idx = 0;

  // nav_right on a directory entry
  assert_int(nav_right(0), ==, 0);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_search_next_active(void) {
  const char *c = __func__;
  test_create_file(c, "afile");
  test_create_file(c, "bfile");
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s", c);
  g_namelist_middle = NULL;
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();
  g_cursor.idx = 0;
  g_search_idx_before = 0;
  assert_int(nav_search_next(0), ==, 0);
  assert(g_update.dir_right);
  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_search_prev_active(void) {
  const char *c = __func__;
  test_create_file(c, "afile");
  test_create_file(c, "bfile");
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s", c);
  g_namelist_middle = NULL;
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();
  g_cursor.idx = 1;
  g_search_idx_before = 1;
  assert_int(nav_search_prev(0), ==, 0);
  assert(g_update.dir_right);
  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_multi_select_deselect_first(void) {
  // select 2 items, then deselect the first (non-last deselect path)
  const char *c = __func__;
  test_create_dir(c, "msfiles");
  test_create_file(c, "msfiles/a");
  test_create_file(c, "msfiles/b");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/msfiles", c);
  g_selected_count = 0;
  g_cursor.name[0] = '\0';
  g_cursor.idx = 0;
  g_right_column_idx = 0;

  g_update.dir_middle = true;
  reload_dir_middle();

  OPT_MULTISELECT = 1;

  // select item 0 (a)
  g_cursor.idx = 0;
  assert_int(nav_multi_select(0), ==, 0);
  assert_int(g_selected_count, ==, 1);

  // select item 1 (b)
  g_cursor.idx = 1;
  assert_int(nav_multi_select(0), ==, 0);
  assert_int(g_selected_count, ==, 2);

  // deselect item 0 (a) - this should move item 1 into slot 0
  g_cursor.idx = 0;
  assert_int(nav_multi_select(0), ==, 0);
  assert_int(g_selected_count, ==, 1);

  OPT_MULTISELECT = 0;

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_yank_single_file(void) {
  // g_cursor.name set, no selection -> single file yank
  const char *c = __func__;
  test_create_file(c, "file");
  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s", c);
  strlcpy(g_cursor.name, "file", sizeof g_cursor.name);
  g_selected_count = 0;

  assert_int(nav_yank(0, false), ==, 0);
  assert_int(g_yanked_count, ==, 1);

  unlink(CLIPBOARD_FILE);
  test_cleanup_files(c);
}

static void test_nav_dir_back_chdir_error(void) {
  // Make g_prev_cwd point to a nonexistent dir, then nav_dir_back chdir fails
  char saved_cwd[PATH_MAX];
  assert(getcwd(saved_cwd, sizeof saved_cwd));
  strlcpy(g_prev_cwd, "/tmp/nonexistent_xyz_dir__test", sizeof g_prev_cwd);
  strlcpy(g_cwd, "/tmp", sizeof g_cwd);
  nav_dir_back();
  assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
  assert(chdir(saved_cwd) == 0);
}

static void test_nav_cd_prev_chdir_error(void) {
  // g_prev_cwd points to a nonexistent dir, chdir fails
  char saved_cwd[PATH_MAX];
  assert(getcwd(saved_cwd, sizeof saved_cwd));
  strlcpy(g_prev_cwd, "/tmp/nonexistent_xyz_dir__test", sizeof g_prev_cwd);
  strlcpy(g_cwd, "/tmp", sizeof g_cwd);
  nav_cd_prev(0);
  assert(chdir(saved_cwd) == 0);
}

static void test_nav_handle_event_command_execute(void) {
  const char *c = __func__;
  test_create_dir(c, "files");
  test_create_file(c, "files/a");
  test_create_file(c, "files/b");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();
  g_cursor.idx = 0;

  g_current_mode = MODE_COMMAND;
  strlcpy(g_current_command.chars, "echo ok", sizeof g_current_command.chars);
  g_current_command.len = 7;
  g_current_command.cursor = 7;
  g_search_idx_before = -1;

  const unsigned int saved = OPT_CURSOR_TO_NEW_FILE;
  OPT_CURSOR_TO_NEW_FILE = 0;

  struct tb_event ev = {0};
  ev.key = TB_KEY_ENTER;
  const int result = nav_handle_event_command(&ev);
  assert_int(result, ==, 0);
  assert_int(g_current_mode, ==, MODE_NORMAL);
  assert(g_update.dir_left);
  assert(g_update.dir_middle);
  assert(g_update.dir_right);

  g_msg[0] = '\0';
  g_msg_type = MSG_TYPE_INFO;
  OPT_CURSOR_TO_NEW_FILE = saved;

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_handle_event_command_cd_dash(void) {
  const char *c = __func__;
  test_create_dir(c, "files");
  test_create_file(c, "files/a");
  test_create_file(c, "files/b");

  snprintf(g_cwd, sizeof g_cwd, "/tmp/%s/files", c);
  g_cursor.name[0] = '\0';
  g_update.dir_middle = true;
  reload_dir_middle();
  g_cursor.idx = 0;

  g_current_mode = MODE_COMMAND;
  strlcpy(g_current_command.chars, "cd -", sizeof g_current_command.chars);
  g_current_command.len = 4;
  g_current_command.cursor = 4;
  g_search_idx_before = -1;

  struct tb_event ev = {0};
  ev.key = TB_KEY_ENTER;
  const int result = nav_handle_event_command(&ev);
  assert_int(result, ==, 0);
  assert_int(g_current_mode, ==, MODE_NORMAL);

  for (int i = 0; i < g_items_in_middle_dir; i++)
    free(g_namelist_middle[i]);
  free(g_namelist_middle);
  g_namelist_middle = NULL;
  test_cleanup_files(c);
}

static void test_nav_handle_event_command_arrow_up(void) {
  g_current_mode = MODE_COMMAND;
  g_search_idx_before = -1;
  strlcpy(g_current_command.chars, "test", sizeof g_current_command.chars);
  g_current_command.len = 4;
  g_current_command.cursor = 4;

  const unsigned int saved = OPT_CMD_COMPLETE;
  OPT_CMD_COMPLETE = 1;

  struct tb_event ev = {0};
  ev.key = TB_KEY_ARROW_UP;
  const int result = nav_handle_event_command(&ev);
  assert_int(result, ==, 0);

  OPT_CMD_COMPLETE = saved;
}

static void test_nav_handle_event_command_arrow_down(void) {
  g_current_mode = MODE_COMMAND;
  g_search_idx_before = -1;

  struct tb_event ev = {0};
  ev.key = TB_KEY_ARROW_DOWN;
  const int result = nav_handle_event_command(&ev);
  assert_int(result, ==, 0);
}

static void test_nav_handle_event_command_tab(void) {
  g_current_mode = MODE_COMMAND;
  g_search_idx_before = -1;
  strlcpy(g_current_command.chars, "ec", sizeof g_current_command.chars);
  g_current_command.len = 2;
  g_current_command.cursor = 2;

  struct tb_event ev = {0};
  ev.key = TB_KEY_TAB;
  const int result = nav_handle_event_command(&ev);
  assert_int(result, ==, 0);
}

static void test_nav_handle_event_command_back_tab(void) {
  g_current_mode = MODE_COMMAND;
  g_search_idx_before = -1;
  strlcpy(g_current_command.chars, "ec", sizeof g_current_command.chars);
  g_current_command.len = 2;
  g_current_command.cursor = 2;

  struct tb_event ev = {0};
  ev.key = TB_KEY_BACK_TAB;
  const int result = nav_handle_event_command(&ev);
  assert_int(result, ==, 0);
}

static void test_nav_get_prompt_char_multiline_msg(void) {
  // g_msg with newlines -> rendered_lines > 1
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  strlcpy(g_msg, "line1\nline2\nline3", sizeof g_msg);
  g_msg_line_count = 0;
  tb_fake_push_char('y');
  const int ch = nav_get_prompt_char("test: ");
  // g_msg_line_count is reset to 0 by cleanup after key event
  // but the multiline path (line 73) was taken during execution
  assert_int(ch, ==, 'y');
  assert_int(g_msg[0], ==, '\0');

  tb_shutdown();
  tb_fake_reset();
}

Test nav_tests[] = {
    {"/locate_forward", test_locate_forward},
    {"/locate_backward", test_locate_backward},
    {"/cursor_history_multi_back", test_cursor_history_multi_back},
    {"/cursor_history_clear_on_move", test_cursor_history_clear_on_move},
    {"/cursor_history_disabled", test_cursor_history_disabled},
    {"/reload_dir_right/restores_cursor_by_name_same_dir", test_reload_dir_right_restores_cursor_by_name_same_dir},
    {"/reload_dir_right/no_name_reuse_across_dirs", test_reload_dir_right_no_name_reuse_across_dirs},
    {"/handle_input_key", test_nav_handle_input_key},
    {"/move_functions", test_nav_move_functions},
    {"/move_page_functions", test_nav_move_page_functions},
    {"/move_up_no_wrap", test_nav_move_up_no_wrap},
    {"/move_down_no_wrap", test_nav_move_down_no_wrap},
    {"/handle_event_normal", test_nav_handle_event_normal},
    {"/handle_event", test_nav_handle_event},
    {"/dir_back_root", test_nav_dir_back_root},
    {"/search_next_prev", test_nav_search_next_prev},
    {"/cd_prev", test_nav_cd_prev},
    {"/multi_select", test_nav_multi_select},
    {"/multi_select_disabled", test_nav_multi_select_disabled},
    {"/get_confirmation", test_nav_get_confirmation},
    {"/get_prompt_char", test_nav_get_prompt_char},
    {"/find", test_nav_find},
    {"/switch_mode", test_nav_switch_mode},
    {"/execute_cmd", test_nav_execute_cmd},
    {"/execute_cmd_command", test_nav_execute_cmd_command},
    {"/handle_event_char_normal", test_nav_handle_event_char_normal},
    {"/handle_event_char_normal_prefix", test_nav_handle_event_char_normal_prefix},
    {"/handle_event_char_normal_single_key", test_nav_handle_event_char_normal_single_key},
    {"/handle_event_command", test_nav_handle_event_command},
    {"/handle_event_command_incsearch", test_nav_handle_event_command_incsearch},
    {"/handle_event_command_not_incsearch", test_nav_handle_event_command_not_incsearch},
    {"/handle_event_normal_more", test_nav_handle_event_normal_more},
    {"/handle_event_more", test_nav_handle_event_more},
    {"/handle_event_default", test_nav_handle_event_default},
    {"/yank", test_nav_yank},
    {"/goto", test_nav_goto},
    {"/bottom", test_nav_bottom},
    {"/page_up", test_nav_page_up},
    {"/page_down", test_nav_page_down},
    {"/search", test_nav_search},
    {"/command", test_nav_command},
    {"/yank_copy_wrapper", test_nav_yank_copy_wrapper},
    {"/handle_event_mouse_normal", test_nav_handle_event_mouse_normal},
    {"/delete", test_nav_delete},
    {"/delete_single_confirm", test_nav_delete_single_confirm},
    {"/paste", test_nav_paste},
    {"/handle_event_mouse", test_nav_handle_event_mouse},
    {"/down_wrapper", test_nav_down_wrapper},
    {"/left_wrapper", test_nav_left_wrapper},
    {"/right_wrapper", test_nav_right_wrapper},
    {"/search_next_active", test_nav_search_next_active},
    {"/search_prev_active", test_nav_search_prev_active},
    {"/multi_select_deselect_first", test_nav_multi_select_deselect_first},
    {"/yank_single_file", test_nav_yank_single_file},
    {"/handle_event_command_execute", test_nav_handle_event_command_execute},
    {"/handle_event_command_cd_dash", test_nav_handle_event_command_cd_dash},
    {"/handle_event_command_arrow_up", test_nav_handle_event_command_arrow_up},
    {"/handle_event_command_arrow_down", test_nav_handle_event_command_arrow_down},
    {"/handle_event_command_tab", test_nav_handle_event_command_tab},
    {"/handle_event_command_back_tab", test_nav_handle_event_command_back_tab},
    {"/dir_back_chdir_error", test_nav_dir_back_chdir_error},
    {"/cd_prev_chdir_error", test_nav_cd_prev_chdir_error},
    {"/get_prompt_char_multiline_msg", test_nav_get_prompt_char_multiline_msg},
    {NULL, NULL},
};
