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

  g_update.dir_middle = true;
  reload_dir_middle();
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

  g_update.dir_middle = true;
  reload_dir_middle();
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

Test nav_tests[] = {
    {"/locate_forward", test_locate_forward},
    {"/locate_backward", test_locate_backward},
    {"/cursor_history_multi_back", test_cursor_history_multi_back},
    {"/cursor_history_clear_on_move", test_cursor_history_clear_on_move},
    {"/reload_dir_right/restores_cursor_by_name_same_dir", test_reload_dir_right_restores_cursor_by_name_same_dir},
    {"/reload_dir_right/no_name_reuse_across_dirs", test_reload_dir_right_no_name_reuse_across_dirs},
    {NULL, NULL},
};
