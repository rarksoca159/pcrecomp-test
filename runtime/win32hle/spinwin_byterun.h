#ifndef SPINWIN_BYTERUN_H
#define SPINWIN_BYTERUN_H

#include <stddef.h>
#include <stdint.h>

typedef int (*SpinWinByteRunReadByte)(void *context,
                                      size_t offset,
                                      uint8_t *value);

/*
 * Decode the PE's ByteRun packet stream until output_size bytes have been
 * produced. The PE consumes a complete final packet, even when that packet
 * extends beyond the requested output end; destination_capacity must include
 * room for that possible 128-byte tail.
 *
 * Returns nonzero on success. source_consumed receives the exact number of
 * compressed bytes consumed, including bytes in a final overshooting packet.
 */
int spinwin_byterun_decode(uint8_t *destination,
                           size_t destination_capacity,
                           size_t output_size,
                           SpinWinByteRunReadByte read_source,
                           void *read_context,
                           size_t *source_consumed);

#endif
