#include "test.c"

#include "../os.c"

static void test_os_exec_output(void) {
  // Info message from stdout
  {
    os_exec_output("echo 'hello'", "world");
    assert_string_equal("hello world\n", g_msg);
    assert(g_msg_type == MSG_TYPE_INFO);
  }

  // Error message from invalid command
  {
    os_exec_output("echozzz", "");
    test_assert_string_contains(g_msg, "command not found");
    assert(g_msg_type == MSG_TYPE_ERROR);
  }

  // Error message from stderr (command fails with non-zero exit)
  {
    os_exec_output("sh -c 'echo error >&2; exit 1'", "");
    test_assert_string_contains(g_msg, "error");
    assert(g_msg_type == MSG_TYPE_ERROR);
  }

  // Working directory is updated if cd in command
  {
    char initial_cwd[PATH_MAX];
    assert(getcwd(initial_cwd, sizeof(initial_cwd)));
    assert_string_equal(initial_cwd, g_cwd);

    os_exec_output("cd /tmp", "");
    test_assert_string_contains(g_cwd, "/tmp");

    char cwd[500];
    assert(getcwd(cwd, sizeof(cwd)));
    test_assert_string_contains(cwd, "/tmp");
  }
}

static void test_shell_quote(void) {
  char buf[BUF_SIZE];

  shell_quote("", buf, sizeof buf);
  assert_string_equal("''", buf);

  shell_quote("file.txt", buf, sizeof buf);
  assert_string_equal("'file.txt'", buf);

  shell_quote("my file.txt", buf, sizeof buf);
  assert_string_equal("'my file.txt'", buf);

  shell_quote("it's.txt", buf, sizeof buf);
  assert_string_equal("'it'\\''s.txt'", buf);

  shell_quote("$HOME/file", buf, sizeof buf);
  assert_string_equal("'$HOME/file'", buf);

  shell_quote("`backtick`", buf, sizeof buf);
  assert_string_equal("'`backtick`'", buf);

  // buf_size == 0: returns without modifying buffer
  {
    buf[0] = 'X';
    shell_quote("hello", buf, 0);
    assert_int(buf[0], ==, 'X');
  }

  // small buffer with single quote: escape sequence truncated at the quote
  {
    char small_buf[3];
    shell_quote("a'b", small_buf, sizeof small_buf);
    // buf slots: [0] = opening ', [1] = 'a', [2] = '\0' (closing ' can't fit)
    assert_int(strlen(small_buf), ==, 2);
    assert_int(small_buf[0], ==, '\'');
  }

  // tiny buffer: can only fit opening quote
  {
    char tiny_buf[2];
    shell_quote("a'b", tiny_buf, sizeof tiny_buf);
    assert_int(strlen(tiny_buf), ==, 1);
    assert_int(tiny_buf[0], ==, '\'');
  }
}

static void test_os_popen_full_shell_basic(void) {
  char buf[BUF_SIZE];
  int status;

  // Simple command that echoes
  status = os_popen_full_shell("echo hello; exit 0", buf, sizeof buf, NULL, 0);
  assert_int(status, ==, 0);
  assert_string_equal(buf, "hello");

  // Multiple words
  status = os_popen_full_shell("echo hello world; exit 0", buf, sizeof buf, NULL, 0);
  assert_int(status, ==, 0);
  assert_string_equal(buf, "hello world");

  // Command that fails returns non-zero
  status = os_popen_full_shell("exit 42", buf, sizeof buf, NULL, 0);
  assert_int(status, ==, 42);
}

static void test_os_popen_full_shell_signal_handlers(void) {
  struct sigaction sa_before, sa_after;

  sigaction(SIGINT, NULL, &sa_before);
  char buf[BUF_SIZE];
  os_popen_full_shell("echo test; exit 0", buf, sizeof buf, NULL, 0);
  sigaction(SIGINT, NULL, &sa_after);
  assert(sa_before.sa_handler == sa_after.sa_handler);
  assert_int(sa_before.sa_flags, ==, sa_after.sa_flags);

  sigaction(SIGQUIT, NULL, &sa_before);
  os_popen_full_shell("echo test; exit 0", buf, sizeof buf, NULL, 0);
  sigaction(SIGQUIT, NULL, &sa_after);
  assert(sa_before.sa_handler == sa_after.sa_handler);
  assert_int(sa_before.sa_flags, ==, sa_after.sa_flags);
}

static void test_os_popen_full_shell_chdir(void) {
  char initial_cwd[PATH_MAX];
  assert(getcwd(initial_cwd, sizeof(initial_cwd)));
  assert_string_equal(initial_cwd, g_cwd);

  // Running through os_exec_output with full shell path should update CWD
  os_exec_output("cd /tmp", "");
  test_assert_string_contains(g_cwd, "/tmp");
}

static void test_os_popen_full_shell_ansi_preserved(void) {
  // ANSI escape sequences should be preserved in output
  os_exec_output("printf '\\033[31mred\\033[0m'", "");
  assert_string_equal(g_msg, "\033[31mred\033[0m");
}

static void test_os_exec_spaces(void) {
  g_msg[0] = '\0';

  strcpy(g_cursor.name, "my file.txt");
  assert(os_exec("true", g_cursor.name));
  assert(g_msg[0] == '\0');

  strcpy(g_cursor.name, "it's.txt");
  assert(os_exec("true", g_cursor.name));
  assert(g_msg[0] == '\0');
}

static void test_os_exec_output_spaces(void) {
  // $f is exported to child process, so use sh -c to read it
  g_msg[0] = '\0';
  strcpy(g_cursor.name, "my file.txt");
  os_exec_output("sh -c 'echo \"$f\"'", "");
  test_assert_string_contains(g_msg, "my file.txt");
  assert(g_msg_type == MSG_TYPE_INFO);

  g_msg[0] = '\0';
  strcpy(g_cursor.name, "it's.txt");
  os_exec_output("sh -c 'echo \"$f\"'", "");
  test_assert_string_contains(g_msg, "it's.txt");
  assert(g_msg_type == MSG_TYPE_INFO);
}

static void test_build_cmd_too_long(void) {
  char cmd[16];
  // g_cursor.name is too long -> build_cmd returns false
  strcpy(g_cursor.name, "a_very_long_filename_that_exceeds_buffer_size");
  assert(!build_cmd(cmd, sizeof cmd, "echo", "", ""));
}

static void test_os_exec_output_error(void) {
  // os_exec_output_deferred with a failing command
  os_exec_output("nonexistent_command_xyz", "");
  assert_int(g_msg_type, ==, MSG_TYPE_ERROR);
}

static void test_os_sighup_daemon_race(void) {
  const char *const marker = "/tmp/clf_test_sighup_daemon_result";
  remove(marker);

  char helper_path[PATH_MAX];
  const ssize_t n = readlink("/proc/self/exe", helper_path, sizeof(helper_path) - 1);
  assert(n > 0);
  helper_path[n] = '\0';

  char cmd[PATH_MAX + 64];
  const int wrote = snprintf(cmd, sizeof cmd, "'%s' --sighup-test-helper", helper_path);
  assert_int(wrote, <, (int)sizeof(cmd));

  os_exec_output(cmd, "");

  usleep(50000);

  struct stat st = {0};
  assert_int(stat(marker, &st), ==, 0);
  remove(marker);
}

static void test_is_tui_output(void) {
  assert(is_tui_output("\033[?1049h") == true);
  assert(is_tui_output("\033[?1047h") == true);
  assert(is_tui_output("\033[?47h") == true);
  assert(is_tui_output("\033[6n") == true);
  assert(is_tui_output("\033[c") == true);
  assert(is_tui_output("plain text") == false);
  assert(is_tui_output("\033[31mred\033[0m") == false);
}

static void test_popen_full_shell_no_shell(void) {
  const unsigned int saved = OPT_FULL_SHELL;
  OPT_FULL_SHELL = 0;

  char buf[128];
  int r = os_popen_full_shell("echo neat; exit 0", buf, sizeof buf, NULL, 0);
  assert_int(r, ==, 0);
  assert_string_equal(buf, "neat");

  OPT_FULL_SHELL = saved;
}

static void test_os_exec_build_cmd_fail(void) {
  g_msg_type = MSG_TYPE_INFO;
  g_msg[0] = '\0';
  strcpy(g_cursor.name, "");

  char long_cmd[BUF_SIZE];
  memset(long_cmd, 'e', sizeof long_cmd - 6);
  long_cmd[sizeof long_cmd - 6] = '\0';

  assert(!os_exec(long_cmd, ""));
  assert(g_msg_type == MSG_TYPE_ERROR);
  test_assert_string_contains(g_msg, "command too long");
}

static void test_os_exec_output_deferred_build_cmd_fail(void) {
  g_msg_type = MSG_TYPE_INFO;
  g_msg[0] = '\0';
  strcpy(g_cursor.name, "");

  char long_cmd[BUF_SIZE];
  memset(long_cmd, 'e', sizeof long_cmd - 77);
  long_cmd[sizeof long_cmd - 77] = '\0';

  os_exec_output_deferred(long_cmd, "", NULL, 0);
  assert(g_msg_type == MSG_TYPE_ERROR);
  test_assert_string_contains(g_msg, "command too long");
}

Test os_tests[] = {
    {"/exec_output", test_os_exec_output},
    {"/shell_quote", test_shell_quote},
    {"/popen_full_shell_basic", test_os_popen_full_shell_basic},
    {"/popen_full_shell_no_shell", test_popen_full_shell_no_shell},
    {"/popen_full_shell_signal_handlers", test_os_popen_full_shell_signal_handlers},
    {"/popen_full_shell_chdir", test_os_popen_full_shell_chdir},
    {"/popen_full_shell_ansi_preserved", test_os_popen_full_shell_ansi_preserved},
    {"/exec_spaces", test_os_exec_spaces},
    {"/exec_output_spaces", test_os_exec_output_spaces},
    {"/build_cmd_too_long", test_build_cmd_too_long},
    {"/exec_output_error", test_os_exec_output_error},
    {"/is_tui_output", test_is_tui_output},
    {"/sighup_daemon_race", test_os_sighup_daemon_race},
    {"/exec_build_cmd_fail", test_os_exec_build_cmd_fail},
    {"/exec_output_deferred_build_cmd_fail", test_os_exec_output_deferred_build_cmd_fail},
    {NULL, NULL},
};
