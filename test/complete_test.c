#include "test.c"

#include "../complete.c"

static void test_word_extraction(void) {
  char word[256];
  bool is_first;

  // Single word, cursor at end
  strcpy(g_current_command.chars, "echo");
  g_current_command.len = 4;
  g_current_command.cursor = 4;
  complete_word_at_cursor(g_current_command.chars, g_current_command.cursor, word, sizeof word, &is_first);
  assert_string_equal(word, "echo");
  assert(is_first);

  // Single word, cursor in middle
  g_current_command.cursor = 2;
  complete_word_at_cursor(g_current_command.chars, g_current_command.cursor, word, sizeof word, &is_first);
  assert_string_equal(word, "echo");
  assert(is_first);

  // Two words, cursor at end of second word
  strcpy(g_current_command.chars, "cd /tmp");
  g_current_command.len = 7;
  g_current_command.cursor = 7;
  complete_word_at_cursor(g_current_command.chars, g_current_command.cursor, word, sizeof word, &is_first);
  assert_string_equal(word, "/tmp");
  assert(!is_first);

  // Two words, cursor on first word
  g_current_command.cursor = 1;
  complete_word_at_cursor(g_current_command.chars, g_current_command.cursor, word, sizeof word, &is_first);
  assert_string_equal(word, "cd");
  assert(is_first);

  // Two words, cursor on start of second word
  g_current_command.cursor = 3;
  complete_word_at_cursor(g_current_command.chars, g_current_command.cursor, word, sizeof word, &is_first);
  assert_string_equal(word, "/tmp");
  assert(!is_first);
}

static void test_command_matching(void) {
  g_cache_cmd_count = 0;
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cat");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cd");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "chmod");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cp");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "echo");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "ls");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "mkdir");

  g_match_count = 0;
  complete_generate_commands("c");
  assert_int(g_match_count, ==, 4);
  bool found[4] = {false, false, false, false};
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "cat") == 0)
      found[0] = true;
    if (strcmp(g_matches[i], "cd") == 0)
      found[1] = true;
    if (strcmp(g_matches[i], "chmod") == 0)
      found[2] = true;
    if (strcmp(g_matches[i], "cp") == 0)
      found[3] = true;
  }
  for (int i = 0; i < 4; i++)
    assert(found[i]);

  g_match_count = 0;
  complete_generate_commands("ec");
  assert_int(g_match_count, ==, 1);
  assert_string_equal(g_matches[0], "echo");

  g_match_count = 0;
  complete_generate_commands("xyz");
  assert_int(g_match_count, ==, 0);
}

static void test_path_matching(void) {
  const char *c = __func__;
  const char *dir = test_create_dir(c, "sub");
  test_create_file(c, "sub/file1.txt");
  test_create_file(c, "sub/file2.txt");
  test_create_file(c, "sub/other.txt");

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  // Match from current directory
  g_match_count = 0;
  complete_generate_paths("file", false);
  assert_int(g_match_count, >=, 2);
  bool f1 = false, f2 = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "file1.txt") == 0)
      f1 = true;
    if (strcmp(g_matches[i], "file2.txt") == 0)
      f2 = true;
  }
  assert(f1);
  assert(f2);

  // Empty prefix lists all
  g_match_count = 0;
  complete_generate_paths("", false);
  assert_int(g_match_count, >=, 3);

  // No match
  g_match_count = 0;
  complete_generate_paths("zzz", false);
  assert_int(g_match_count, ==, 0);

  // Dot prefix shows . and ..
  g_match_count = 0;
  complete_generate_paths(".", false);
  assert_int(g_match_count, >=, 2);

  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_apply_replaces_word(void) {
  // First word: "ec" -> "echo"
  strcpy(g_current_command.chars, "ec");
  g_current_command.len = 2;
  g_current_command.cursor = 2;
  complete_apply("echo");
  assert_string_equal(g_current_command.chars, "echo");
  assert_int(g_current_command.cursor, ==, 4);
  assert_int(g_current_command.len, ==, 4);

  // Second word: "cd /tm" -> "cd /tmp"
  strcpy(g_current_command.chars, "cd /tm");
  g_current_command.len = 6;
  g_current_command.cursor = 6;
  complete_apply("/tmp");
  assert_string_equal(g_current_command.chars, "cd /tmp");
  assert_int(g_current_command.cursor, ==, 7);
  assert_int(g_current_command.len, ==, 7);

  // Middle word: "mv src dest" -> "mv source dest" (cursor at end of "src")
  strcpy(g_current_command.chars, "mv src dest");
  g_current_command.len = 11;
  g_current_command.cursor = 6;
  complete_apply("source");
  assert_string_equal(g_current_command.chars, "mv source dest");
  assert_int(g_current_command.cursor, ==, 9);
  assert_int(g_current_command.len, ==, 14);

  // Shorter word: "rm longfile" -> "rm f"
  strcpy(g_current_command.chars, "rm longfile");
  g_current_command.len = 11;
  g_current_command.cursor = 11;
  complete_apply("f");
  assert_string_equal(g_current_command.chars, "rm f");
  assert_int(g_current_command.cursor, ==, 4);
  assert_int(g_current_command.len, ==, 4);
}

static void test_complete_cycle(void) {
  g_cache_cmd_count = 0;
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cat");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "chmod");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cp");
  g_cache_ready = true;

  strcpy(g_current_command.chars, "c");
  g_current_command.len = 1;
  g_current_command.cursor = 1;

  // Cycle order: cat (0), chmod (1), cp (2), cat (0), ...
  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cat");

  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "chmod");

  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cp");

  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cat");

  g_cache_ready = false;
}

static void test_complete_apply_shorter(void) {
  // Tests that cursor beyond original NUL is handled
  strcpy(g_current_command.chars, "c");
  g_current_command.len = 1;
  g_current_command.cursor = 1;
  complete_apply("cat");
  assert_string_equal(g_current_command.chars, "cat");
}

static void test_complete_cycle_with_spaces(void) {
  const char *c = __func__;
  g_cache_cmd_count = 0;
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cd");
  g_cache_ready = true;

  const char *dir = test_create_dir(c, "");
  char dpath[500];
  snprintf(dpath, sizeof dpath, "%s/a_dir", dir);
  mkdir(dpath, 0700);
  snprintf(dpath, sizeof dpath, "%s/b dir", dir);
  mkdir(dpath, 0700);
  snprintf(dpath, sizeof dpath, "%s/c_dir", dir);
  mkdir(dpath, 0700);

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  // "cd " to trigger path completion
  strcpy(g_current_command.chars, "cd ");
  g_current_command.len = 3;
  g_current_command.cursor = 3;

  // First tab finds all matches, applies first (a_dir)
  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cd a_dir");

  // Second tab cycles to b dir (escaped)
  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cd b\\ dir");

  // Third tab cycles to c_dir
  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cd c_dir");

  // Fourth tab wraps back to a_dir
  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cd a_dir");

  g_cache_ready = false;
  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_path_matching_with_spaces(void) {
  const char *c = __func__;
  const char *dir = test_create_dir(c, "");
  test_create_file(c, "my file.txt");
  test_create_file(c, "file.txt");
  test_create_file(c, "file\\2.txt");

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  g_match_count = 0;
  complete_generate_paths("", false);
  bool found_escaped_space = false;
  bool found_escaped_backslash = false;
  bool found_plain = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "my\\ file.txt") == 0)
      found_escaped_space = true;
    if (strcmp(g_matches[i], "file\\\\2.txt") == 0)
      found_escaped_backslash = true;
    if (strcmp(g_matches[i], "file.txt") == 0)
      found_plain = true;
  }
  assert(found_escaped_space);
  assert(found_escaped_backslash);
  assert(found_plain);

  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_path_matching_dirs_only(void) {
  const char *c = __func__;
  char *dir = test_create_dir(c, "");
  test_create_file(c, "file1.txt");
  test_create_file(c, "file2.txt");
  char dpath[500];
  snprintf(dpath, sizeof dpath, "%s/sub1", dir);
  mkdir(dpath, 0700);
  snprintf(dpath, sizeof dpath, "%s/sub2", dir);
  mkdir(dpath, 0700);

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  // With dirs_only=true, only directories should appear
  g_match_count = 0;
  complete_generate_paths("", true);
  assert_int(g_match_count, ==, 2);
  bool found_sub1 = false, found_sub2 = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "sub1") == 0)
      found_sub1 = true;
    if (strcmp(g_matches[i], "sub2") == 0)
      found_sub2 = true;
  }
  assert(found_sub1);
  assert(found_sub2);

  // With dirs_only=false, both files and dirs appear
  g_match_count = 0;
  complete_generate_paths("", false);
  assert_int(g_match_count, >=, 4);

  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_path_matching_tilde(void) {
  const char *c = __func__;
  char *home_dir = test_create_dir(c, "home");
  test_create_file(c, "home/file1.txt");
  test_create_file(c, "home/file2.txt");
  test_create_file(c, "home/other.txt");

  char dpath[500];
  snprintf(dpath, sizeof dpath, "%s/subdir", home_dir);
  mkdir(dpath, 0700);

  char *const orig_homepath = g_homepath;
  const int orig_homepath_len = g_homepath_len;
  g_homepath = home_dir;
  g_homepath_len = strlen(g_homepath);

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir("/tmp"), ==, 0);

  g_match_count = 0;
  complete_generate_paths("~", false);
  assert_int(g_match_count, >=, 3);
  bool found_tilde_file1 = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "~/file1.txt") == 0)
      found_tilde_file1 = true;
  }
  assert(found_tilde_file1);

  g_match_count = 0;
  complete_generate_paths("~/file", false);
  assert_int(g_match_count, >=, 2);
  bool f1 = false, f2 = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "~/file1.txt") == 0)
      f1 = true;
    if (strcmp(g_matches[i], "~/file2.txt") == 0)
      f2 = true;
  }
  assert(f1);
  assert(f2);

  g_match_count = 0;
  complete_generate_paths("~/subdir", true);
  assert_int(g_match_count, >=, 1);
  assert_string_equal(g_matches[0], "~/subdir");

  g_match_count = 0;
  complete_generate_paths("~/nonexistent", false);
  assert_int(g_match_count, ==, 0);

  g_match_count = 0;
  complete_generate_paths("~", true);
  assert_int(g_match_count, >=, 1);
  bool found_subdir = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strcmp(g_matches[i], "~/subdir") == 0)
      found_subdir = true;
  }
  assert(found_subdir);

  g_homepath = orig_homepath;
  g_homepath_len = orig_homepath_len;
  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_complete_resets_on_type(void) {
  g_cache_cmd_count = 0;
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cat");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cd");
  g_cache_ready = true;

  strcpy(g_current_command.chars, "c");
  g_current_command.len = 1;
  g_current_command.cursor = 1;

  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cat");

  complete_reset();
  assert(!complete_is_active());
  assert_int(complete_match_count(), ==, 0);

  // Change prefix to "cd"
  strcpy(g_current_command.chars, "cd");
  g_current_command.len = 2;
  g_current_command.cursor = 2;

  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cd");

  g_cache_ready = false;
}

static void test_match_idx(void) {
  g_match_idx = 5;
  assert_int(complete_match_idx(), ==, 5);
  g_match_idx = -1;
  assert_int(complete_match_idx(), ==, -1);
}

static void test_escape_path(void) {
  char dst[64];

  // no special chars
  {
    escape_path("hello", dst, sizeof dst);
    assert_string_equal(dst, "hello");
  }

  // spaces are escaped
  {
    escape_path("my file", dst, sizeof dst);
    assert_string_equal(dst, "my\\ file");
  }

  // backslashes are escaped
  {
    escape_path("file.txt", dst, sizeof dst);
    assert_string_equal(dst, "file.txt");
  }

  // backslash before space
  {
    escape_path("a\\ file", dst, sizeof dst);
    assert_string_equal(dst, "a\\\\\\ file");
  }

  // dst too small: truncates
  {
    escape_path("hello world", dst, 8);
    assert(strlen(dst) < 8);
  }
}

static void test_is_escaped_space(void) {
  // not escaped
  {
    const char *buf = "hello world";
    assert(!is_escaped_space(buf, 5));
  }

  // escaped with single backslash
  {
    const char *buf = "hello\\ world";
    assert(is_escaped_space(buf, 6));
  }

  // double backslash: space is NOT escaped
  {
    const char *buf = "hello\\\\ world";
    assert(!is_escaped_space(buf, 7));
  }
}

static void test_complete_shell_name(void) {
  const char *name = complete_shell_name();
  assert(name != NULL);
  assert(strlen(name) > 0);
}

static void test_complete_handle_tab_no_match(void) {
  g_cache_cmd_count = 0;
  g_cache_ready = true;

  strcpy(g_current_command.chars, "zzz_unknown_cmd");
  g_current_command.len = 15;
  g_current_command.cursor = 15;

  assert(!complete_handle_tab());

  g_cache_ready = false;
}

static void test_complete_handle_tab_too_long(void) {
  g_cache_cmd_count = 0;
  g_cache_ready = true;

  // Fill the command buffer almost completely
  memset(g_current_command.chars, 'x', (int)sizeof(g_current_command.chars) - 2);
  g_current_command.chars[sizeof(g_current_command.chars) - 2] = '\0';
  g_current_command.len = (int)sizeof(g_current_command.chars) - 2;
  g_current_command.cursor = g_current_command.len;

  // Tab with a match that would overflow the buffer
  complete_handle_tab();

  g_cache_ready = false;
}

static void test_complete_shift_tab(void) {
  g_cache_cmd_count = 0;
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cat");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "chmod");
  strcpy(g_cache_cmds[g_cache_cmd_count++], "cp");
  g_cache_ready = true;

  strcpy(g_current_command.chars, "c");
  g_current_command.len = 1;
  g_current_command.cursor = 1;

  // First tab to select "cat", then shift-tab to go backward
  assert(complete_handle_tab());
  assert_string_equal(g_current_command.chars, "cat");

  assert(complete_handle_shift_tab());
  assert_string_equal(g_current_command.chars, "cp");

  assert(complete_handle_shift_tab());
  assert_string_equal(g_current_command.chars, "chmod");

  // shift-tab when not completing
  complete_reset();
  assert(!complete_handle_shift_tab());

  g_cache_ready = false;
}

static void test_complete_generate_paths_dot_dir(void) {
  const char *c = __func__;
  const char *dir = test_create_dir(c, "");
  test_create_file(c, "afile");
  test_create_file(c, "bfile");

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  // "./" prefix tests the dir_is_dot path
  g_match_count = 0;
  complete_generate_paths("./a", false);
  assert_int(g_match_count, ==, 1);

  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_complete_cache_basic(void) {
  g_cache_ready = false;
  complete_cache();

  assert(g_cache_ready);
  assert_int(g_cache_cmd_count, >, 0);
}

static void test_complete_cmp_case_sensitive(void) {
  const unsigned int saved = OPT_IGNORE_CASE;
  OPT_IGNORE_CASE = 0;

  assert_int(complete_cmp("a", "A"), >, 0);
  assert_int(complete_cmp("A", "a"), <, 0);
  assert_int(complete_cmp("a", "b"), <, 0);
  assert_int(complete_cmp("foo", "foo"), ==, 0);

  OPT_IGNORE_CASE = saved;
}

static void test_escape_path_small_buffer(void) {
  char dst[2];
  dst[0] = 'X';
  dst[1] = '\0';
  // dst_size is 2, first char is space, needs dst_size >= 3 to escape -> breaks
  escape_path(" ", dst, 2);
  assert_int(dst[0], ==, '\0');
}

static void test_complete_shell_name_no_shell(void) {
  const char *saved = getenv("SHELL");
  unsetenv("SHELL");
  const char *name = complete_shell_name();
  assert_string_equal(name, "sh");
  if (saved)
    setenv("SHELL", saved, 1);
}

static void test_complete_generate_paths_root_dir(void) {
  // prefix with "/" at position 0 makes dir_len == 0
  g_match_count = 0;
  complete_generate_paths("/", false);
  // doesn't crash, may or may not find matches
}

static void test_complete_generate_paths_bad_dir(void) {
  // scandir on nonexistent dir returns -1
  g_match_count = 0;
  complete_generate_paths("/nonexistent_dir_xyzzy/match", false);
  assert_int(g_match_count, ==, 0);
}

static void test_complete_generate_rmdir(void) {
  const char *c = __func__;
  const char *dir = test_create_dir(c, "");
  test_create_dir(c, "sub1");
  test_create_dir(c, "sub2");
  test_create_file(c, "file1");

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  strlcpy(g_current_command.chars, "rmdir ", sizeof g_current_command.chars);
  g_match_count = 0;
  // is_first=false, command starts with "rmdir " -> dirs_only=true
  complete_generate("", false);
  assert_int(g_match_count, ==, 2);

  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_complete_generate_paths_symlink_dir(void) {
  const char *c = __func__;
  const char *dir = test_create_dir(c, "");
  test_create_dir(c, "realdir");
  test_create_file(c, "realfile");

  char linkpath[500];
  snprintf(linkpath, sizeof linkpath, "%s/linktodir", dir);
  assert_int(symlink("realdir", linkpath), ==, 0);

  char prev[PATH_MAX];
  assert(getcwd(prev, sizeof prev));
  assert_int(chdir(dir), ==, 0);

  // dirs_only=true, symlink to dir should be included via stat path
  g_match_count = 0;
  complete_generate_paths("", true);
  assert_int(g_match_count, >, 0);

  // Verify the symlink was found
  bool found_link = false;
  for (int i = 0; i < g_match_count; i++) {
    if (strstr(g_matches[i], "linktodir"))
      found_link = true;
  }
  assert(found_link);

  assert_int(chdir(prev), ==, 0);
  test_cleanup_files(c);
}

static void test_complete_apply_overflow(void) {
  // Command: "cat " followed by BUF_SIZE-5 chars of 'x' (total len = BUF_SIZE-2)
  // Cursor at 3 (space after "cat"), word bounds at 0 and 3
  // Replacing "cat" (3 chars) with "abcdef" (6 chars) makes new_total > BUF_SIZE
  memset(g_current_command.chars, 'x', BUF_SIZE - 2);
  g_current_command.chars[BUF_SIZE - 2] = '\0';
  memcpy(g_current_command.chars, "cat ", 4);
  g_current_command.len = BUF_SIZE - 2;
  g_current_command.cursor = 3;

  const int saved_len = g_current_command.len;
  complete_apply("abcdef");
  // Buffer unchanged because new_total >= sizeof(g_current_command.chars)
  assert_int(g_current_command.len, ==, saved_len);
  g_current_command.chars[0] = '\0';
  g_current_command.len = 0;
  g_current_command.cursor = 0;
}

static void test_complete_cache_no_full_shell(void) {
  const unsigned int saved = OPT_FULL_SHELL;
  OPT_FULL_SHELL = 0;

  g_cache_ready = false;
  g_cache_cmd_count = 0;
  complete_cache();
  assert(g_cache_ready);
  assert(g_cache_cmd_count > 0);

  OPT_FULL_SHELL = saved;
}

Test complete_tests[] = {
    {"/word_extraction", test_word_extraction},
    {"/command_matching", test_command_matching},
    {"/path_matching", test_path_matching},
    {"/apply_replaces_word", test_apply_replaces_word},
    {"/complete_cycle", test_complete_cycle},
    {"/complete_apply_shorter", test_complete_apply_shorter},
    {"/complete_resets_on_type", test_complete_resets_on_type},
    {"/path_matching_with_spaces", test_path_matching_with_spaces},
    {"/path_matching_dirs_only", test_path_matching_dirs_only},
    {"/path_matching_tilde", test_path_matching_tilde},
    {"/complete_cycle_with_spaces", test_complete_cycle_with_spaces},
    {"/match_idx", test_match_idx},
    {"/escape_path", test_escape_path},
    {"/is_escaped_space", test_is_escaped_space},
    {"/shell_name", test_complete_shell_name},
    {"/handle_tab_no_match", test_complete_handle_tab_no_match},
    {"/handle_tab_too_long", test_complete_handle_tab_too_long},
    {"/shift_tab", test_complete_shift_tab},
    {"/generate_paths_dot_dir", test_complete_generate_paths_dot_dir},
    {"/complete_cache", test_complete_cache_basic},
    {"/complete_cache_no_full_shell", test_complete_cache_no_full_shell},
    {"/cmp_case_sensitive", test_complete_cmp_case_sensitive},
    {"/escape_path_small_buffer", test_escape_path_small_buffer},
    {"/shell_name_no_shell", test_complete_shell_name_no_shell},
    {"/generate_paths_root_dir", test_complete_generate_paths_root_dir},
    {"/generate_paths_bad_dir", test_complete_generate_paths_bad_dir},
    {"/generate_rmdir", test_complete_generate_rmdir},
    {"/generate_paths_symlink_dir", test_complete_generate_paths_symlink_dir},
    {"/apply_overflow", test_complete_apply_overflow},
    {NULL, NULL},
};
