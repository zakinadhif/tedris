/*
 * File: src/game.c
 * Project: Tetris Handheld STM32F411CEU6 (BlackPill) - Bare-Metal Register
 */

#include <string.h>
#include "game.h"

static uint32_t rng_next(TetrisGame_t *game) {
    uint32_t x = game->rng_state;
    if (x == 0U) {
        x = 0x6D2B79F5UL;
    }
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    game->rng_state = x;
    return x;
}

static void shuffle_bag(TetrisGame_t *game) {
    for (uint8_t i = 0U; i < TETROMINO_COUNT; i++) {
        game->bag[i] = i;
    }
    for (int i = TETROMINO_COUNT - 1; i > 0; i--) {
        uint32_t j = rng_next(game) % (uint32_t)(i + 1);
        uint8_t tmp = game->bag[i];
        game->bag[i] = game->bag[j];
        game->bag[j] = tmp;
    }
    game->bag_index = 0U;
}

static uint8_t next_from_bag(TetrisGame_t *game) {
    if (game->bag_index >= TETROMINO_COUNT) {
        shuffle_bag(game);
    }
    return game->bag[game->bag_index++];
}

/*
 * Integer equivalent of interval(L) = round(1000 * 0.8^(L - 1)) ms, min 50 ms.
 * Matches: L1=1000, L2=800, L3=640, L4=512, L5=410, L6=328, L7=262, L8=210, L9=168, L10=134.
 */
static uint32_t calc_drop_interval(uint32_t level) {
    uint32_t interval = 1000U;
    for (uint32_t i = 1U; i < level; i++) {
        interval = (interval * 4U + 2U) / 5U;
        if (interval <= 50U) {
            return 50U;
        }
    }
    return (interval < 50U) ? 50U : interval;
}

static void spawn_piece(TetrisGame_t *game, uint8_t type) {
    game->current.type = type;
    game->current.rot  = 0U;
    game->current.x    = 3;
    game->current.y    = 0;

    if (Board_CheckCollision(game->board, game->current.type, game->current.rot,
                             game->current.x, game->current.y)) {
        game->state = STATE_GAMEOVER;
        game->events |= GAME_EVT_GAMEOVER;
    }
    game->dirty = true;
}

static void lock_and_advance(TetrisGame_t *game) {
    static const uint32_t line_scores[5] = {0U, 100U, 300U, 500U, 800U};

    Board_LockPiece(game->board, &game->current);
    game->events |= GAME_EVT_LOCK;

    uint32_t cleared = Board_ClearFullLines(game->board);
    if (cleared > 0U) {
        if (cleared > 4U) {
            cleared = 4U;
        }
        if (cleared == 4U) {
            game->events |= GAME_EVT_TETRIS;
        } else {
            game->events |= GAME_EVT_LINE_CLEAR;
        }
        game->score += line_scores[cleared] * game->level;
        game->lines += cleared;
        uint32_t new_level = (game->lines / 10U) + 1U;
        if (new_level != game->level) {
            game->level = new_level;
            game->drop_interval_ms = calc_drop_interval(game->level);
            game->events |= GAME_EVT_LEVEL_UP;
        }
    }

    game->hold_used = false;
    uint8_t next = game->next_piece;
    game->next_piece = next_from_bag(game);
    spawn_piece(game, next);
}

static bool move_piece(TetrisGame_t *game, int8_t dx, int8_t dy) {
    int8_t nx = (int8_t)(game->current.x + dx);
    int8_t ny = (int8_t)(game->current.y + dy);
    if (!Board_CheckCollision(game->board, game->current.type, game->current.rot, nx, ny)) {
        game->current.x = nx;
        game->current.y = ny;
        game->dirty = true;
        return true;
    }
    return false;
}

static void rotate_piece_cw(TetrisGame_t *game) {
    /* Horizontal wall kick sequence: 0, -1, +1, -2, +2 */
    static const int8_t kicks[5] = {0, -1, 1, -2, 2};
    uint8_t next_rot = (uint8_t)((game->current.rot + 1U) & 0x03U);

    for (int i = 0; i < 5; i++) {
        int8_t test_x = (int8_t)(game->current.x + kicks[i]);
        if (!Board_CheckCollision(game->board, game->current.type, next_rot,
                                  test_x, game->current.y)) {
            game->current.rot = next_rot;
            game->current.x   = test_x;
            game->dirty = true;
            game->events |= GAME_EVT_ROTATE;
            return;
        }
    }
}

static void hard_drop(TetrisGame_t *game) {
    while (move_piece(game, 0, 1)) {
        /* Drop until collision */
    }
    game->events |= GAME_EVT_HARD_DROP;
    lock_and_advance(game);
}

static void hold_current_piece(TetrisGame_t *game) {
    if (game->hold_used) {
        return;
    }
    game->hold_used = true;
    game->events |= GAME_EVT_HOLD;

    if (game->hold_piece < 0) {
        game->hold_piece = (int8_t)game->current.type;
        uint8_t next = game->next_piece;
        game->next_piece = next_from_bag(game);
        spawn_piece(game, next);
    } else {
        uint8_t swapped = (uint8_t)game->hold_piece;
        game->hold_piece = (int8_t)game->current.type;
        spawn_piece(game, swapped);
    }
}

void Tetris_Init(TetrisGame_t *game, uint32_t seed) {
    memset(game, 0, sizeof(*game));
    game->rng_state = (seed == 0U) ? 0x6D2B79F5UL : seed;
    game->state = STATE_MENU;
    game->hold_piece = -1;
    game->level = 1U;
    game->drop_interval_ms = calc_drop_interval(1U);
    game->bag_index = TETROMINO_COUNT;
    game->dirty = true;
}

void Tetris_Reseed(TetrisGame_t *game, uint32_t seed) {
    game->rng_state = (seed == 0U) ? 0x6D2B79F5UL : seed;
}

void Tetris_Reset(TetrisGame_t *game) {
    Board_Clear(game->board);
    game->score = 0U;
    game->lines = 0U;
    game->level = 1U;
    game->drop_interval_ms = calc_drop_interval(1U);
    game->hold_piece = -1;
    game->hold_used = false;
    shuffle_bag(game);

    uint8_t first = next_from_bag(game);
    game->next_piece = next_from_bag(game);
    game->state = STATE_PLAYING;
    game->events |= GAME_EVT_START;
    spawn_piece(game, first);
}

void Tetris_HandleInput(TetrisGame_t *game, GameInput_t input) {
    if (input == INPUT_NONE) {
        return;
    }

    switch (game->state) {
        case STATE_MENU:
            /* Accept either START (PB2) or SELECT (PB7) to enter game */
            if (input == INPUT_START || input == INPUT_SELECT) {
                Tetris_Reset(game);
            }
            break;

        case STATE_PLAYING:
            switch (input) {
                case INPUT_LEFT:
                    if (move_piece(game, -1, 0)) {
                        game->events |= GAME_EVT_MOVE;
                    }
                    break;
                case INPUT_RIGHT:
                    if (move_piece(game, 1, 0)) {
                        game->events |= GAME_EVT_MOVE;
                    }
                    break;
                case INPUT_DOWN:   Tetris_GravityTick(game);   break;
                case INPUT_UP:     hard_drop(game);            break;
                case INPUT_A:      rotate_piece_cw(game);      break;
                case INPUT_B:      hold_current_piece(game);   break;
                case INPUT_START:
                    game->state = STATE_PAUSE;
                    game->dirty = true;
                    game->events |= GAME_EVT_LOCK;
                    break;
                case INPUT_SELECT:
                    Tetris_Reset(game);
                    break;
                default:
                    break;
            }
            break;

        case STATE_PAUSE:
            if (input == INPUT_START) {
                game->state = STATE_PLAYING;
                game->dirty = true;
                game->events |= GAME_EVT_ROTATE;
            } else if (input == INPUT_SELECT) {
                Tetris_Reset(game);
            }
            break;

        case STATE_GAMEOVER:
            if (input == INPUT_SELECT) {
                Tetris_Reset(game);
            } else if (input == INPUT_START || input == INPUT_B) {
                game->state = STATE_MENU;
                game->dirty = true;
            }
            break;
    }
}

void Tetris_GravityTick(TetrisGame_t *game) {
    if (game->state != STATE_PLAYING) {
        return;
    }
    if (!move_piece(game, 0, 1)) {
        lock_and_advance(game);
    }
}

int8_t Tetris_GetGhostY(const TetrisGame_t *game) {
    return Board_GetGhostY(game->board, &game->current);
}
