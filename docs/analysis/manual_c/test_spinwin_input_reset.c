#include "spinwin_input_reset.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void fill_state(SpinWinInputResetState *state)
{
    memset(state, 0xA5, sizeof(*state));

    state->global_008ece7c = UINT32_C(0x11111111);
    state->global_008ee678 = UINT32_C(0x22222222);
    state->global_008eee90 = UINT32_C(0x33333333);
    state->global_008ee67c = UINT32_C(0x44444444);
    state->global_008eee94 = UINT32_C(0x55555555);
    state->global_008ed554 = UINT32_C(0x66666666);
    state->global_008ecea8 = UINT32_C(0x77777777);
    state->global_008ecb84 = UINT32_C(0x88888888);
    state->global_008eccb4 = UINT32_C(0x99999999);
}

static void assert_all_zero(const SpinWinInputResetState *state)
{
    for (unsigned i = 0; i < SPINWIN_INPUT_RESET_KEY_STATE_COUNT; ++i)
        assert(state->key_state_008ecd74[i] == 0u);

    assert(state->global_008ece7c == 0u);
    assert(state->global_008ee678 == 0u);
    assert(state->global_008eee90 == 0u);
    assert(state->global_008ee67c == 0u);
    assert(state->global_008eee94 == 0u);
    assert(state->global_008ed554 == 0u);
    assert(state->global_008ecea8 == 0u);
    assert(state->global_008ecb84 == 0u);
    assert(state->global_008eccb4 == 0u);
}

int main(void)
{
    SpinWinInputResetState state;

    fill_state(&state);
    spinwin_input_reset(&state);
    assert_all_zero(&state);

    /* The reset is idempotent, including the first and last key slots. */
    state.key_state_008ecd74[0] = 1u;
    state.key_state_008ecd74[255] = 3u;
    state.global_008ed554 = UINT32_MAX;
    spinwin_input_reset(&state);
    assert_all_zero(&state);

    /* The portable adapter tolerates a missing host state pointer. */
    spinwin_input_reset(NULL);

    return 0;
}
