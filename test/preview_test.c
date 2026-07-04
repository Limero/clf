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
}

Test preview_tests[] = {
    {"/preview_invalidate", test_preview_invalidate},
    {"/preview_is_current", test_preview_is_current},
    {NULL, NULL},
};
