#include "test.c"

#include "../preview.c"

static void test_preview_invalidate(void) {
  snprintf(g_preview_current_path, sizeof g_preview_current_path, "%s", "/some/path");
  preview_invalidate();
  assert_int(g_preview_current_path[0], ==, '\0');
}

static void test_preview_is_current(void) {
  // No preview active
  {
    g_preview_current_path[0] = '\0';
    snprintf(g_cwd, sizeof g_cwd, "%s", "/tmp");
    assert(!preview_is_current("nonexistent"));
  }

  // Same file with same mtime
  {
    char *full_path = test_create_file("preview", "testfile.txt");
    snprintf(g_cwd, sizeof g_cwd, "%s", "/tmp/preview");
    snprintf(g_preview_current_path, sizeof g_preview_current_path, "%s", full_path);
    struct stat st;
    assert_int(stat(full_path, &st), ==, 0);
    g_preview_current_mtime = st.st_mtime;
    assert(preview_is_current("testfile.txt"));

    // Same file with different mtime
    g_preview_current_mtime = st.st_mtime + 1;
    assert(!preview_is_current("testfile.txt"));
    g_preview_current_mtime = st.st_mtime;

    // Different file
    char *full_path2 = test_create_file("preview", "file2.txt");
    assert(!preview_is_current("file2.txt"));

    free(full_path);
    free(full_path2);
    test_cleanup_files("preview");
  }

  // File that doesn't exist
  {
    snprintf(g_cwd, sizeof g_cwd, "%s", "/tmp/preview");
    snprintf(g_preview_current_path, sizeof g_preview_current_path, "%s", "/tmp/preview/deleted.txt");
    g_preview_current_mtime = 0;
    assert(!preview_is_current("deleted.txt"));
  }

  // Path too long for snprintf
  {
    g_preview_current_path[0] = 'x';
    char long_name[PATH_MAX + 10];
    memset(long_name, 'a', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = '\0';
    assert(!preview_is_current(long_name));
  }
}

static void test_render_ansi_line(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    int y = 1;
    int lsp = 0;
    bool truncated = false;
    ansi_state_t state;
    ansi_state_reset(&state);

    render_ansi_line(0, 80, 24, "hello world", 11, &y, &lsp, &truncated, &state);
    assert_int(y, ==, 2);
    assert_int(truncated, ==, false);
    assert_int(tb_fake_get_cell(0, 1).ch, ==, 'h');
    assert_int(tb_fake_get_cell(10, 1).ch, ==, 'd');
  }

  // truncated: y already at bottom
  {
    int y = 24;
    int lsp = 0;
    bool truncated = false;
    ansi_state_t state;
    ansi_state_reset(&state);

    render_ansi_line(0, 80, 24, "test", 4, &y, &lsp, &truncated, &state);
    assert_int(truncated, ==, true);
    assert_int(y, ==, 24);
  }

  tb_shutdown();
  tb_fake_reset();
}

Test preview_tests[] = {
    {"/preview_invalidate", test_preview_invalidate},
    {"/preview_is_current", test_preview_is_current},
    {"/render_ansi_line", test_render_ansi_line},
    {NULL, NULL},
};
