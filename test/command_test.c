#include "../command.c"
#include "test.c"

static void test_command_mode_enter(void) {
  g_current_command.chars[0] = 'x';
  g_current_command.cursor = 5;
  g_current_command.len = 3;

  command_mode_enter();

  assert_int(g_current_command.cursor, ==, 0);
  assert_int(g_current_command.chars[0], ==, '\0');
  assert_int(g_current_command.len, ==, 0);
  assert_int(command_history.cursor, ==, command_history.count);
}

static void test_command_history_add(void) {
  command_history.count = 0;
  command_history.cursor = 0;

  // add a command
  {
    strlcpy(g_current_command.chars, "hello", sizeof g_current_command.chars);
    command_history_add();
    assert_int(command_history.count, ==, 1);
    assert_string_equal(command_history.history[0], "hello");
  }

  // add another
  {
    strlcpy(g_current_command.chars, "world", sizeof g_current_command.chars);
    command_history_add();
    assert_int(command_history.count, ==, 2);
    assert_string_equal(command_history.history[1], "world");
  }

  // overflow: wrap around ring buffer
  {
    command_history.count = CMD_HISTORY_MAX;
    strlcpy(g_current_command.chars, "overflow", sizeof g_current_command.chars);
    command_history_add();
    assert_int(command_history.count, ==, CMD_HISTORY_MAX + 1);
    assert_string_equal(command_history.history[0], "overflow");
  }
}

static void test_command_history_prev(void) {
  // no commands in history
  {
    command_history.count = 0;
    command_history.cursor = 0;
    strlcpy(g_current_command.chars, "original", sizeof g_current_command.chars);
    g_current_command.len = 8;
    g_current_command.cursor = 8;
    command_history_prev();
    assert_string_equal(g_current_command.chars, "original");
  }

  // navigate back in history
  {
    command_history.count = 3;
    command_history.cursor = 3;
    strlcpy(command_history.history[0], "cmd1", sizeof command_history.history[0]);
    strlcpy(command_history.history[1], "cmd2", sizeof command_history.history[0]);
    strlcpy(command_history.history[2], "cmd3", sizeof command_history.history[0]);
    command_history_prev();
    assert_int(command_history.cursor, ==, 2);
    assert_string_equal(g_current_command.chars, "cmd3");
    assert_int(g_current_command.cursor, ==, 4);
    assert_int(g_current_command.len, ==, 4);
  }

  // navigate again
  {
    command_history_prev();
    assert_int(command_history.cursor, ==, 1);
    assert_string_equal(g_current_command.chars, "cmd2");
  }

  // history overflow: oldest is count - CMD_HISTORY_MAX
  {
    command_history.count = CMD_HISTORY_MAX + 5;
    command_history.cursor = CMD_HISTORY_MAX + 3;
    for (int i = 0; i < CMD_HISTORY_MAX + 5; i++) {
      char buf[16];
      snprintf(buf, sizeof buf, "cmd%d", i);
      strlcpy(command_history.history[i % CMD_HISTORY_MAX], buf, sizeof command_history.history[0]);
    }
    command_history_prev();
    assert_int(command_history.cursor, ==, CMD_HISTORY_MAX + 2);
    char expected[16];
    snprintf(expected, sizeof expected, "cmd%d", CMD_HISTORY_MAX + 2);
    assert_string_equal(g_current_command.chars, expected);
  }

  // at oldest entry: no-op
  {
    command_history.count = CMD_HISTORY_MAX + 5;
    command_history.cursor = 5; // oldest = count - MAX = 5
    g_current_command.chars[0] = 'x';
    g_current_command.len = 1;
    command_history_prev();
    assert_int(g_current_command.chars[0], ==, 'x');
  }
}

static void test_command_history_next(void) {
  // cursor at count: no-op
  {
    command_history.count = 3;
    command_history.cursor = 3;
    strlcpy(g_current_command.chars, "original", sizeof g_current_command.chars);
    command_history_next();
    assert_string_equal(g_current_command.chars, "original");
  }

  // navigate forward
  {
    command_history.count = 3;
    command_history.cursor = 1;
    strlcpy(command_history.history[1], "cmd2", sizeof command_history.history[0]);
    strlcpy(command_history.history[2], "cmd3", sizeof command_history.history[0]);
    command_history_next();
    assert_int(command_history.cursor, ==, 2);
    assert_string_equal(g_current_command.chars, "cmd3");
  }

  // navigate past end: clear and return
  {
    command_history.count = 2;
    command_history.cursor = 1;
    g_current_command.chars[0] = 'x';
    command_history_next();
    assert_int(command_history.cursor, ==, 2);
    assert_int(g_current_command.chars[0], ==, '\0');
    assert_int(g_current_command.len, ==, 0);
    assert_int(g_current_command.cursor, ==, 0);
  }

  // cursor >= count: no-op
  {
    command_history.count = 3;
    command_history.cursor = 5;
    strlcpy(g_current_command.chars, "kept", sizeof g_current_command.chars);
    command_history_next();
    assert_string_equal(g_current_command.chars, "kept");
  }

  // forward within overflow window
  {
    command_history.count = CMD_HISTORY_MAX + 3;
    command_history.cursor = CMD_HISTORY_MAX;
    const int next_idx = (CMD_HISTORY_MAX + 1) % CMD_HISTORY_MAX;
    strlcpy(command_history.history[next_idx], "nextcmd", sizeof command_history.history[0]);
    command_history_next();
    assert_int(command_history.cursor, ==, CMD_HISTORY_MAX + 1);
    assert_string_equal(g_current_command.chars, "nextcmd");
  }
}

Test command_tests[] = {
    {"/mode_enter", test_command_mode_enter},
    {"/history_add", test_command_history_add},
    {"/history_prev", test_command_history_prev},
    {"/history_next", test_command_history_next},
    {NULL, NULL},
};
