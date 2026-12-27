#ifndef SPINWIN_RESOURCE_READER_ENTRY_H
#define SPINWIN_RESOURCE_READER_ENTRY_H

#include <stdint.h>

/* Pure helpers that preserve the arithmetic used by SpinWin.exe. */
int spinwin_resource_buffer_needs_growth(
    uint32_t read_offset, uint32_t requested_bytes, uint32_t capacity);
uint32_t spinwin_resource_buffer_next_capacity(
    uint32_t capacity, uint32_t requested_bytes);
uint32_t spinwin_resource_word_after_byte_order(
    uint32_t value, int swap_bytes);
uint32_t spinwin_resource_raw_word_result(
    uint32_t position_after_read, uint16_t word);

uint32_t spinwin_resource_dword_after_byte_order(
    uint32_t value, int reverse_bytes);
uint32_t spinwin_resource_advance_position(
    uint32_t position, uint32_t byte_count);
uint32_t spinwin_resource_string_byte_result(
    uint32_t eax_before, uint8_t byte);

uint32_t spinwin_resource_stream_word_result(
    uint32_t value, int swap_bytes);

uint32_t spinwin_resource_cdecl_return_stack(uint32_t entry_esp);

#endif
