#include <check.h>
#include <stdbool.h>
#include <string.h>

#include "api.h"

static tetris_t game;

void setup(void) { tetris_init(&game); }

void teardown(void) {}

START_TEST(test_api_init) {
  ck_assert_int_eq(game.state, START);
  ck_assert_int_eq(game.stats.score, 0);
  ck_assert_int_eq(game.stats.level, 1);
}
END_TEST

START_TEST(test_api_full_lifecycle) {
  tetris_input(&game, ENTER_BTN);
  ck_assert_int_eq(game.state, FALL);
  int x = game.cur.x;
  int y = game.cur.y;

  tetris_input(&game, MOVE_LEFT);
  ck_assert_int_eq(game.cur.x, x - 1);

  tetris_input(&game, NOSIG);
  ck_assert_int_eq(game.cur.y, y + 1);

  tetris_input(&game, PAUSE_BTN);
  ck_assert_int_eq(game.state, PAUSE);
  int paused_x = game.cur.x;
  tetris_input(&game, MOVE_RIGHT);
  ck_assert_int_eq(game.cur.x, paused_x);
  tetris_input(&game, PAUSE_BTN);
  ck_assert_int_eq(game.state, FALL);

  tetris_input(&game, HARD_DROP);
  ck_assert_int_eq(game.state, FALL);
  ck_assert(game.cur.y <= 0);

  for (int c = 0; c < TETRIS_COLS; c++) {
    game.board.grid[1][c] = 1;
  }
  game.next.type = TETROMINO_O;
  game.state = SPAWN;
  tetris_input(&game, NOSIG);
  ck_assert_int_eq(game.state, GAMEOVER);

  tetris_input(&game, ENTER_BTN);
  ck_assert_int_eq(game.state, FALL);

  ck_assert_int_eq(game.board.grid[1][1], 0);
}
END_TEST

START_TEST(test_api_exit) {
  tetris_input(&game, ENTER_BTN);
  tetris_input(&game, ESCAPE_BTN);
  ck_assert_int_eq(game.state, EXIT_STATE);
}
END_TEST

START_TEST(test_api_export) {
  uint8_t out[TETRIS_ROWS][TETRIS_COLS];
  memset(out, 0, sizeof(out));

  tetris_input(&game, ENTER_BTN);
  game.cur.y = TETRIS_ROWS - 2;
  tetris_input(&game, HARD_DROP);

  tetris_export(&game, out);

  bool board_is_empty = true;
  for (int r = 0; r < TETRIS_ROWS; r++) {
    for (int c = 0; c < TETRIS_COLS; c++) {
      if (out[r][c] != 0) {
        board_is_empty = false;
        break;
      }
    }
  }
  ck_assert_int_eq(board_is_empty, false);
}
END_TEST

Suite *tetris_api_suite(void) {
  Suite *s;
  TCase *tc_core;

  s = suite_create("tetris_api");
  tc_core = tcase_create("Core");

  tcase_add_checked_fixture(tc_core, setup, teardown);
  tcase_add_test(tc_core, test_api_init);
  tcase_add_test(tc_core, test_api_full_lifecycle);
  tcase_add_test(tc_core, test_api_exit);
  tcase_add_test(tc_core, test_api_export);

  suite_add_tcase(s, tc_core);

  return s;
}

int main(void) {
  int number_failed;
  Suite *s;
  SRunner *sr;

  s = tetris_api_suite();
  sr = srunner_create(s);

  srunner_run_all(sr, CK_NORMAL);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? 0 : 1;
}
