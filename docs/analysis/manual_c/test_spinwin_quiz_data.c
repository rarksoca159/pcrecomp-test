#include "spinwin_quiz_data.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int is_permutation(const uint8_t order[SPINWIN_QUIZ_ANSWER_COUNT])
{
    uint8_t seen = 0U;
    uint32_t i;

    for (i = 0U; i < SPINWIN_QUIZ_ANSWER_COUNT; ++i) {
        if (order[i] >= SPINWIN_QUIZ_ANSWER_COUNT ||
            (seen & (uint8_t)(1U << order[i])) != 0U) {
            return 0;
        }
        seen = (uint8_t)(seen | (uint8_t)(1U << order[i]));
    }
    return seen == 7U;
}

static int test_question_table(void)
{
    size_t count = 0U;
    size_t i;
    const SpinWinQuizQuestion *questions = spinwin_quiz_questions(&count);

    CHECK(questions != NULL);
    CHECK(count == 62U);

    for (i = 0U; i < count; ++i) {
        CHECK(questions[i].original_address ==
              UINT32_C(0x0041F7F4) + (uint32_t)i * UINT32_C(0x100));
        CHECK(questions[i].question != NULL);
        CHECK(strlen(questions[i].question) != 0U);
        CHECK(questions[i].answers[0] != NULL);
        CHECK(questions[i].answers[1] != NULL);
        CHECK(questions[i].answers[2] != NULL);
        CHECK(strlen(questions[i].answers[0]) < 64U);
        CHECK(strlen(questions[i].answers[1]) < 64U);
        CHECK(strlen(questions[i].answers[2]) < 64U);
    }

    CHECK(strcmp(questions[0].question,
                 "Which planet in our solar system is the hottest?") == 0);
    CHECK(strcmp(questions[0].answers[0], "Venus") == 0);
    CHECK(strcmp(questions[38].question,
                 "Where were hieroglyphs used?") == 0);
    CHECK(strcmp(questions[38].answers[2], "") == 0);
    CHECK(strcmp(questions[61].question,
                 "Bile is secreted by the...") == 0);
    CHECK(strcmp(questions[61].answers[0], "Liver") == 0);
    CHECK(spinwin_quiz_question(61U) == &questions[61]);
    CHECK(spinwin_quiz_question(62U) == NULL);
    return 0;
}

static int test_question_selection(void)
{
    uint32_t index = UINT32_MAX;

    CHECK(spinwin_quiz_select_index(0.0, &index) == SPINWIN_QUIZ_OK);
    CHECK(index == 0U);
    CHECK(spinwin_quiz_select_index(0.5, &index) == SPINWIN_QUIZ_OK);
    CHECK(index == 30U);
    CHECK(spinwin_quiz_select_index(0.999999, &index) == SPINWIN_QUIZ_OK);
    CHECK(index == 61U);
    CHECK(spinwin_quiz_select_index(1.0, &index) ==
          SPINWIN_QUIZ_OUT_OF_RANGE);
    CHECK(spinwin_quiz_select_index(-0.1, &index) ==
          SPINWIN_QUIZ_OUT_OF_RANGE);
    CHECK(spinwin_quiz_select_index(0.5, NULL) ==
          SPINWIN_QUIZ_INVALID_ARGUMENT);
    return 0;
}

static int test_original_32_swap_order(void)
{
    uint8_t left[SPINWIN_QUIZ_SWAP_COUNT];
    uint8_t right[SPINWIN_QUIZ_SWAP_COUNT];
    uint8_t order[SPINWIN_QUIZ_ANSWER_COUNT];
    uint8_t expected[SPINWIN_QUIZ_ANSWER_COUNT] = {0U, 1U, 2U};
    uint32_t i;

    for (i = 0U; i < SPINWIN_QUIZ_SWAP_COUNT; ++i) {
        left[i] = (uint8_t)(i % 3U);
        right[i] = (uint8_t)((i + 1U) % 3U);
        {
            uint8_t temporary = expected[left[i]];
            expected[left[i]] = expected[right[i]];
            expected[right[i]] = temporary;
        }
    }

    CHECK(spinwin_quiz_build_answer_order(left, right, order) ==
          SPINWIN_QUIZ_OK);
    CHECK(memcmp(order, expected, sizeof(order)) == 0);
    CHECK(is_permutation(order));

    left[10] = 3U;
    CHECK(spinwin_quiz_build_answer_order(left, right, order) ==
          SPINWIN_QUIZ_INVALID_SWAP);
    CHECK(spinwin_quiz_build_answer_order(NULL, right, order) ==
          SPINWIN_QUIZ_INVALID_ARGUMENT);
    return 0;
}

static int test_clicked_answer_for_all_permutations(void)
{
    static const uint8_t permutations[6][SPINWIN_QUIZ_ANSWER_COUNT] = {
        {0U, 1U, 2U},
        {0U, 2U, 1U},
        {1U, 0U, 2U},
        {1U, 2U, 0U},
        {2U, 0U, 1U},
        {2U, 1U, 0U}
    };
    uint32_t permutation_index;
    uint32_t display_index;

    for (permutation_index = 0U; permutation_index < 6U;
         ++permutation_index) {
        for (display_index = 0U; display_index < 3U; ++display_index) {
            SpinWinQuizAnswerResolution resolution;

            CHECK(spinwin_quiz_resolve_answer(
                      permutations[permutation_index], display_index,
                      &resolution) == SPINWIN_QUIZ_OK);
            CHECK(resolution.selected_display_index == display_index);
            CHECK(resolution.selected_source_index ==
                  permutations[permutation_index][display_index]);

            if (permutations[permutation_index][display_index] == 0U) {
                CHECK(resolution.is_correct == 1U);
                CHECK(resolution.result_phase == 1.0F);
                CHECK(resolution.bonus_credit_award == 2000U);
            } else {
                CHECK(resolution.is_correct == 0U);
                CHECK(resolution.result_phase == 2.0F);
                CHECK(resolution.bonus_credit_award == 0U);
            }
        }
    }
    return 0;
}

static int test_invalid_answer_resolution_inputs(void)
{
    static const uint8_t valid_order[SPINWIN_QUIZ_ANSWER_COUNT] = {
        2U, 0U, 1U
    };
    static const uint8_t invalid_order[SPINWIN_QUIZ_ANSWER_COUNT] = {
        0U, 0U, 2U
    };
    SpinWinQuizAnswerResolution resolution;
    SpinWinQuizAnswerResolution before;

    memset(&resolution, 0xA5, sizeof(resolution));
    before = resolution;

    CHECK(spinwin_quiz_resolve_answer(
              NULL, 0U, &resolution) == SPINWIN_QUIZ_INVALID_ARGUMENT);
    CHECK(spinwin_quiz_resolve_answer(
              valid_order, 0U, NULL) == SPINWIN_QUIZ_INVALID_ARGUMENT);
    CHECK(spinwin_quiz_resolve_answer(
              valid_order, 3U, &resolution) == SPINWIN_QUIZ_OUT_OF_RANGE);
    CHECK(spinwin_quiz_resolve_answer(
              invalid_order, 0U, &resolution) ==
          SPINWIN_QUIZ_INVALID_ANSWER_ORDER);
    CHECK(memcmp(&resolution, &before, sizeof(resolution)) == 0);
    return 0;
}

int main(void)
{
    CHECK(test_question_table() == 0);
    CHECK(test_question_selection() == 0);
    CHECK(test_original_32_swap_order() == 0);
    CHECK(test_clicked_answer_for_all_permutations() == 0);
    CHECK(test_invalid_answer_resolution_inputs() == 0);
    puts("SpinWin quiz-data tests: PASS");
    return 0;
}
