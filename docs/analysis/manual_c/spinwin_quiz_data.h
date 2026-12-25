#ifndef SPINWIN_QUIZ_DATA_H
#define SPINWIN_QUIZ_DATA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_QUIZ_QUESTION_COUNT 62U
#define SPINWIN_QUIZ_ANSWER_COUNT 3U
#define SPINWIN_QUIZ_SWAP_COUNT 32U

typedef struct SpinWinQuizQuestion {
    uint32_t original_address;
    const char *question;
    const char *answers[SPINWIN_QUIZ_ANSWER_COUNT];
} SpinWinQuizQuestion;

typedef enum SpinWinQuizResult {
    SPINWIN_QUIZ_OK = 0,
    SPINWIN_QUIZ_INVALID_ARGUMENT = 1,
    SPINWIN_QUIZ_OUT_OF_RANGE = 2,
    SPINWIN_QUIZ_INVALID_SWAP = 3,
    SPINWIN_QUIZ_INVALID_ANSWER_ORDER = 4
} SpinWinQuizResult;

typedef struct SpinWinQuizAnswerResolution {
    uint8_t selected_display_index;
    uint8_t selected_source_index;
    uint8_t is_correct;
    float result_phase;          /* 1.0 correct, 2.0 wrong. */
    uint32_t bonus_credit_award;  /* 2,000 correct; 0 wrong. */
} SpinWinQuizAnswerResolution;

/*
 * Resolves a clicked display position through the randomized source-slot
 * order. Source slot zero is the correct answer in the original PE records.
 */
SpinWinQuizResult spinwin_quiz_resolve_answer(
    const uint8_t display_order[SPINWIN_QUIZ_ANSWER_COUNT],
    uint32_t selected_display_index,
    SpinWinQuizAnswerResolution *resolution);

/* Returns the immutable PE-extracted question table. */
const SpinWinQuizQuestion *spinwin_quiz_questions(size_t *count);

/* Looks up one record by zero-based question index (0..61). */
const SpinWinQuizQuestion *spinwin_quiz_question(uint32_t index);

/*
 * Mirrors question-index selection from random_unit * 61.99 followed by
 * truncation toward zero. random_unit must be in [0, 1).
 */
SpinWinQuizResult spinwin_quiz_select_index(
    double random_unit,
    uint32_t *question_index);

/*
 * Mirrors the original 32 independent pair swaps over answer slots 0,1,2.
 * swap_left/right each contain 32 values in [0,2], as produced by the game's
 * random_float * 2.99 conversion. The resulting values are source answer
 * slots, in screen display order.
 */
SpinWinQuizResult spinwin_quiz_build_answer_order(
    const uint8_t swap_left[SPINWIN_QUIZ_SWAP_COUNT],
    const uint8_t swap_right[SPINWIN_QUIZ_SWAP_COUNT],
    uint8_t display_order[SPINWIN_QUIZ_ANSWER_COUNT]);

#ifdef __cplusplus
}
#endif

#endif
