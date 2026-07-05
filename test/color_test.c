#include "test.c"

#include "../color.c"

static void test_ansi_basic_fg(void) {
  ansi_state_t s;
  const char *p;

  ansi_state_reset(&s);
  p = ansi_parse_csi("\033[30m", &s);
  assert_int(s.fg, ==, TB_BLACK);
  assert_int(s.bg, ==, TB_DEFAULT);
  assert_string_equal(p, "");

  ansi_state_reset(&s);
  ansi_parse_csi("\033[31m", &s);
  assert_int(s.fg, ==, TB_RED);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[32m", &s);
  assert_int(s.fg, ==, TB_GREEN);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[33m", &s);
  assert_int(s.fg, ==, TB_YELLOW);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[34m", &s);
  assert_int(s.fg, ==, TB_BLUE);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[35m", &s);
  assert_int(s.fg, ==, TB_MAGENTA);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[36m", &s);
  assert_int(s.fg, ==, TB_CYAN);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[37m", &s);
  assert_int(s.fg, ==, TB_WHITE);
}

static void test_ansi_bright_fg(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[90m", &s);
  assert_int(s.fg, ==, TB_BLACK | TB_BRIGHT);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[91m", &s);
  assert_int(s.fg, ==, TB_RED | TB_BRIGHT);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[97m", &s);
  assert_int(s.fg, ==, TB_WHITE | TB_BRIGHT);
}

static void test_ansi_basic_bg(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[40m", &s);
  assert_int(s.fg, ==, TB_DEFAULT);
  assert_int(s.bg, ==, TB_BLACK);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[41m", &s);
  assert_int(s.bg, ==, TB_RED);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[47m", &s);
  assert_int(s.bg, ==, TB_WHITE);
}

static void test_ansi_bright_bg(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[100m", &s);
  assert_int(s.bg, ==, TB_BLACK | TB_BRIGHT);

  ansi_state_reset(&s);
  ansi_parse_csi("\033[101m", &s);
  assert_int(s.bg, ==, TB_RED | TB_BRIGHT);
}

static void test_ansi_reset(void) {
  ansi_state_t s;

  // Reset with 0
  s.fg = TB_RED;
  s.bg = TB_GREEN;
  ansi_parse_csi("\033[0m", &s);
  assert_int(s.fg, ==, TB_DEFAULT);
  assert_int(s.bg, ==, TB_DEFAULT);

  // Empty SGR (ESC[m) also resets
  s.fg = TB_BLUE;
  s.bg = TB_YELLOW;
  ansi_parse_csi("\033[m", &s);
  assert_int(s.fg, ==, TB_DEFAULT);
  assert_int(s.bg, ==, TB_DEFAULT);
}

static void test_ansi_bold(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[1m", &s);
  assert_int(s.fg & TB_BOLD, ==, TB_BOLD);

  // Bold + color
  ansi_state_reset(&s);
  ansi_parse_csi("\033[1;31m", &s);
  assert_int(s.fg, ==, TB_RED | TB_BOLD);

  // Color + bold
  ansi_state_reset(&s);
  ansi_parse_csi("\033[31;1m", &s);
  assert_int(s.fg, ==, TB_RED | TB_BOLD);

  // Bold off
  ansi_parse_csi("\033[22m", &s);
  assert_int(s.fg, ==, TB_RED);
}

static void test_ansi_underline(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[4m", &s);
  assert_int(s.fg & TB_UNDERLINE, ==, TB_UNDERLINE);

  // Underline + color
  ansi_state_reset(&s);
  ansi_parse_csi("\033[4;32m", &s);
  assert_int(s.fg, ==, TB_GREEN | TB_UNDERLINE);

  // Underline off
  ansi_parse_csi("\033[24m", &s);
  assert_int(s.fg, ==, TB_GREEN);
}

static void test_ansi_reverse(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[7m", &s);
  assert_int(s.fg & TB_REVERSE, ==, TB_REVERSE);

  // Reverse off
  ansi_parse_csi("\033[27m", &s);
  assert_int(s.fg & TB_REVERSE, ==, 0);
}

static void test_ansi_multi_param(void) {
  ansi_state_t s;

  // bold + red + green bg
  ansi_state_reset(&s);
  ansi_parse_csi("\033[1;31;42m", &s);
  assert_int(s.fg, ==, TB_RED | TB_BOLD);
  assert_int(s.bg, ==, TB_GREEN);

  // red, then reset, then blue
  ansi_state_reset(&s);
  ansi_parse_csi("\033[31;0;34m", &s);
  assert_int(s.fg, ==, TB_BLUE);
  assert_int(s.bg, ==, TB_DEFAULT);
}

static void test_ansi_default_fg_bg(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  s.fg = TB_RED;
  s.bg = TB_GREEN;
  ansi_parse_csi("\033[39m", &s);
  assert_int(s.fg, ==, TB_DEFAULT);
  assert_int(s.bg, ==, TB_GREEN);

  ansi_parse_csi("\033[49m", &s);
  assert_int(s.bg, ==, TB_DEFAULT);
}

static void test_ansi_extended_256_skipped(void) {
  ansi_state_t s;

  // 256-color fg: should be ignored (keep previous/use default)
  ansi_state_reset(&s);
  s.fg = TB_RED;
  ansi_parse_csi("\033[38;5;208m", &s);
  // extended codes are not representable in 16-bit, so fg should be unchanged
  // Actually, we don't change fg at all for extended codes
  assert_int(s.fg, ==, TB_RED);

  // 256-color bg
  s.bg = TB_BLUE;
  ansi_parse_csi("\033[48;5;100m", &s);
  assert_int(s.bg, ==, TB_BLUE);
}

static void test_ansi_truecolor_skipped(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  s.fg = TB_GREEN;
  ansi_parse_csi("\033[38;2;255;100;0m", &s);
  assert_int(s.fg, ==, TB_GREEN);
}

static void test_ansi_non_sgr_skipped(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  s.fg = TB_RED;
  // Cursor up (not SGR) should be skipped without affecting state
  ansi_parse_csi("\033[2A", &s);
  assert_int(s.fg, ==, TB_RED);
  assert_int(s.bg, ==, TB_DEFAULT);

  // Cursor forward
  ansi_parse_csi("\033[5C", &s);
  assert_int(s.fg, ==, TB_RED);
}

static void test_ansi_reset_preserves_extended_color(void) {
  // Extended colors set then reset should go back to default
  ansi_state_t s;

  ansi_state_reset(&s);
  ansi_parse_csi("\033[38;5;208m", &s);
  // Extended is skipped, so state should not have changed
  assert_int(s.fg, ==, TB_DEFAULT);

  ansi_parse_csi("\033[0m", &s);
  assert_int(s.fg, ==, TB_DEFAULT);
}

static void test_ansi_extended_with_bold(void) {
  ansi_state_t s;

  ansi_state_reset(&s);
  // bold + extended fg
  ansi_parse_csi("\033[1;38;5;208m", &s);
  assert_int(s.fg, ==, TB_BOLD); // extended ignored, bold stays

  // Extended bg + underline
  ansi_state_reset(&s);
  ansi_parse_csi("\033[4;48;5;100m", &s);
  assert_int(s.fg, ==, TB_UNDERLINE);
}

static void test_color_file_ext(void) {
  char *path;

  path = test_create_file("color", "archive.ZIP");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_ARCHIVE);

  path = test_create_file("color", "archive.zip");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_ARCHIVE);

  path = test_create_file("color", "image.jpg");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_IMAGE);

  path = test_create_file("color", "video.mp4");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_VIDEO);

  path = test_create_file("color", "audio.mp3");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_AUDIO);

  path = test_create_file("color", "unknown.xyz");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_NORMAL);

  path = test_create_file("color", "noext");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_NORMAL);

  test_cleanup_files("color");
}

static void test_color_file(void) {
  // directory
  assert_int(color_file(DT_DIR, NULL), ==, COLOR_FILE_DIR);

  // symlink
  assert_int(color_file(DT_LNK, NULL), ==, COLOR_FILE_LINK);

  // unknown type with NULL path -> COLOR_FILE_NORMAL
  assert_int(color_file(DT_REG, NULL), ==, COLOR_FILE_NORMAL);

  // non-executable regular file
  char *path = test_create_file("color", "color_file_test");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_NORMAL);

  // executable file
  assert_int(chmod(path, 0755), ==, 0);
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_EXEC);

  // unknown d_type with exec file -> COLOR_FILE_EXEC
  assert_int(color_file(DT_UNKNOWN, path), ==, COLOR_FILE_EXEC);

  test_cleanup_files("color");
}

static void test_color_file_disabled(void) {
  const unsigned int saved_ext = OPT_COLOR_EXT;
  const unsigned int saved_exec = OPT_COLOR_EXEC;
  OPT_COLOR_EXT = 0;
  OPT_COLOR_EXEC = 0;

  char *path = test_create_file(__func__, "test.zip");
  assert_int(color_file(DT_REG, path), ==, COLOR_FILE_NORMAL);

  assert_int(chmod(path, 0755), ==, 0);
  assert_int(color_file(DT_UNKNOWN, path), ==, COLOR_FILE_NORMAL);

  OPT_COLOR_EXT = saved_ext;
  OPT_COLOR_EXEC = saved_exec;

  test_cleanup_files(__func__);
}

static void test_utf8_cell_count(void) {
  // empty
  assert_int(utf8_cell_count("", 0), ==, 0);

  // ASCII only
  assert_int(utf8_cell_count("hello", 5), ==, 5);

  // partial (len < strlen)
  assert_int(utf8_cell_count("hello", 3), ==, 3);

  // 2-byte UTF-8: é = U+00E9 = 0xC3 0xA9
  assert_int(utf8_cell_count("\xC3\xA9", 2), ==, 1);

  // mixed: "héllo" = 5 code points, 6 bytes
  assert_int(utf8_cell_count("h\xC3\xA9llo", 6), ==, 5);
}

static void test_ansi_csi_not_a_csi(void) {
  // ESC + letter (not '[') - returns pointer past ESC
  ansi_state_t state;
  ansi_state_reset(&state);
  const char *result = ansi_parse_csi("\033Mx", &state);
  assert_int(*result, ==, 'M');
  assert_int(state.fg, ==, TB_DEFAULT);
}

static void test_ansi_csi_null_term(void) {
  // null terminator mid-parse stops at the null
  ansi_state_t state;
  ansi_state_reset(&state);
  const char *result = ansi_parse_csi("\033[31", &state);
  assert_int(*result, ==, '\0');
}

static void test_ansi_csi_empty_param(void) {
  // empty parameter (semicolon with no digit) e.g. \033[;31m -> param[0]=0 (reset), param[1]=31 (red)
  ansi_state_t state;
  ansi_state_reset(&state);
  ansi_parse_csi("\033[;31m", &state);
  assert_int(state.fg, ==, TB_RED);
  assert_int(state.bg, ==, TB_DEFAULT);
}

static void test_ansi_csi_extended_bg_truecolor(void) {
  // 48;2;r;g;b (extended bg truecolor, skipped)
  ansi_state_t state;
  ansi_state_reset(&state);
  state.bg = TB_GREEN;
  ansi_parse_csi("\033[48;2;100;200;50m", &state);
  assert_int(state.bg, ==, TB_GREEN);
}

static void test_ansi_csi_unknown_param_char(void) {
  // space between params is consumed, then 'm' processes valid params
  ansi_state_t state;
  ansi_state_reset(&state);
  ansi_parse_csi("\033[31 m", &state);
  assert_int(state.fg, ==, TB_RED);
}

static void test_ansi_skip_escape(void) {
  // not an escape: returns p unchanged
  {
    const char *s = "hello";
    ansi_state_t state;
    const char *r = ansi_skip_escape(s, s + 5, &state);
    assert(r == s);
  }

  // at end of buffer (p + 1 >= end)
  {
    const char *s = "\033";
    ansi_state_t state;
    const char *r = ansi_skip_escape(s, s + 1, &state);
    assert(r == s + 1);
  }

  // simple escape (not CSI, not OSC/DCS etc.) -> skips 2 bytes
  {
    const char *s = "\033Mx";
    ansi_state_t state;
    const char *r = ansi_skip_escape(s, s + 3, &state);
    assert(r == s + 2);
  }

  // CSI (delegates to ansi_parse_csi)
  {
    ansi_state_t state;
    ansi_state_reset(&state);
    const char *s = "\033[31mrest";
    const char *r = ansi_skip_escape(s, s + 9, &state);
    assert_int(state.fg, ==, TB_RED);
    assert_int(*r, ==, 'r');
  }

  // OSC terminated by BEL (\a)
  {
    const char *s = "\033]0;title\a";
    const char *end = s + 10;
    ansi_state_t state;
    const char *r = ansi_skip_escape(s, end, &state);
    assert_int(*r, ==, '\0');
  }

  // OSC terminated by ST (\033\\)
  {
    const char *s = "\033]0;title\033\\";
    const char *end = s + 12;
    ansi_state_t state;
    const char *r = ansi_skip_escape(s, end, &state);
    assert_int(*r, ==, '\0');
  }

  // DCS terminated by ST
  {
    const char *s = "\033Pdata\033\\";
    const char *end = s + 9;
    ansi_state_t state;
    const char *r = ansi_skip_escape(s, end, &state);
    assert_int(*r, ==, '\0');
  }
}

static void test_ansi_expand_tab(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // tab at x=0, tab_width=4 -> writes spaces at 0-3, returns 4
  {
    const int new_x = ansi_expand_tab(0, 0, 80, 4, TB_RED, TB_BLUE);
    assert_int(new_x, ==, 4);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, ' ');
    assert_int(tb_fake_get_cell(0, 0).fg, ==, TB_RED);
    assert_int(tb_fake_get_cell(0, 0).bg, ==, TB_BLUE);
    assert_int(tb_fake_get_cell(3, 0).ch, ==, ' ');
    assert_int(tb_fake_get_cell(4, 0).ch, ==, ' ');
  }

  // tab at x=2, tab_width=4 -> writes spaces at 2-3, returns 4
  {
    const int new_x = ansi_expand_tab(2, 1, 80, 4, TB_DEFAULT, TB_DEFAULT);
    assert_int(new_x, ==, 4);
    assert_int(tb_fake_get_cell(2, 1).ch, ==, ' ');
    assert_int(tb_fake_get_cell(3, 1).ch, ==, ' ');
    assert_int(tb_fake_get_cell(4, 1).ch, ==, ' ');
  }

  // tab near max_x where stop > max_x -> capped
  {
    const int new_x = ansi_expand_tab(9, 2, 10, 4, TB_DEFAULT, TB_DEFAULT);
    assert_int(new_x, ==, 10);
    assert_int(tb_fake_get_cell(9, 2).ch, ==, ' ');
    assert_int(tb_fake_get_cell(10, 2).ch, ==, ' ');
  }

  // tab at max_x (x == max_x) -> no expansion
  {
    const int new_x = ansi_expand_tab(10, 3, 10, 4, TB_DEFAULT, TB_DEFAULT);
    assert_int(new_x, ==, 10);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_basic(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = false;
    int y = 0;

    const int x = render_ansi_str("hello", 5, 0, &y, 80, false, 4, 24, &truncated, &state);
    assert_int(x, ==, 5);
    assert_int(y, ==, 0);
    assert_int(truncated, ==, false);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, 'h');
    assert_int(tb_fake_get_cell(4, 0).ch, ==, 'o');
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_with_escape(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = false;
    int y = 0;

    render_ansi_str("\033[31mred\033[0mnormal", 18, 0, &y, 80, false, 4, 24, &truncated, &state);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, 'r');
    assert_int(tb_fake_get_cell(0, 0).fg, ==, TB_RED);
    assert_int(tb_fake_get_cell(2, 0).ch, ==, 'd');
    assert_int(tb_fake_get_cell(2, 0).fg, ==, TB_RED);
    assert_int(tb_fake_get_cell(3, 0).ch, ==, 'n');
    assert_int(tb_fake_get_cell(3, 0).fg, ==, TB_DEFAULT);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_with_tab(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = false;
    int y = 0;

    render_ansi_str("ab\tcd", 5, 0, &y, 80, false, 4, 24, &truncated, &state);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, 'a');
    assert_int(tb_fake_get_cell(1, 0).ch, ==, 'b');
    assert_int(tb_fake_get_cell(2, 0).ch, ==, ' ');
    assert_int(tb_fake_get_cell(3, 0).ch, ==, ' ');
    assert_int(tb_fake_get_cell(4, 0).ch, ==, 'c');
    assert_int(tb_fake_get_cell(5, 0).ch, ==, 'd');
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_clip(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = false;
    int y = 0;

    // max_x=5, text longer than max_x, no wrap -> clips at max_x
    const int x = render_ansi_str("abcdefgh", 8, 0, &y, 5, false, 4, 24, &truncated, &state);
    assert_int(x, ==, 5);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, 'a');
    assert_int(tb_fake_get_cell(4, 0).ch, ==, 'e');
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_wrap(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = false;
    int y = 0;

    // wrap text: 15 chars, max_x=10 -> wraps to next line
    const int x = render_ansi_str("abcdefghijklmno", 15, 0, &y, 10, true, 4, 24, &truncated, &state);
    assert_int(y, ==, 1);
    assert_int(truncated, ==, false);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, 'a');
    assert_int(tb_fake_get_cell(9, 0).ch, ==, 'j');
    assert_int(tb_fake_get_cell(0, 1).ch, ==, 'k');
    assert_int(tb_fake_get_cell(4, 1).ch, ==, 'o');
    assert_int(x, ==, 5);
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_truncated(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  // text wraps past bottom_y -> sets truncated and stops
  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = false;
    int y = 0;

    const int x = render_ansi_str("abcdefghijklmnopqrstuvwxyz", 26, 0, &y, 10, true, 4, 2, &truncated, &state);
    assert_int(truncated, ==, true);
    assert_int(y, ==, 2);
    assert_int(tb_fake_get_cell(0, 0).ch, ==, 'a');
    assert_int(tb_fake_get_cell(9, 0).ch, ==, 'j');
    assert_int(tb_fake_get_cell(0, 1).ch, ==, 'k');
    assert_int(tb_fake_get_cell(9, 1).ch, ==, 't');
  }

  tb_shutdown();
  tb_fake_reset();
}

static void test_render_truncated_entry(void) {
  tb_fake_set_size(80, 24);
  tb_fake_reset();
  tb_init();

  {
    ansi_state_t state;
    ansi_state_reset(&state);
    bool truncated = true;
    int y = 0;

    const int x = render_ansi_str("abcdefghijklmno", 15, 0, &y, 10, true, 4, 24, &truncated, &state);
    assert_int(x, ==, 0);
    assert_int(y, ==, 0);
    assert_int(truncated, ==, true);
  }

  tb_shutdown();
  tb_fake_reset();
}

Test color_tests[] = {
    {"/ansi/basic_fg", test_ansi_basic_fg},
    {"/ansi/bright_fg", test_ansi_bright_fg},
    {"/ansi/basic_bg", test_ansi_basic_bg},
    {"/ansi/bright_bg", test_ansi_bright_bg},
    {"/ansi/reset", test_ansi_reset},
    {"/ansi/bold", test_ansi_bold},
    {"/ansi/underline", test_ansi_underline},
    {"/ansi/reverse", test_ansi_reverse},
    {"/ansi/multi_param", test_ansi_multi_param},
    {"/ansi/default_fg_bg", test_ansi_default_fg_bg},
    {"/ansi/extended_256_skipped", test_ansi_extended_256_skipped},
    {"/ansi/truecolor_skipped", test_ansi_truecolor_skipped},
    {"/ansi/non_sgr_skipped", test_ansi_non_sgr_skipped},
    {"/ansi/reset_preserves_extended", test_ansi_reset_preserves_extended_color},
    {"/ansi/extended_with_bold", test_ansi_extended_with_bold},
    {"/color_file_ext", test_color_file_ext},
    {"/color_file", test_color_file},
    {"/color_file_disabled", test_color_file_disabled},
    {"/utf8_cell_count", test_utf8_cell_count},
    {"/ansi/not_a_csi", test_ansi_csi_not_a_csi},
    {"/ansi/null_term", test_ansi_csi_null_term},
    {"/ansi/empty_param", test_ansi_csi_empty_param},
    {"/ansi/extended_bg_truecolor", test_ansi_csi_extended_bg_truecolor},
    {"/ansi/unknown_param_char", test_ansi_csi_unknown_param_char},
    {"/ansi/skip_escape", test_ansi_skip_escape},
    {"/ansi/expand_tab", test_ansi_expand_tab},
    {"/render/basic", test_render_basic},
    {"/render/with_escape", test_render_with_escape},
    {"/render/with_tab", test_render_with_tab},
    {"/render/clip", test_render_clip},
    {"/render/wrap", test_render_wrap},
    {"/render/truncated", test_render_truncated},
    {"/render/truncated_entry", test_render_truncated_entry},
    {NULL, NULL},
};
