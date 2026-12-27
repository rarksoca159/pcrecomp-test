#include <stdint.h>
#include <stdio.h>

#include "spinwin_resource_reader_entry.h"

static int failures;

static void check(const char *name, int condition)
{
    if (!condition) {
        printf("FAIL: %s\n", name);
        ++failures;
    }
}

int main(void)
{
    check("no growth with ample spare room",
          !spinwin_resource_buffer_needs_growth(0x100U, 0x100U, 0x4000U));
    check("no growth when eight-byte margin is exact",
          !spinwin_resource_buffer_needs_growth(0x3FF0U, 0U, 0x3FF8U));
    check("growth when request crosses eight-byte margin",
          spinwin_resource_buffer_needs_growth(0x3FF1U, 0U, 0x3FF8U));
    check("growth when request ends beyond margin",
          spinwin_resource_buffer_needs_growth(0x3000U, 0x1000U, 0x3FF8U));
    check("capacity grows by request plus 0x4000",
          spinwin_resource_buffer_next_capacity(0x4000U, 0x100U) == 0x8100U);
    check("capacity arithmetic wraps like 32-bit x86",
          spinwin_resource_buffer_next_capacity(0xFFFFF000U, 0x2000U) == 0x5000U);
    check("normal word order is unchanged",
          spinwin_resource_word_after_byte_order(0x1234U, 0) == 0x1234U);
    check("byte-order mode follows the x86 shift-and-add sequence",
          spinwin_resource_word_after_byte_order(0x1234U, 1) == 0x00123412U);
    check("byte-order conversion preserves the x86 high-word shift",
          spinwin_resource_word_after_byte_order(0xABCD1234U, 1) == 0xCD123412U);
    check("raw word load replaces only EAX's low word",
          spinwin_resource_raw_word_result(0x00010002U, 0xBEEFU) == 0x0001BEEFU);
    check("raw word load preserves a zero upper word",
          spinwin_resource_raw_word_result(0x00000002U, 0xBEEFU) == 0x0000BEEFU);

    check("normal dword order is unchanged",
          spinwin_resource_dword_after_byte_order(0x12345678U, 0) == 0x12345678U);
    check("format-1 dword order reverses all four bytes",
          spinwin_resource_dword_after_byte_order(0x12345678U, 1) == 0x78563412U);
    check("format-1 dword reversal handles high-bit bytes",
          spinwin_resource_dword_after_byte_order(0x80000001U, 1) == 0x01000080U);
    check("raw cursor advance wraps as a 32-bit x86 offset",
          spinwin_resource_advance_position(0xFFFFFFFEU, 4U) == 2U);
    check("string byte load replaces AL and preserves EAX upper bits",
          spinwin_resource_string_byte_result(0x12345600U, 0x7EU) == 0x1234567EU);


    check("stream word keeps full value when conversion is disabled",
          spinwin_resource_stream_word_result(0xAABB1234U, 0) == 0xAABB1234U);
    check("stream word swaps only the low two bytes in format 1",
          spinwin_resource_stream_word_result(0xAABB1234U, 1) == 0x00003412U);
    check("stream word swaps zero and high-bit bytes correctly",
          spinwin_resource_stream_word_result(0x00008001U, 1) == 0x00000180U);
    check("dword byte reversal is its own inverse",
          spinwin_resource_dword_after_byte_order(
              spinwin_resource_dword_after_byte_order(0x89ABCDEFU, 1), 1) == 0x89ABCDEFU);
    check("byte result retains upper 24 bits for zero byte",
          spinwin_resource_string_byte_result(0xFEDCBA98U, 0U) == 0xFEDCBA00U);


    check("relative skip advances one byte",
          spinwin_resource_advance_position(0x120U, 1U) == 0x121U);
    check("relative skip advances two bytes",
          spinwin_resource_advance_position(0x120U, 2U) == 0x122U);
    check("relative skip advances four bytes",
          spinwin_resource_advance_position(0x120U, 4U) == 0x124U);
    check("relative skip advances arbitrary byte counts",
          spinwin_resource_advance_position(0x120U, 0x345U) == 0x465U);
    check("relative skip wraps the raw cursor at 32 bits",
          spinwin_resource_advance_position(0xFFFFFFFEU, 3U) == 1U);


    check("cdecl adapter returns past only its return address",
          spinwin_resource_cdecl_return_stack(0x1000U) == 0x1004U);
    check("cdecl adapter leaves caller argument slots on the stack",
          spinwin_resource_cdecl_return_stack(0x2000U + 4U + 8U) == 0x2010U);
    check("cdecl return stack arithmetic wraps at 32 bits",
          spinwin_resource_cdecl_return_stack(0xFFFFFFFCU) == 0U);

    if (failures == 0) {
        puts("Spin & Win resource-reader tests: 29 passed");
        return 0;
    }
    printf("Spin & Win resource-reader tests: %d failed\n", failures);
    return 1;
}
