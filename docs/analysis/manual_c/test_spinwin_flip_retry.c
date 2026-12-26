#include "spinwin_flip_retry.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(!spinwin_flip_should_retry(UINT32_C(0)));
    assert(spinwin_flip_should_retry(SPINWIN_FLIP_WAS_STILL_DRAWING));
    assert(!spinwin_flip_should_retry(UINT32_C(0x887600D7)));
    assert(!spinwin_flip_should_retry(UINT32_C(0x80070057)));
    puts("spinwin_flip_retry: 4 tests passed");
    return 0;
}
