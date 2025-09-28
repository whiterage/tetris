
#include <check.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "scoreboard.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static char *mktemp_dir(char *templ, size_t n) {
  if (n < 1) return NULL;
  strncpy(templ, "/tmp/tetris_home.XXXXXX", n - 1);
  templ[n - 1] = '\0';
  char *p = mkdtemp(templ);
  return p;
}

static int write_text_file(const char *path, const char *content) {
  FILE *f = fopen(path, "w");
  if (!f) return -1;
  int rc = fputs(content, f) < 0 ? -1 : 0;
  if (fflush(f) != 0) rc = -1;
  if (fclose(f) != 0) rc = -1;
  return rc;
}

START_TEST(test_default_path_ok_and_errors) {
  char home_dir[PATH_MAX];
  ck_assert_ptr_nonnull(mktemp_dir(home_dir, sizeof(home_dir)));

  const char *old_home = getenv("HOME");
  ck_assert_int_eq(0, setenv("HOME", home_dir, 1));

  char buf[PATH_MAX];
  errno = 0;
  ck_assert_int_eq(0, sc_default_path(buf, sizeof buf));

  char expected[PATH_MAX];
  snprintf(expected, sizeof expected, "%s/.tetris_scores.tsv", home_dir);
  ck_assert_str_eq(expected, buf);

  char small[8];
  errno = 0;
  ck_assert_int_eq(-1, sc_default_path(small, sizeof small));
  ck_assert_int_eq(ENAMETOOLONG, errno);

  errno = 0;
  ck_assert_int_eq(-1, sc_default_path(NULL, 10));
  ck_assert_int_eq(EINVAL, errno);

  if (old_home)
    ck_assert_int_eq(0, setenv("HOME", old_home, 1));
  else
    unsetenv("HOME");

  ck_assert_int_eq(0, rmdir(home_dir));
}
END_TEST

START_TEST(test_load_nonexistent_file_ok) {
  char tmpl[] = "/tmp/tetris_scores_noexist.XXXXXX";
  int fd = mkstemp(tmpl);
  ck_assert_msg(fd >= 0, "mkstemp failed");
  close(fd);
  unlink(tmpl);

  scoreboard_t tb;
  tb.count = 123;
  errno = 0;
  ck_assert_int_eq(0, sc_load(&tb, tmpl));
  ck_assert_int_eq(0, tb.count);
}
END_TEST

START_TEST(test_load_valid_file_parsing_and_trim) {
  char tmpl[] = "/tmp/tetris_load_valid.XXXXXX";
  int fd = mkstemp(tmpl);
  ck_assert(fd >= 0);
  close(fd);

  const char *long_name = "VeryVeryLongName_ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  char content[1024];
  snprintf(content, sizeof content,
           "Ann\t300\n"
           "InvalidNoTab\n"
           "Bob\t100\r\n"
           "%s\t50\n"
           "Neg\t-10\n"
           "Huge\t999999999999\n",
           long_name);
  ck_assert_int_eq(0, write_text_file(tmpl, content));

  scoreboard_t tb;
  ck_assert_int_eq(0, sc_load(&tb, tmpl));
  ck_assert_int_eq(3, tb.count);

  ck_assert_str_eq("Ann", tb.list[0].name);
  ck_assert_int_eq(300, tb.list[0].score);
  ck_assert_str_eq("Bob", tb.list[1].name);
  ck_assert_int_eq(100, tb.list[1].score);

  ck_assert_int_eq(50, tb.list[2].score);

  size_t want = TETRIS_NAME_MAX;
  ck_assert_int_eq((int)strlen(tb.list[2].name), (int)want);
  ck_assert(strncmp(tb.list[2].name, long_name, want) == 0);
  ck_assert(tb.list[2].name[want] == '\0');

  unlink(tmpl);
}
END_TEST

START_TEST(test_load_null_tb_error) {
  errno = 0;
  ck_assert_int_eq(-1, sc_load(NULL, "/tmp/something"));
  ck_assert_int_eq(EINVAL, errno);
}
END_TEST

START_TEST(test_submit_insert_and_sort_basic) {
  scoreboard_t tb = (scoreboard_t){0};

  ck_assert_int_eq(0, sc_submit(&tb, "Bob", 100));
  ck_assert_int_eq(0, sc_submit(&tb, "Ann", 300));
  ck_assert_int_eq(0, sc_submit(&tb, "Cat", 200));

  ck_assert_int_eq(3, tb.count);

  ck_assert_str_eq("Ann", tb.list[0].name);
  ck_assert_int_eq(300, tb.list[0].score);
  ck_assert_str_eq("Cat", tb.list[1].name);
  ck_assert_int_eq(200, tb.list[1].score);
  ck_assert_str_eq("Bob", tb.list[2].name);
  ck_assert_int_eq(100, tb.list[2].score);

  ck_assert_int_eq(0, sc_submit(&tb, "", -5));
  ck_assert_str_eq("Player", tb.list[3].name);
  ck_assert_int_eq(0, tb.list[3].score);
}
END_TEST

START_TEST(test_submit_exact_maxlen_name) {
  scoreboard_t tb = (scoreboard_t){0};

  char exact[TETRIS_NAME_MAX + 1];
  for (int i = 0; i < TETRIS_NAME_MAX; ++i) exact[i] = 'A' + (i % 26);
  exact[TETRIS_NAME_MAX] = '\0';

  ck_assert_int_eq(0, sc_submit(&tb, exact, 42));
  ck_assert_int_eq(1, tb.count);
  ck_assert_int_eq((int)strlen(tb.list[0].name), TETRIS_NAME_MAX);
  ck_assert(strncmp(tb.list[0].name, exact, TETRIS_NAME_MAX) == 0);
  ck_assert(tb.list[0].name[TETRIS_NAME_MAX] == '\0');
  ck_assert_int_eq(42, tb.list[0].score);
}
END_TEST

START_TEST(test_submit_full_capacity_behavior) {
  scoreboard_t tb = (scoreboard_t){0};

  for (int i = 0; i < TETRIS_MAX_SCORES; ++i) {
    char name[32];
    snprintf(name, sizeof name, "P%03d", i);
    ck_assert_int_eq(0, sc_submit(&tb, name, i * 10));
  }
  ck_assert_int_eq(TETRIS_MAX_SCORES, tb.count);

  int last_score = tb.list[tb.count - 1].score;

  ck_assert_int_eq(0, sc_submit(&tb, "LOW", last_score));
  ck_assert_int_eq(TETRIS_MAX_SCORES, tb.count);

  ck_assert_int_eq(0, sc_submit(&tb, "MID", last_score + 5));
  ck_assert_int_eq(TETRIS_MAX_SCORES, tb.count);

  int found = 0;
  for (int i = 0; i < tb.count; ++i) {
    if (strcmp(tb.list[i].name, "MID") == 0) {
      found = 1;
      break;
    }
  }
  ck_assert_msg(found, "'MID' entry was not inserted");
}
END_TEST

START_TEST(test_submit_errors) {
  scoreboard_t tb = (scoreboard_t){0};
  errno = 0;
  ck_assert_int_eq(-1, sc_submit(NULL, "A", 1));
  ck_assert_int_eq(EINVAL, errno);
  errno = 0;
  ck_assert_int_eq(-1, sc_submit(&tb, NULL, 1));
  ck_assert_int_eq(EINVAL, errno);
}
END_TEST

START_TEST(test_save_and_reload_roundtrip) {
  scoreboard_t tb = (scoreboard_t){0};
  ck_assert_int_eq(0, sc_submit(&tb, "Ann", 300));
  ck_assert_int_eq(0, sc_submit(&tb, "Bob", 100));
  ck_assert_int_eq(0, sc_submit(&tb, "Cat", 200));

  char tmpl[] = "/tmp/tetris_roundtrip.XXXXXX";
  int fd = mkstemp(tmpl);
  ck_assert(fd >= 0);
  close(fd);

  ck_assert_int_eq(0, sc_save(&tb, tmpl));

  scoreboard_t tb2 = (scoreboard_t){0};
  ck_assert_int_eq(0, sc_load(&tb2, tmpl));
  ck_assert_int_eq(tb.count, tb2.count);
  for (int i = 0; i < tb.count; ++i) {
    ck_assert_str_eq(tb.list[i].name, tb2.list[i].name);
    ck_assert_int_eq(tb.list[i].score, tb2.list[i].score);
  }

  unlink(tmpl);
}
END_TEST

START_TEST(test_save_errors) {
  scoreboard_t tb = (scoreboard_t){0};
  ck_assert_int_eq(0, sc_submit(&tb, "A", 1));

  errno = 0;
  ck_assert_int_eq(-1, sc_save(NULL, "/tmp/whatever"));
  ck_assert_int_eq(EINVAL, errno);

  errno = 0;
  ck_assert_int_eq(-1, sc_save(&tb, "/this/path/does/not/exist/scores.tsv"));
  ck_assert_int_ne(0, errno);
}
END_TEST

Suite *scoreboard_suite(void) {
  Suite *s = suite_create("scoreboard_core");

  TCase *tc_path = tcase_create("path");
  tcase_add_test(tc_path, test_default_path_ok_and_errors);
  suite_add_tcase(s, tc_path);

  TCase *tc_load = tcase_create("load");
  tcase_add_test(tc_load, test_load_nonexistent_file_ok);
  tcase_add_test(tc_load, test_load_valid_file_parsing_and_trim);
  tcase_add_test(tc_load, test_load_null_tb_error);
  suite_add_tcase(s, tc_load);

  TCase *tc_submit = tcase_create("submit");
  tcase_add_test(tc_submit, test_submit_insert_and_sort_basic);
  tcase_add_test(tc_submit, test_submit_exact_maxlen_name);
  tcase_add_test(tc_submit, test_submit_full_capacity_behavior);
  tcase_add_test(tc_submit, test_submit_errors);
  suite_add_tcase(s, tc_submit);

  TCase *tc_save = tcase_create("save");
  tcase_add_test(tc_save, test_save_and_reload_roundtrip);
  tcase_add_test(tc_save, test_save_errors);
  suite_add_tcase(s, tc_save);

  return s;
}

int main(void) {
  Suite *s = scoreboard_suite();
  SRunner *sr = srunner_create(s);
  srunner_run_all(sr, CK_VERBOSE);
  int failed = srunner_ntests_failed(sr);
  srunner_free(sr);
  return (failed == 0) ? 0 : 1;
}