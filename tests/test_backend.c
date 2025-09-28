
#include <check.h>
#include <string.h>

#include "tetris_backend.h"
#include "tetris_types.h"

static board_t board;
static game_stats_t stats;
static tetromino_t current, next;

void setup(void) {
  memset(&board, 0, sizeof(board));
  memset(&stats, 0, sizeof(stats));
  memset(&current, 0, sizeof(current));
  memset(&next, 0, sizeof(next));
}

void teardown(void) {}

START_TEST(test_bg_init) {
  bg_init(&board, &stats, &current, &next);
  ck_assert_int_eq(stats.level, 1);
  ck_assert_int_eq(stats.score, 0);
  ck_assert(next.type >= TETROMINO_I && next.type <= TETROMINO_L);
  ck_assert(current.type == next.type);
}
END_TEST

START_TEST(test_bg_collides) {
  current.type = TETROMINO_I;
  current.rotation = ROTATE_0;
  current.x = 4;
  current.y = 18;

  ck_assert_int_eq(bg_collides(&board, &current, 0, 0), false);

  ck_assert_int_eq(bg_collides(&board, &current, 0, 1), true);

  current.x = -1;
  ck_assert_int_eq(bg_collides(&board, &current, 0, 0), true);
  current.x = TETRIS_COLS - 3;
  ck_assert_int_eq(bg_collides(&board, &current, 0, 0), true);
  current.x = 4;

  board.grid[19][5] = 1;
  ck_assert_int_eq(bg_collides(&board, &current, 0, 0), true);
}
END_TEST

START_TEST(test_bg_try_move) {
  current.type = TETROMINO_O;
  current.x = 4;
  current.y = 0;

  ck_assert_int_eq(bg_try_move(&board, &current, 1, 0), true);
  ck_assert_int_eq(current.x, 5);

  ck_assert_int_eq(bg_try_move(&board, &current, -2, 0), true);
  ck_assert_int_eq(current.x, 3);

  ck_assert_int_eq(bg_try_move(&board, &current, 0, 1), true);
  ck_assert_int_eq(current.y, 1);

  current.x = 0;
  ck_assert_int_eq(bg_try_move(&board, &current, -1, 0), true);
  ck_assert_int_eq(current.x, -1);

  ck_assert_int_eq(bg_try_move(&board, &current, -1, 0), false);
  ck_assert_int_eq(current.x, -1);
}
END_TEST

START_TEST(test_bg_try_rotate) {
  current.type = TETROMINO_I;
  current.x = 4;
  current.y = 10;

  ck_assert_int_eq(bg_try_rotate(&board, &current, 1), true);
  ck_assert_int_eq(current.rotation, ROTATE_90);

  current.x = 0;
  current.rotation = ROTATE_90;
  ck_assert_int_eq(bg_try_rotate(&board, &current, 1), true);
  ck_assert_int_eq(current.rotation, ROTATE_180);
  ck_assert_int_eq(current.x, 0);

  for (int r = 0; r < TETRIS_ROWS; ++r) {
    board.grid[r][5] = 1;
    board.grid[r][6] = 1;
  }
  current.type = TETROMINO_J;
  current.rotation = ROTATE_0;
  current.x = 4;
  current.y = 10;
  ck_assert_int_eq(bg_try_rotate(&board, &current, 1), false);
  ck_assert_int_eq(current.rotation, ROTATE_0);
  ck_assert_int_eq(current.x, 4);
}
END_TEST

START_TEST(test_bg_tick) {
  current.type = TETROMINO_O;
  current.x = 4;
  current.y = 0;

  ck_assert_int_eq(bg_tick(&board, &current, &stats), true);
  ck_assert_int_eq(current.y, 1);

  current.y = TETRIS_ROWS - 2;
  ck_assert_int_eq(bg_tick(&board, &current, &stats), false);
  ck_assert_int_ne(board.grid[TETRIS_ROWS - 1][5], 0);
}
END_TEST

START_TEST(test_bg_clear_lines_and_scoring) {
  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[19][c] = 1;
  ck_assert_int_eq(bg_clear_full_lines(&board, &stats), 1);
  ck_assert_int_eq(stats.score, 100);
  memset(&board, 0, sizeof(board));
  stats.score = 0;

  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[19][c] = 1;
  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[18][c] = 1;
  ck_assert_int_eq(bg_clear_full_lines(&board, &stats), 2);
  ck_assert_int_eq(stats.score, 300);
  memset(&board, 0, sizeof(board));
  stats.score = 0;

  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[19][c] = 1;
  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[18][c] = 1;
  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[17][c] = 1;
  ck_assert_int_eq(bg_clear_full_lines(&board, &stats), 3);
  ck_assert_int_eq(stats.score, 700);
  memset(&board, 0, sizeof(board));
  stats.score = 0;

  for (int r = 16; r < 20; ++r) {
    for (int c = 0; c < TETRIS_COLS; ++c) board.grid[r][c] = 1;
  }
  ck_assert_int_eq(bg_clear_full_lines(&board, &stats), 4);
  ck_assert_int_eq(stats.score, 1500);

  stats.score = 590;
  stats.level = 1;
  for (int c = 0; c < TETRIS_COLS; ++c) board.grid[19][c] = 1;
  bg_clear_full_lines(&board, &stats);
  ck_assert_int_eq(stats.score, 690);
  ck_assert_int_eq(stats.level, 2);
}
END_TEST

START_TEST(test_bg_spawn) {
  next.type = TETROMINO_I;
  ck_assert_int_eq(bg_spawn(&board, &current, &next), 0);
  ck_assert_int_eq(current.type, TETROMINO_I);
  ck_assert_int_eq(current.x, 3);
  ck_assert_int_eq(current.y, -1);

  board.grid[1][4] = 1;
  next.type = TETROMINO_O;
  ck_assert_int_eq(bg_spawn(&board, &current, &next), 1);
}
END_TEST

START_TEST(test_bg_hard_drop) {
  current.type = TETROMINO_I;
  current.x = 4;
  current.y = 0;

  bg_hard_drop(&board, &current, &stats);
  ck_assert_int_eq(current.y, 18);
  ck_assert_int_eq(stats.score, 18);
  ck_assert_int_ne(board.grid[19][4], 0);
}
END_TEST

START_TEST(test_bg_apply_input) {
  current.type = TETROMINO_T;
  current.x = 4;
  current.y = 5;
  current.rotation = ROTATE_0;

  bg_apply_input(&board, &current, MOVE_LEFT);
  ck_assert_int_eq(current.x, 3);

  bg_apply_input(&board, &current, MOVE_RIGHT);
  ck_assert_int_eq(current.x, 4);

  bg_apply_input(&board, &current, MOVE_DOWN);
  ck_assert_int_eq(current.y, 6);

  bg_apply_input(&board, &current, ROTATE);
  ck_assert_int_eq(current.rotation, ROTATE_90);

  bool changed = bg_apply_input(&board, &current, NOSIG);
  ck_assert_int_eq(changed, false);
}
END_TEST

Suite *backend_suite(void) {
  Suite *s;
  TCase *tc_core;

  s = suite_create("TetrisBackend");
  tc_core = tcase_create("Core");

  tcase_add_checked_fixture(tc_core, setup, teardown);
  tcase_add_test(tc_core, test_bg_init);
  tcase_add_test(tc_core, test_bg_collides);
  tcase_add_test(tc_core, test_bg_try_move);
  tcase_add_test(tc_core, test_bg_try_rotate);
  tcase_add_test(tc_core, test_bg_tick);
  tcase_add_test(tc_core, test_bg_clear_lines_and_scoring);
  tcase_add_test(tc_core, test_bg_spawn);
  tcase_add_test(tc_core, test_bg_hard_drop);
  tcase_add_test(tc_core, test_bg_apply_input);

  suite_add_tcase(s, tc_core);

  return s;
}

int main(void) {
  int number_failed;
  Suite *s;
  SRunner *sr;

  s = backend_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_NORMAL);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? 0 : 1;
}
