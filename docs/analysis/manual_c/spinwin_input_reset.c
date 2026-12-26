#include "spinwin_input_reset.h"

#include <stddef.h>
#include <string.h>

void spinwin_input_reset(SpinWinInputResetState *state)
{
    if (state == NULL)
        return;

    /* rep stosd with ECX=0x40 clears 0x100 bytes at 0x008ECD74. */
    memset(state->key_state_008ecd74, 0, sizeof(state->key_state_008ecd74));

    state->global_008ece7c = 0u;
    state->global_008ee678 = 0u;
    state->global_008eee90 = 0u;
    state->global_008ee67c = 0u;
    state->global_008eee94 = 0u;
    state->global_008ed554 = 0u;
    state->global_008ecea8 = 0u;
    state->global_008ecb84 = 0u;
    state->global_008eccb4 = 0u;
}
