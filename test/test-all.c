#include "color_test.c"
#include "command_test.c"
#include "complete_test.c"
#include "copy_test.c"
#include "draw_test.c"
#include "nav_test.c"
#include "os_test.c"
#include "preview_test.c"
#include "sixel_test.c"
#include "status_test.c"
#include <dirent.h>

static int count_test_files(const char *base_path) {
  int count = 0;

  char path[1000];
  struct dirent *dp;
  DIR *dir = opendir(base_path);

  if (!dir)
    return 0;

  while ((dp = readdir(dir)) != NULL) {
    if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0) {
      continue;
    }

    size_t len = strlen(dp->d_name);
    if (len > 6 && strcmp(dp->d_name + (len - 7), "_test.c") == 0) {
      count++;
    }

    strcpy(path, base_path);
    strcat(path, "/");
    strcat(path, dp->d_name);
    count += count_test_files(path);
  }

  closedir(dir);
  return count;
}

void test_all_testfiles_included(void);

Test main_tests[] = {
    {"/all_testfiles_included", test_all_testfiles_included},
    {NULL, NULL},
};

Suite test_suites[] = {
    {"main", main_tests},       {"color", color_tests}, {"command", command_tests}, {"complete", complete_tests},
    {"copy", copy_tests},       {"draw", draw_tests},   {"nav", nav_tests},         {"os", os_tests},
    {"preview", preview_tests}, {"sixel", sixel_tests}, {"status", status_tests},   {NULL, NULL},
};

void test_all_testfiles_included(void) {
  assert_int(count_test_files("test"), ==, sizeof(test_suites) / sizeof(test_suites[0]) - 2);
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], "--sighup-test-helper") == 0) {
    const pid_t pid = fork();
    if (pid == 0) {
      const char *const marker = "/tmp/clf_test_sighup_daemon_result";
      usleep(10000);
      FILE *f = fopen(marker, "w");
      if (f) {
        fputs("alive", f);
        fclose(f);
      }
      _exit(0);
    }
    _exit(0);
  }

  return run_all(test_suites) > 0;
}
