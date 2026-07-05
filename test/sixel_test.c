#include "test.c"

#include "../sixel.c"

static void test_sixel_try_parse_char(void) {
  // Regular character, no ESC waiting
  {
    bool esc_waiting = false;
    char line_buf[64] = {0};
    size_t line_len = 0;
    char *data = NULL;
    size_t data_len = 0;

    const int result = sixel_try_parse_char(&esc_waiting, 'a', NULL, 0, line_buf, &line_len, &data, &data_len);
    assert_int(result, ==, 0);
    assert_int(esc_waiting, ==, false);
    assert_int(line_len, ==, 0);
    assert_int(data_len, ==, 0);
    assert(data == NULL);
  }

  // 0x1B byte sets esc_waiting flag
  {
    bool esc_waiting = false;
    char line_buf[64] = {0};
    size_t line_len = 0;
    char *data = NULL;
    size_t data_len = 0;

    const int result = sixel_try_parse_char(&esc_waiting, 0x1B, NULL, 0, line_buf, &line_len, &data, &data_len);
    assert_int(result, ==, 1);
    assert_int(esc_waiting, ==, true);
    assert_int(line_len, ==, 0);
    assert_int(data_len, ==, 0);
    assert(data == NULL);
  }

  // ESC + P with no tail data
  {
    bool esc_waiting = true;
    char line_buf[64] = {0};
    size_t line_len = 0;
    char *data = NULL;
    size_t data_len = 0;

    const int result = sixel_try_parse_char(&esc_waiting, 'P', NULL, 0, line_buf, &line_len, &data, &data_len);
    assert_int(result, ==, 2);
    assert_int(esc_waiting, ==, false);
    assert_int(line_len, ==, 0);
    assert_int(data_len, ==, 2);
    assert(data != NULL);
    assert_int((unsigned char)data[0], ==, 0x1B);
    assert_int(data[1], ==, 'P');
    free(data);
  }

  // ESC + P with tail data appended
  {
    bool esc_waiting = true;
    char line_buf[64] = {0};
    size_t line_len = 0;
    char *data = NULL;
    size_t data_len = 0;
    const unsigned char tail[] = {'X', 'Y', 'Z'};

    const int result = sixel_try_parse_char(&esc_waiting, 'P', tail, 3, line_buf, &line_len, &data, &data_len);
    assert_int(result, ==, 2);
    assert_int(esc_waiting, ==, false);
    assert_int(line_len, ==, 0);
    assert_int(data_len, ==, 5);
    assert(data != NULL);
    assert_int((unsigned char)data[0], ==, 0x1B);
    assert_int(data[1], ==, 'P');
    assert_int((unsigned char)data[2], ==, 'X');
    assert_int((unsigned char)data[3], ==, 'Y');
    assert_int((unsigned char)data[4], ==, 'Z');
    free(data);
  }

  // ESC + non-P appends 0x1B to line buffer
  {
    bool esc_waiting = true;
    char line_buf[64] = {0};
    size_t line_len = 0;
    char *data = NULL;
    size_t data_len = 0;

    const int result = sixel_try_parse_char(&esc_waiting, '[', NULL, 0, line_buf, &line_len, &data, &data_len);
    assert_int(result, ==, 0);
    assert_int(esc_waiting, ==, false);
    assert_int(line_len, ==, 1);
    assert_int((unsigned char)line_buf[0], ==, 0x1B);
    assert_int(data_len, ==, 0);
    assert(data == NULL);
  }

  // ESC + non-P preserves existing line buffer content
  {
    bool esc_waiting = true;
    char line_buf[64] = "hello";
    size_t line_len = 5;
    char *data = NULL;
    size_t data_len = 0;

    const int result = sixel_try_parse_char(&esc_waiting, '[', NULL, 0, line_buf, &line_len, &data, &data_len);
    assert_int(result, ==, 0);
    assert_int(esc_waiting, ==, false);
    assert_int(line_len, ==, 6);
    assert_int(line_buf[0], ==, 'h');
    assert_int((unsigned char)line_buf[5], ==, 0x1B);
    assert_int(data_len, ==, 0);
    assert(data == NULL);
  }
}

static void test_sixel_clear_active(void) {
  // Not active: returns immediately
  {
    g_sixel_active = false;
    sixel_clear_active(0);
    assert_int(g_sixel_active, ==, false);
  }

  // Active with small terminal: loop body not entered
  {
    tb_fake_set_size(80, 2);
    tb_fake_reset();
    tb_init();

    g_sixel_active = true;
    sixel_clear_active(0);
    assert_int(g_sixel_active, ==, false);

    tb_shutdown();
    tb_fake_reset();
  }

  // Active: writes clear sequences for each row
  {
    int pipefd[2];
    assert_int(pipe(pipefd), ==, 0);
    const int saved_wfd = global.wfd;
    global.wfd = pipefd[1];

    tb_fake_set_size(80, 10);
    tb_fake_reset();
    tb_init();

    g_sixel_active = true;
    sixel_clear_active(3);
    assert_int(g_sixel_active, ==, false);

    close(pipefd[1]);
    char buf[4096] = {0};
    const ssize_t n = read(pipefd[0], buf, sizeof buf - 1);
    assert(n > 0);
    buf[n] = '\0';
    test_assert_string_contains(buf, "\033[2;4H\033[K");
    test_assert_string_contains(buf, "\033[5;4H\033[K");

    close(pipefd[0]);
    tb_shutdown();
    tb_fake_reset();
    global.wfd = saved_wfd;
  }
}

static void test_sixel_display_growth(void) {
  // Trigger buffer growth by writing enough data through a pipe from a child process
  int pipefd[2];
  assert_int(pipe(pipefd), ==, 0);

  const size_t extra = BUF_SIZE * 16 + 4096;

  pid_t pid = fork();
  if (pid == 0) {
    // Child: write extra bytes, then exit (closing write end)
    close(pipefd[0]);
    char *big = calloc(extra, 1);
    assert(big != NULL);
    memset(big, 'x', extra);
    memcpy(big + extra - 2, "\033\\", 2);
    write(pipefd[1], big, extra);
    free(big);
    close(pipefd[1]);
    _exit(0);
  }
  assert(pid > 0);
  close(pipefd[1]);

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_preview_generation = 42;
  g_msg_line_count = 1;
  g_sixel_active = false;

  char *sixel_data = malloc(256);
  memcpy(sixel_data, "\033Pq\"1;1;80;24#0!5~", 19);
  const size_t initial_len = 19;
  char read_buf[4096];

  const bool result = sixel_display(pipefd[0], &sixel_data, initial_len, read_buf, sizeof read_buf, 42, 0, 30);
  assert_int(result, ==, false);
  assert_int(g_sixel_active, ==, true);

  close(pipefd[0]);
  free(sixel_data);
  tb_shutdown();
  tb_fake_reset();

  int status;
  waitpid(pid, &status, 0);
}

static void test_sixel_display_idle_timeout(void) {
  const unsigned int saved = g_sixel_idle_max;
  g_sixel_idle_max = 1;

  // Pipe with no data: poll times out 1 time (idle_count >= g_sixel_idle_max), then breaks
  int pipefd[2];
  assert_int(pipe(pipefd), ==, 0);

  int wrpipe[2];
  assert_int(pipe(wrpipe), ==, 0);
  const int saved_wfd = global.wfd;
  global.wfd = wrpipe[1];

  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  g_preview_generation = 42;
  g_msg_line_count = 1;
  g_sixel_active = false;

  char *sixel_data = malloc(256);
  memcpy(sixel_data, "\033Pq\"1;1;80;24#0!5~", 19);
  const size_t initial_len = 19;
  char read_buf[4096];

  // This should wait ~50ms (1 * 50ms poll timeout)
  const bool result = sixel_display(pipefd[0], &sixel_data, initial_len, read_buf, sizeof read_buf, 42, 0, 30);
  assert_int(result, ==, false);
  assert_int(g_sixel_active, ==, true);

  close(wrpipe[1]);
  // Drain the write pipe
  char drain[4096];
  while (read(wrpipe[0], drain, sizeof drain) > 0)
    ;
  close(wrpipe[0]);
  global.wfd = saved_wfd;

  close(pipefd[0]);
  close(pipefd[1]);
  free(sixel_data);

  g_sixel_idle_max = saved;

  tb_shutdown();
  tb_fake_reset();
}

static void test_sixel_display(void) {
  // Stale on entry: generation mismatch, returns true without display
  {
    int pipefd[2];
    assert_int(pipe(pipefd), ==, 0);

    g_preview_generation = 99;
    g_sixel_active = false;

    char *sixel_data = malloc(16);
    memcpy(sixel_data, "\033Ptest", 6);
    const size_t initial_len = 6;
    char read_buf[4096];

    const bool result = sixel_display(pipefd[0], &sixel_data, initial_len, read_buf, sizeof read_buf, 42, 0, 20);
    assert_int(result, ==, true);
    assert_int(g_sixel_active, ==, false);

    close(pipefd[0]);
    close(pipefd[1]);
    free(sixel_data);
  }

  // Successful display: initial data with closed pipe, cells cleared
  {
    int pipefd[2];
    assert_int(pipe(pipefd), ==, 0);
    close(pipefd[1]);

    int wrpipe[2];
    assert_int(pipe(wrpipe), ==, 0);
    const int saved_wfd = global.wfd;
    global.wfd = wrpipe[1];

    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    g_preview_generation = 42;
    g_msg_line_count = 1;
    g_sixel_active = false;

    // Set some cells in preview area to verify they get cleared
    for (int cx = 0; cx < 30; cx++)
      tb_set_cell(cx, 2, 'X', TB_RED, TB_BLUE);

    char *sixel_data = malloc(256);
    // sixel header + data + terminator ESC backslash
    memcpy(sixel_data, "\033Pq\"1;1;80;24#0!5~data\033\\", 24);
    const size_t initial_len = 24;
    char read_buf[4096];

    const bool result = sixel_display(pipefd[0], &sixel_data, initial_len, read_buf, sizeof read_buf, 42, 0, 30);
    assert_int(result, ==, false);
    assert_int(g_sixel_active, ==, true);

    const int preview_bottom = tb_height() - g_msg_line_count;
    for (int cy = 1; cy < preview_bottom; cy++) {
      for (int cx = 0; cx < 30; cx++) {
        const struct tb_cell cell = tb_fake_get_cell(cx, cy);
        assert_int(cell.ch, ==, ' ');
        assert_int(cell.fg, ==, COLOR_DEFAULT);
        assert_int(cell.bg, ==, COLOR_DEFAULT);
      }
    }

    // Verify written escape sequences
    close(wrpipe[1]);
    char wrbuf[4096] = {0};
    const ssize_t n = read(wrpipe[0], wrbuf, sizeof wrbuf - 1);
    assert(n > 0);
    wrbuf[n] = '\0';
    test_assert_string_contains(wrbuf, "\033[2;1H");
    test_assert_string_contains(wrbuf, "\033Pq");

    close(wrpipe[0]);
    global.wfd = saved_wfd;
    close(pipefd[0]);
    free(sixel_data);
    tb_shutdown();
    tb_fake_reset();
  }

  // Pipe with additional data: appended after initial data
  {
    int pipefd[2];
    assert_int(pipe(pipefd), ==, 0);
    const char extra[] = "more\033\\";
    assert_int(write(pipefd[1], extra, 6), ==, 6);
    close(pipefd[1]);

    tb_fake_set_size(80, 24);
    tb_fake_reset();
    tb_init();

    g_preview_generation = 42;
    g_msg_line_count = 0;
    g_sixel_active = false;

    char *sixel_data = malloc(256);
    memcpy(sixel_data, "\033Pq\"1;1;80;24#0!5~", 19);
    const size_t initial_len = 19;
    char read_buf[4096];

    const bool result = sixel_display(pipefd[0], &sixel_data, initial_len, read_buf, sizeof read_buf, 42, 0, 30);
    assert_int(result, ==, false);
    assert_int(g_sixel_active, ==, true);

    const int preview_bottom = tb_height() - (g_msg_line_count ? g_msg_line_count : 1);
    for (int cy = 1; cy < preview_bottom; cy++) {
      for (int cx = 0; cx < 30; cx++) {
        const struct tb_cell cell = tb_fake_get_cell(cx, cy);
        assert_int(cell.ch, ==, ' ');
        assert_int(cell.fg, ==, COLOR_DEFAULT);
        assert_int(cell.bg, ==, COLOR_DEFAULT);
      }
    }

    close(pipefd[0]);
    free(sixel_data);
    tb_shutdown();
    tb_fake_reset();
  }
}

Test sixel_tests[] = {
    {"/try_parse_char", test_sixel_try_parse_char},
    {"/clear_active", test_sixel_clear_active},
    {"/display", test_sixel_display},
    {"/display_growth", test_sixel_display_growth},
    {"/display_idle_timeout", test_sixel_display_idle_timeout},
    {NULL, NULL},
};
