/* Live replacement for SpinWin.exe sub_0040EC40.
 *
 * Applies horizontal cursor displacement to the optional integer and float
 * accumulators, clamps each active accumulator, and recenters the cursor.
 */
#include "win32hle.h"

#include <stdint.h>
#include <string.h>

#define SPINWIN_CURSOR_INTEGER_TARGET UINT32_C(0x008ECEF8)
#define SPINWIN_CURSOR_FLOAT_TARGET   UINT32_C(0x008ECF38)
#define SPINWIN_CURSOR_SCREEN_WIDTH  UINT32_C(0x008ECBA8)
#define SPINWIN_CURSOR_SCREEN_HEIGHT UINT32_C(0x008ECE84)
#define SPINWIN_CURSOR_INT_SCALE     UINT32_C(0x008ECF24)
#define SPINWIN_CURSOR_INT_MIN       UINT32_C(0x008ECCBC)
#define SPINWIN_CURSOR_INT_MAX       UINT32_C(0x008ECF28)
#define SPINWIN_CURSOR_FLOAT_SCALE   UINT32_C(0x008ECF3C)
#define SPINWIN_CURSOR_FLOAT_MIN     UINT32_C(0x008ECCAC)
#define SPINWIN_CURSOR_FLOAT_MAX     UINT32_C(0x008ECCB8)

static int32_t spinwin_cursor_i32(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static float spinwin_cursor_float(uint32_t bits)
{
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

/* The original CDQ/SUB/SAR sequence divides signed coordinates by two,
 * rounding toward zero. C's signed division has the same rounding rule. */
static int32_t spinwin_cursor_half(int32_t value)
{
    return value / 2;
}

static uint32_t spinwin_cursor_call(const char *name, int nargs,
                                    const uint32_t *args)
{
    const uint32_t va = hle_resolve(name);
    return va ? hle_call_guest(va, nargs, args) : 0U;
}

void sub_0040EC40(void)
{
    const uint32_t entry_esp = g_esp;
    uint32_t _cf = 0U;
    uint32_t _flag_a = 0U, _flag_b = 0U, _flag_k = FK_NONE;
    uint32_t result = 0U;
    uint32_t point_va = 0U, scratch_mark = 0U;
    const uint32_t get_cursor = hle_resolve("GetCursorPos");
    const uint32_t set_cursor = hle_resolve("SetCursorPos");

    RECOMP_ENTER(UINT32_C(0x0040EC40));
    mach_enter();

    if (hle_vm_accessible(SPINWIN_CURSOR_INTEGER_TARGET, 4U) &&
        hle_vm_accessible(SPINWIN_CURSOR_FLOAT_TARGET, 4U) &&
        get_cursor != 0U && set_cursor != 0U) {
        const uint32_t integer_target =
            MEM32(SPINWIN_CURSOR_INTEGER_TARGET);
        const uint32_t float_target =
            MEM32(SPINWIN_CURSOR_FLOAT_TARGET);

        scratch_mark = hle_scratch_mark();
        point_va = hle_scratch(8U);
        if (point_va != 0U) {
            if (integer_target != 0U &&
                hle_vm_accessible(integer_target, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_SCREEN_WIDTH, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_SCREEN_HEIGHT, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_INT_SCALE, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_INT_MIN, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_INT_MAX, 4U)) {
                const uint32_t get_args[1] = { point_va };
                const int32_t screen_width =
                    spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_SCREEN_WIDTH));
                const int32_t screen_height =
                    spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_SCREEN_HEIGHT));
                const int32_t center_x = spinwin_cursor_half(screen_width);
                const int32_t center_y = spinwin_cursor_half(screen_height);

                MEM32(point_va) = 0U;
                MEM32(point_va + 4U) = 0U;
                (void)hle_call_guest(get_cursor, 1, get_args);

                {
                    const int32_t cursor_x =
                        spinwin_cursor_i32(MEM32(point_va));
                    const uint32_t delta_bits =
                        (uint32_t)cursor_x - (uint32_t)center_x;
                    const int32_t delta = spinwin_cursor_i32(delta_bits);
                    const int32_t sensitivity =
                        spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_INT_SCALE));
                    const uint32_t scaled_bits =
                        (uint32_t)((int64_t)delta * (int64_t)sensitivity);
                    const uint32_t next_bits =
                        MEM32(integer_target) + scaled_bits;
                    int32_t next = spinwin_cursor_i32(next_bits);
                    const int32_t minimum =
                        spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_INT_MIN));
                    const int32_t maximum =
                        spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_INT_MAX));
                    if (next < minimum) next = minimum;
                    if (next > maximum) next = maximum;
                    MEM32(integer_target) = (uint32_t)next;
                }

                {
                    const uint32_t set_args[2] = {
                        (uint32_t)center_x, (uint32_t)center_y
                    };
                    (void)hle_call_guest(set_cursor, 2, set_args);
                }
            }

            if (float_target != 0U &&
                hle_vm_accessible(float_target, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_SCREEN_WIDTH, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_SCREEN_HEIGHT, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_FLOAT_SCALE, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_FLOAT_MIN, 4U) &&
                hle_vm_accessible(SPINWIN_CURSOR_FLOAT_MAX, 4U)) {
                const uint32_t get_args[1] = { point_va };
                const int32_t screen_width =
                    spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_SCREEN_WIDTH));
                const int32_t screen_height =
                    spinwin_cursor_i32(MEM32(SPINWIN_CURSOR_SCREEN_HEIGHT));
                const int32_t center_x = spinwin_cursor_half(screen_width);
                const int32_t center_y = spinwin_cursor_half(screen_height);

                MEM32(point_va) = 0U;
                MEM32(point_va + 4U) = 0U;
                (void)hle_call_guest(get_cursor, 1, get_args);

                {
                    const int32_t cursor_x =
                        spinwin_cursor_i32(MEM32(point_va));
                    const float sensitivity = spinwin_cursor_float(
                        MEM32(SPINWIN_CURSOR_FLOAT_SCALE));
                    const float minimum = spinwin_cursor_float(
                        MEM32(SPINWIN_CURSOR_FLOAT_MIN));
                    const float maximum = spinwin_cursor_float(
                        MEM32(SPINWIN_CURSOR_FLOAT_MAX));
                    const float current = spinwin_cursor_float(
                        MEM32(float_target));
                    const double displacement =
                        (double)cursor_x - (double)center_x;
                    float next = (float)((double)current +
                                         displacement * (double)sensitivity);
                    uint32_t next_bits;
                    if (next < minimum) next = minimum;
                    if (next > maximum) next = maximum;
                    memcpy(&next_bits, &next, sizeof next_bits);
                    MEM32(float_target) = next_bits;
                }

                {
                    const uint32_t set_args[2] = {
                        (uint32_t)center_x, (uint32_t)center_y
                    };
                    result = hle_call_guest(set_cursor, 2, set_args);
                }
            }
        }
        hle_scratch_release(scratch_mark);
    }

    mach_leave();

    /* With no active float target the original second-path test leaves EAX
     * equal to that null pointer (zero). Otherwise it returns SetCursorPos. */
    g_eax = result;
    _flag_a = entry_esp - UINT32_C(16);
    _flag_b = UINT32_C(16);
    _cf = (uint32_t)(entry_esp < _flag_a);
    _flag_k = FK_ADD;
    g_esp = entry_esp + 4U;
    RECOMP_FLAGS_OUT();
}
