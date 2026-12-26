#ifndef SPINWIN_AUDIO_SAMPLE_CATALOG_H
#define SPINWIN_AUDIO_SAMPLE_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT 62u
#define SPINWIN_AUDIO_SAMPLE_LOAD_WRAPPER_ADDRESS 0x00414276u
#define SPINWIN_AUDIO_SAMPLE_LOAD_IMPORT_ADDRESS 0x0041D1F0u
#define SPINWIN_AUDIO_SAMPLE_INDEX_UNMANAGED (-2)
#define SPINWIN_AUDIO_SAMPLE_OFFSET 0u
#define SPINWIN_AUDIO_SAMPLE_LENGTH 0u

#define SPINWIN_FSOUND_LOOP_NORMAL 0x00000002u
#define SPINWIN_FSOUND_16BITS 0x00000010u
#define SPINWIN_FSOUND_MONO 0x00000020u
#define SPINWIN_FSOUND_STEREO 0x00000040u
#define SPINWIN_FSOUND_SIGNED 0x00000100u
#define SPINWIN_FSOUND_NORMAL \
    (SPINWIN_FSOUND_16BITS | SPINWIN_FSOUND_MONO | SPINWIN_FSOUND_SIGNED)
#define SPINWIN_AUDIO_SAMPLE_MODE_NORMAL SPINWIN_FSOUND_NORMAL
#define SPINWIN_AUDIO_SAMPLE_MODE_LOOPING \
    (SPINWIN_FSOUND_NORMAL | SPINWIN_FSOUND_LOOP_NORMAL)
#define SPINWIN_AUDIO_SAMPLE_MODE_STEREO \
    (SPINWIN_FSOUND_16BITS | SPINWIN_FSOUND_STEREO | SPINWIN_FSOUND_SIGNED)

typedef struct SpinWinAudioSampleLoad {
    uint32_t call_address;
    uint32_t filename_address;
    uint32_t handle_slot_address;
    const char *filename;
    int32_t sample_index;
    uint32_t mode_flags;
    uint32_t offset;
    uint32_t length;
} SpinWinAudioSampleLoad;

/* Original sub_00401080 call order; returns NULL for an out-of-range index. */
const SpinWinAudioSampleLoad *spinwin_audio_sample_load_at(size_t index);
size_t spinwin_audio_sample_load_count(void);

#ifdef __cplusplus
}
#endif

#endif
