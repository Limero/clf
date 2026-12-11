#include "test.c"

#include "../status.c"

static void test_status_permstring(void) {
  char out[11];

  // regular file, no permissions
  {
    status_permstring(S_IFREG, out);
    assert_string_equal(out, "----------");
  }

  // directory
  {
    status_permstring(S_IFDIR, out);
    assert_string_equal(out, "d---------");
  }

  // char device
  {
    status_permstring(S_IFCHR, out);
    assert_string_equal(out, "c---------");
  }

  // block device
  {
    status_permstring(S_IFBLK, out);
    assert_string_equal(out, "b---------");
  }

  // symlink
  {
    status_permstring(S_IFLNK, out);
    assert_string_equal(out, "l---------");
  }

  // fifo
  {
    status_permstring(S_IFIFO, out);
    assert_string_equal(out, "p---------");
  }

  // socket
  {
    status_permstring(S_IFSOCK, out);
    assert_string_equal(out, "s---------");
  }

  // user read
  {
    status_permstring(S_IFREG | S_IRUSR, out);
    assert_string_equal(out, "-r--------");
  }

  // user read + write
  {
    status_permstring(S_IFREG | S_IRUSR | S_IWUSR, out);
    assert_string_equal(out, "-rw-------");
  }

  // user read + write + execute
  {
    status_permstring(S_IFREG | S_IRUSR | S_IWUSR | S_IXUSR, out);
    assert_string_equal(out, "-rwx------");
  }

  // group read
  {
    status_permstring(S_IFREG | S_IRGRP, out);
    assert_string_equal(out, "----r-----");
  }

  // group write
  {
    status_permstring(S_IFREG | S_IWGRP, out);
    assert_string_equal(out, "-----w----");
  }

  // group execute
  {
    status_permstring(S_IFREG | S_IXGRP, out);
    assert_string_equal(out, "------x---");
  }

  // other read
  {
    status_permstring(S_IFREG | S_IROTH, out);
    assert_string_equal(out, "-------r--");
  }

  // other write
  {
    status_permstring(S_IFREG | S_IWOTH, out);
    assert_string_equal(out, "--------w-");
  }

  // other execute
  {
    status_permstring(S_IFREG | S_IXOTH, out);
    assert_string_equal(out, "---------x");
  }

  // all user permissions
  {
    status_permstring(S_IFREG | S_IRWXU, out);
    assert_string_equal(out, "-rwx------");
  }

  // all group permissions
  {
    status_permstring(S_IFREG | S_IRWXG, out);
    assert_string_equal(out, "----rwx---");
  }

  // all other permissions
  {
    status_permstring(S_IFREG | S_IRWXO, out);
    assert_string_equal(out, "-------rwx");
  }

  // full permissions (0777)
  {
    status_permstring(S_IFREG | 0777, out);
    assert_string_equal(out, "-rwxrwxrwx");
  }

  // setuid with execute
  {
    status_permstring(S_IFREG | S_ISUID | S_IXUSR, out);
    assert_string_equal(out, "---s------");
  }

  // setuid without execute (capital S)
  {
    status_permstring(S_IFREG | S_ISUID, out);
    assert_string_equal(out, "---S------");
  }

  // setgid with execute
  {
    status_permstring(S_IFREG | S_ISGID | S_IXGRP, out);
    assert_string_equal(out, "------s---");
  }

  // setgid without execute (capital S)
  {
    status_permstring(S_IFREG | S_ISGID, out);
    assert_string_equal(out, "------S---");
  }

  // sticky with execute
  {
    status_permstring(S_IFREG | S_ISVTX | S_IXOTH, out);
    assert_string_equal(out, "---------t");
  }

  // sticky without execute (capital T)
  {
    status_permstring(S_IFREG | S_ISVTX, out);
    assert_string_equal(out, "---------T");
  }

  // all special bits with full perms
  {
    status_permstring(S_IFREG | 0777 | S_ISUID | S_ISGID | S_ISVTX, out);
    assert_string_equal(out, "-rwsrwsrwt");
  }

  // all special bits no execute perms
  {
    status_permstring(S_IFREG | S_ISUID | S_ISGID | S_ISVTX, out);
    assert_string_equal(out, "---S--S--T");
  }

  // directory with all special bits
  {
    status_permstring(S_IFDIR | 0777 | S_ISUID | S_ISGID | S_ISVTX, out);
    assert_string_equal(out, "drwsrwsrwt");
  }
}

static void test_status_human_size(void) {
  char out[8];

  // zero
  {
    status_human_size(0, out);
    assert_string_equal(out, "0B");
  }

  // 1 byte
  {
    status_human_size(1, out);
    assert_string_equal(out, "1B");
  }

  // 1023 bytes (still bytes)
  {
    status_human_size(1023, out);
    assert_string_equal(out, "1023B");
  }

  // 1024 bytes -> 1K
  {
    status_human_size(1024, out);
    assert_string_equal(out, "1K");
  }

  // 1536 bytes -> 1.5K
  {
    status_human_size(1536, out);
    assert_string_equal(out, "1.5K");
  }

  // 2048 bytes -> 2K
  {
    status_human_size(2048, out);
    assert_string_equal(out, "2K");
  }

  // 1023 KiB (still KiB)
  {
    status_human_size(1023LL * 1024, out);
    assert_string_equal(out, "1023K");
  }

  // 1 MiB
  {
    status_human_size(1024LL * 1024, out);
    assert_string_equal(out, "1M");
  }

  // 1.5 MiB
  {
    status_human_size(1536LL * 1024, out);
    assert_string_equal(out, "1.5M");
  }

  // 1023 MiB (still MiB)
  {
    status_human_size(1023LL * 1024 * 1024, out);
    assert_string_equal(out, "1023M");
  }

  // 1 GiB
  {
    status_human_size(1024LL * 1024 * 1024, out);
    assert_string_equal(out, "1G");
  }

  // 1 TiB
  {
    status_human_size(1024LL * 1024 * 1024 * 1024, out);
    assert_string_equal(out, "1T");
  }

  // 1 PiB
  {
    status_human_size(1024LL * 1024 * 1024 * 1024 * 1024, out);
    assert_string_equal(out, "1P");
  }

  // beyond PiB (max unit, stays at P)
  {
    status_human_size(1024LL * 1024 * 1024 * 1024 * 1024 * 1024, out);
    assert_string_equal(out, "1024P");
  }
}

static void test_status_normal_string(void) {
  struct stat st = {0};
  st.st_mode = S_IFREG | 0644;
  st.st_uid = getuid();
  st.st_gid = getgid();
  st.st_size = 1024;
  st.st_mtime = time(NULL);

  char *result = status_normal_string(&st);
  assert(result != NULL);

  // starts with the correct permission string
  {
    test_assert_string_contains(result, "-rw-r--r--");
  }

  // contains the current user name, or "UNKNOWN" when there's no passwd entry
  // for this uid (e.g. in a sandbox)
  {
    const struct passwd *pw = getpwuid(getuid());
    test_assert_string_contains(result, pw ? pw->pw_name : "UNKNOWN");
  }

  // contains the size portion
  {
    char expected_size[8];
    status_human_size(1024, expected_size);
    test_assert_string_contains(result, expected_size);
  }

  // with different permissions
  {
    st.st_mode = S_IFREG | 0755;
    char *r2 = status_normal_string(&st);
    test_assert_string_contains(r2, "-rwxr-xr-x");
  }
}

Test status_tests[] = {
    {"/permstring", test_status_permstring},
    {"/human_size", test_status_human_size},
    {"/normal_string", test_status_normal_string},
    {NULL, NULL},
};
