#include "spinwin_double_prize_frame_callback.h"

#include "spinwin_text_metrics.h"

#include <stddef.h>
#include <string.h>

#define SPINWIN_DOUBLE_PRIZE_PROGRESS_STEP 0.4F
#define SPINWIN_DOUBLE_PRIZE_WRAP_OFFSET UINT32_C(0x118)
#define SPINWIN_DOUBLE_PRIZE_MEASUREMENT_GLYPH_BASE INT32_C(0x57)

static float signed_dword_as_float(uint32_t bits)
{
    int32_t signed_value;

    memcpy(&signed_value, &bits, sizeof(signed_value));
    return (float)signed_value;
}

static uint32_t measure_progress_label(const SpinWinDoublePrizeFontInput *font_input)
{
    if (font_input == NULL) {
        return 0U;
    }

    return spinwin_measure_bitmap_text_width(
        font_input->text,
        font_input->glyph_records,
        font_input->glyph_count,
        SPINWIN_DOUBLE_PRIZE_MEASUREMENT_GLYPH_BASE,
        0);
}

SpinWinDoublePrizeFrameCallbackResult
spinwin_double_prize_frame_callback_step(
    SpinWinDoublePrizeFrameCallbackState *state,
    uint32_t event_code,
    uint32_t *object_field_4,
    uint32_t context_helper_result,
    uint32_t counting_helper_result,
    uint32_t text_context_8eadd0,
    const SpinWinDoublePrizeFontInput *font_input)
{
    SpinWinDoublePrizeFrameCallbackResult result;

    memset(&result, 0, sizeof(result));

    if (state == NULL) {
        result.kind = SPINWIN_DOUBLE_PRIZE_CALLBACK_INVALID_ARGUMENT;
        return result;
    }

    if (event_code == 0U) {
        if (object_field_4 == NULL) {
            result.kind = SPINWIN_DOUBLE_PRIZE_CALLBACK_INVALID_ARGUMENT;
            return result;
        }

        *object_field_4 = 0U;
        result.kind = SPINWIN_DOUBLE_PRIZE_CALLBACK_OBJECT_FIELD_CLEARED;
        return result;
    }

    if (event_code == 1U) {
        /* The original calls sub_004043A0 before the independent UI timer. */
        result.animation_result = spinwin_double_prize_animation_step(
            &state->animation,
            context_helper_result,
            counting_helper_result);

        /* sub_00402810 adds the binary's 0.4f constant every event-1 call. */
        state->progress_8ea758 += SPINWIN_DOUBLE_PRIZE_PROGRESS_STEP;

        if (text_context_8eadd0 != 0U) {
            result.requested_text_measurement = 1U;
            result.measurement_string_address = UINT32_C(0x008EA82C);
            result.measurement_font_address = UINT32_C(0x008EA600);
            result.measurement_glyph_base =
                (uint32_t)SPINWIN_DOUBLE_PRIZE_MEASUREMENT_GLYPH_BASE;
            result.measurement_extra_argument = 0U;
            result.measured_text_width = measure_progress_label(font_input);

            /* The guest adds 0x118 as a DWORD, then FILDs it as signed. */
            result.wrap_limit_bits =
                result.measured_text_width + SPINWIN_DOUBLE_PRIZE_WRAP_OFFSET;
            result.wrap_limit = signed_dword_as_float(result.wrap_limit_bits);

            if (state->progress_8ea758 > result.wrap_limit) {
                state->progress_8ea758 = 0.0F;
                result.wrapped_progress = 1U;
            }
        }

        result.kind = SPINWIN_DOUBLE_PRIZE_CALLBACK_UPDATE_TICK;
        return result;
    }

    if (event_code == 2U) {
        result.kind = SPINWIN_DOUBLE_PRIZE_CALLBACK_RENDER_PATH_UNMODELED;
        return result;
    }

    result.kind = SPINWIN_DOUBLE_PRIZE_CALLBACK_EVENT_IGNORED;
    return result;
}
