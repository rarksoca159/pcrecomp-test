#include "spinwin_audio_sample_catalog.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint32_t cleanup_slot_addresses[SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT] = {
    0x008EA5ACu, 0x008EA598u, 0x00425A14u, 0x008EA5E4u,
    0x008EA5BCu, 0x008EA5C4u, 0x008EA5B0u, 0x008EA568u,
    0x008EA56Cu, 0x008EA578u, 0x008EA5D8u, 0x008EA5CCu,
    0x008EA5B4u, 0x008EA5B8u, 0x008EA564u, 0x008EA59Cu,
    0x008EA584u, 0x004259CCu, 0x004259C4u, 0x008EA5C0u,
    0x004259E8u, 0x004259F4u, 0x004259F0u, 0x00425A00u,
    0x004259FCu, 0x00425A08u, 0x00425A04u, 0x00425A0Cu,
    0x00425A10u, 0x008EA5D0u, 0x008EA5F0u, 0x008EA5E0u,
    0x004259F8u, 0x008EA594u, 0x008EA588u, 0x008EA580u,
    0x008EA5F8u, 0x008EA5F4u, 0x008EA574u, 0x008EA570u,
    0x008EA5A0u, 0x008EA5DCu, 0x008EA5D4u, 0x008EA5A4u,
    0x008EA5ECu, 0x004259B8u, 0x004259BCu, 0x004259D0u,
    0x004259D4u, 0x004259E0u, 0x004259B4u, 0x004259B0u,
    0x004259C0u, 0x008EA57Cu, 0x008EA58Cu, 0x008EA5A8u,
    0x008EA55Cu, 0x008EA5C8u, 0x004259E4u, 0x008EA5E8u,
    0x008EA590u, 0x008EA560u
};

static const SpinWinAudioSampleLoad *find_slot(uint32_t address)
{
    size_t i;
    for (i = 0; i < spinwin_audio_sample_load_count(); ++i) {
        const SpinWinAudioSampleLoad *entry = spinwin_audio_sample_load_at(i);
        if (entry->handle_slot_address == address)
            return entry;
    }
    return NULL;
}

static void test_catalog_has_62_unique_loads_and_slots(void)
{
    size_t i, j;
    assert(spinwin_audio_sample_load_count() == 62u);
    for (i = 0; i < spinwin_audio_sample_load_count(); ++i) {
        const SpinWinAudioSampleLoad *a = spinwin_audio_sample_load_at(i);
        assert(a != NULL);
        assert(a->filename != NULL && a->filename[0] != '\0');
        assert(strncmp(a->filename, "Audio/", 6U) == 0);
        assert(a->sample_index == SPINWIN_AUDIO_SAMPLE_INDEX_UNMANAGED);
        assert(a->offset == 0U);
        assert(a->length == 0U);
        assert(a->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_NORMAL ||
               a->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_LOOPING ||
               a->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_STEREO);
        for (j = i + 1U; j < spinwin_audio_sample_load_count(); ++j) {
            const SpinWinAudioSampleLoad *b = spinwin_audio_sample_load_at(j);
            assert(a->handle_slot_address != b->handle_slot_address);
            assert(strcmp(a->filename, b->filename) != 0);
        }
    }
}

static void test_every_loaded_handle_is_in_cleanup_list(void)
{
    size_t i, j;
    for (i = 0; i < spinwin_audio_sample_load_count(); ++i) {
        const SpinWinAudioSampleLoad *entry = spinwin_audio_sample_load_at(i);
        int found = 0;
        for (j = 0; j < SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT; ++j) {
            if (entry->handle_slot_address == cleanup_slot_addresses[j]) {
                found = 1;
                break;
            }
        }
        assert(found);
    }
    for (j = 0; j < SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT; ++j)
        assert(find_slot(cleanup_slot_addresses[j]) != NULL);
}

static void test_flags_match_original_distribution(void)
{
    size_t i;
    size_t normal = 0U, looping = 0U, stereo = 0U;
    for (i = 0; i < spinwin_audio_sample_load_count(); ++i) {
        uint32_t mode = spinwin_audio_sample_load_at(i)->mode_flags;
        if (mode == SPINWIN_AUDIO_SAMPLE_MODE_NORMAL)
            ++normal;
        else if (mode == SPINWIN_AUDIO_SAMPLE_MODE_LOOPING)
            ++looping;
        else if (mode == SPINWIN_AUDIO_SAMPLE_MODE_STEREO)
            ++stereo;
    }
    assert(normal == 54U);
    assert(looping == 7U);
    assert(stereo == 1U);
}

static void test_key_sample_handles_have_exact_names_and_flags(void)
{
    const SpinWinAudioSampleLoad *flip = find_slot(0x008EA5CCu);
    const SpinWinAudioSampleLoad *amb = find_slot(0x008EA5ACu);
    const SpinWinAudioSampleLoad *loop = find_slot(0x008EA5C4u);
    const SpinWinAudioSampleLoad *spin3 = find_slot(0x004259E0u);

    assert(flip != NULL && strcmp(flip->filename, "Audio/FlipCard.ogg") == 0);
    assert(flip->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_NORMAL);
    assert(amb != NULL && strcmp(amb->filename, "Audio/BackAmb1.ogg") == 0);
    assert(amb->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_LOOPING);
    assert(loop != NULL && strcmp(loop->filename, "Audio/CountLoop.ogg") == 0);
    assert(loop->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_LOOPING);
    assert(spin3 != NULL && strcmp(spin3->filename, "Audio/Spin3.ogg") == 0);
    assert(spin3->mode_flags == SPINWIN_AUDIO_SAMPLE_MODE_STEREO);
}

static void test_callsite_metadata_is_consistent(void)
{
    size_t i;
    for (i = 0; i < spinwin_audio_sample_load_count(); ++i) {
        const SpinWinAudioSampleLoad *entry = spinwin_audio_sample_load_at(i);
        assert(entry->call_address >= 0x0040111Du);
        assert(entry->call_address <= 0x0040174Fu);
        assert(entry->filename_address >= 0x0041F000u);
        assert(entry->filename_address < 0x0041F558u);
    }
    assert(spinwin_audio_sample_load_at(0)->call_address == 0x0040111Du);
    assert(spinwin_audio_sample_load_at(61)->call_address == 0x0040174Fu);
    assert(spinwin_audio_sample_load_at(0)->handle_slot_address == 0x008EA5ACu);
    assert(spinwin_audio_sample_load_at(61)->handle_slot_address == 0x008EA560u);
    assert(spinwin_audio_sample_load_at(62) == NULL);
}

int main(void)
{
    test_catalog_has_62_unique_loads_and_slots();
    test_every_loaded_handle_is_in_cleanup_list();
    test_flags_match_original_distribution();
    test_key_sample_handles_have_exact_names_and_flags();
    test_callsite_metadata_is_consistent();
    puts("spinwin_audio_sample_catalog: 5 tests passed");
    return 0;
}
