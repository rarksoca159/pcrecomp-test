#include "spinwin_settings_file.h"

#include <float.h>
#include <stdint.h>
#include <string.h>

#define SPINWIN_SETTINGS_FIXED_SIZE 616U

_Static_assert(sizeof(uint32_t) == 4U, "settings format requires 32-bit words");
_Static_assert(sizeof(int32_t) == 4U, "settings format requires 32-bit signed words");
_Static_assert(sizeof(float) == 4U && FLT_RADIX == 2 &&
               FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128,
               "settings format requires IEEE-754 binary32 floats");

typedef struct SettingsReader {
    const uint8_t *data;
    size_t size;
    size_t offset;
} SettingsReader;

typedef struct SettingsWriter {
    uint8_t *data;
    size_t size;
    size_t offset;
} SettingsWriter;

static uint32_t signed_to_bits(int32_t value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static int32_t bits_to_signed(uint32_t bits)
{
    int32_t value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static uint32_t float_to_bits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static float bits_to_float(uint32_t bits)
{
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static size_t bounded_name_length(const char name[SPINWIN_SETTINGS_NAME_CAPACITY])
{
    size_t length;

    for (length = 0U; length < SPINWIN_SETTINGS_NAME_CAPACITY; ++length) {
        if (name[length] == '\0') {
            return length;
        }
    }
    return SPINWIN_SETTINGS_NAME_CAPACITY;
}

static SpinWinSettingsResult read_u32(SettingsReader *reader, uint32_t *value)
{
    const uint8_t *bytes;

    if (reader->offset > reader->size || reader->size - reader->offset < 4U) {
        return SPINWIN_SETTINGS_TRUNCATED;
    }

    bytes = reader->data + reader->offset;
    *value = (uint32_t)bytes[0] |
             ((uint32_t)bytes[1] << 8U) |
             ((uint32_t)bytes[2] << 16U) |
             ((uint32_t)bytes[3] << 24U);
    reader->offset += 4U;
    return SPINWIN_SETTINGS_OK;
}

static SpinWinSettingsResult read_i32(SettingsReader *reader, int32_t *value)
{
    uint32_t bits;
    SpinWinSettingsResult result = read_u32(reader, &bits);

    if (result == SPINWIN_SETTINGS_OK) {
        *value = bits_to_signed(bits);
    }
    return result;
}

static SpinWinSettingsResult read_float(SettingsReader *reader, float *value)
{
    uint32_t bits;
    SpinWinSettingsResult result = read_u32(reader, &bits);

    if (result == SPINWIN_SETTINGS_OK) {
        *value = bits_to_float(bits);
    }
    return result;
}

static SpinWinSettingsResult read_c_string(
    SettingsReader *reader,
    char destination[SPINWIN_SETTINGS_NAME_CAPACITY])
{
    size_t length = 0U;

    while (length < SPINWIN_SETTINGS_NAME_CAPACITY) {
        uint8_t byte;

        if (reader->offset >= reader->size) {
            return SPINWIN_SETTINGS_TRUNCATED;
        }
        byte = reader->data[reader->offset++];
        destination[length] = (char)byte;
        if (byte == 0U) {
            return SPINWIN_SETTINGS_OK;
        }
        ++length;
    }

    return SPINWIN_SETTINGS_NAME_TOO_LONG;
}

static SpinWinSettingsResult write_u32(SettingsWriter *writer, uint32_t value)
{
    if (writer->offset > writer->size || writer->size - writer->offset < 4U) {
        return SPINWIN_SETTINGS_BUFFER_TOO_SMALL;
    }

    writer->data[writer->offset] = (uint8_t)(value & UINT32_C(0xFF));
    writer->data[writer->offset + 1U] =
        (uint8_t)((value >> 8U) & UINT32_C(0xFF));
    writer->data[writer->offset + 2U] =
        (uint8_t)((value >> 16U) & UINT32_C(0xFF));
    writer->data[writer->offset + 3U] =
        (uint8_t)((value >> 24U) & UINT32_C(0xFF));
    writer->offset += 4U;
    return SPINWIN_SETTINGS_OK;
}

static SpinWinSettingsResult write_i32(SettingsWriter *writer, int32_t value)
{
    return write_u32(writer, signed_to_bits(value));
}

static SpinWinSettingsResult write_float(SettingsWriter *writer, float value)
{
    return write_u32(writer, float_to_bits(value));
}

static SpinWinSettingsResult write_c_string(
    SettingsWriter *writer,
    const char name[SPINWIN_SETTINGS_NAME_CAPACITY])
{
    size_t length = bounded_name_length(name);

    if (length == SPINWIN_SETTINGS_NAME_CAPACITY) {
        return SPINWIN_SETTINGS_UNTERMINATED_NAME;
    }
    if (writer->offset > writer->size ||
        writer->size - writer->offset < length + 1U) {
        return SPINWIN_SETTINGS_BUFFER_TOO_SMALL;
    }

    memcpy(writer->data + writer->offset, name, length + 1U);
    writer->offset += length + 1U;
    return SPINWIN_SETTINGS_OK;
}

size_t spinwin_settings_encoded_size(const SpinWinSettings *settings)
{
    size_t size = SPINWIN_SETTINGS_FIXED_SIZE;
    size_t i;

    if (settings == NULL) {
        return 0U;
    }

    for (i = 0U; i < SPINWIN_SETTINGS_LEADERBOARD_COUNT; ++i) {
        size_t length = bounded_name_length(settings->leaderboard_names[i]);

        if (length == SPINWIN_SETTINGS_NAME_CAPACITY ||
            size > SIZE_MAX - length - 1U) {
            return 0U;
        }
        size += length + 1U;
    }

    return size;
}

SpinWinSettingsResult spinwin_settings_decode(
    const uint8_t *source,
    size_t source_size,
    SpinWinSettings *settings,
    size_t *bytes_consumed)
{
    SettingsReader reader;
    SpinWinSettings decoded;
    SpinWinSettingsResult result;
    size_t i;

    if (source == NULL || settings == NULL) {
        return SPINWIN_SETTINGS_INVALID_ARGUMENT;
    }

    reader.data = source;
    reader.size = source_size;
    reader.offset = 0U;
    memset(&decoded, 0, sizeof(decoded));

#define READ_FIELD(call) \
    do { \
        result = (call); \
        if (result != SPINWIN_SETTINGS_OK) return result; \
    } while (0)

    READ_FIELD(read_u32(&reader, &decoded.screen_state));
    READ_FIELD(read_u32(&reader, &decoded.selected_game_mode));
    READ_FIELD(read_i32(&reader, &decoded.ui_action_result));
    READ_FIELD(read_i32(&reader, &decoded.menu_selection_index));
    READ_FIELD(read_i32(&reader, &decoded.board_resource_index));
    READ_FIELD(read_i32(&reader, &decoded.current_score_credits));
    READ_FIELD(read_i32(&reader, &decoded.spins_remaining));
    READ_FIELD(read_u32(&reader, &decoded.fortune_spin_count));
    READ_FIELD(read_u32(&reader, &decoded.fresh_game_init_count));
    READ_FIELD(read_i32(&reader, &decoded.high_score_insert_rank));
    READ_FIELD(read_i32(&reader, &decoded.unknown_0041F5AC));
    READ_FIELD(read_u32(&reader, &decoded.wheel_advance_distance));
    READ_FIELD(read_i32(&reader, &decoded.wheel_sector_index));

    for (i = 0U; i < SPINWIN_SETTINGS_GRID_COUNT; ++i) {
        READ_FIELD(read_i32(&reader, &decoded.grid_values[i]));
    }
    for (i = 0U; i < SPINWIN_SETTINGS_MATCHING_CARD_COUNT; ++i) {
        READ_FIELD(read_i32(&reader, &decoded.matching_card_values[i]));
    }

    READ_FIELD(read_float(&reader, &decoded.sfx_master_volume));
    READ_FIELD(read_float(&reader, &decoded.ambience_volume));
    READ_FIELD(read_float(&reader, &decoded.wheel_rotation_fraction));
    READ_FIELD(read_float(&reader, &decoded.wheel_spin_progress));
    READ_FIELD(read_float(&reader, &decoded.wheel_spin_offset));

    READ_FIELD(read_u32(&reader, &decoded.double_prize_multiplier_owned));
    READ_FIELD(read_u32(&reader, &decoded.saved_game_resume_marker));
    READ_FIELD(read_u32(&reader, &decoded.fullscreen_windowed_selector));
    READ_FIELD(read_i32(&reader, &decoded.display_pixel_depth));
    for (i = 0U; i < SPINWIN_SETTINGS_POSITION_STATE_COUNT; ++i) {
        READ_FIELD(read_i32(&reader, &decoded.position_state[i]));
    }

    for (i = 0U; i < SPINWIN_SETTINGS_LEADERBOARD_COUNT; ++i) {
        READ_FIELD(read_c_string(&reader, decoded.leaderboard_names[i]));
        READ_FIELD(read_i32(&reader, &decoded.leaderboard_scores[i]));
    }
    for (i = 0U; i < SPINWIN_SETTINGS_GRID_COUNT; ++i) {
        READ_FIELD(read_i32(&reader, &decoded.companion_grid_values[i]));
    }

#undef READ_FIELD

    *settings = decoded;
    if (bytes_consumed != NULL) {
        *bytes_consumed = reader.offset;
    }
    return SPINWIN_SETTINGS_OK;
}

SpinWinSettingsResult spinwin_settings_encode(
    const SpinWinSettings *settings,
    uint8_t *destination,
    size_t destination_size,
    size_t *bytes_written)
{
    SettingsWriter writer;
    SpinWinSettingsResult result;
    size_t required_size;
    size_t i;

    if (settings == NULL || destination == NULL) {
        return SPINWIN_SETTINGS_INVALID_ARGUMENT;
    }

    required_size = spinwin_settings_encoded_size(settings);
    if (required_size == 0U) {
        return SPINWIN_SETTINGS_UNTERMINATED_NAME;
    }
    if (destination_size < required_size) {
        return SPINWIN_SETTINGS_BUFFER_TOO_SMALL;
    }

    writer.data = destination;
    writer.size = destination_size;
    writer.offset = 0U;

#define WRITE_FIELD(call) \
    do { \
        result = (call); \
        if (result != SPINWIN_SETTINGS_OK) return result; \
    } while (0)

    WRITE_FIELD(write_u32(&writer, settings->screen_state));
    WRITE_FIELD(write_u32(&writer, settings->selected_game_mode));
    WRITE_FIELD(write_i32(&writer, settings->ui_action_result));
    WRITE_FIELD(write_i32(&writer, settings->menu_selection_index));
    WRITE_FIELD(write_i32(&writer, settings->board_resource_index));
    WRITE_FIELD(write_i32(&writer, settings->current_score_credits));
    WRITE_FIELD(write_i32(&writer, settings->spins_remaining));
    WRITE_FIELD(write_u32(&writer, settings->fortune_spin_count));
    WRITE_FIELD(write_u32(&writer, settings->fresh_game_init_count));
    WRITE_FIELD(write_i32(&writer, settings->high_score_insert_rank));
    WRITE_FIELD(write_i32(&writer, settings->unknown_0041F5AC));
    WRITE_FIELD(write_u32(&writer, settings->wheel_advance_distance));
    WRITE_FIELD(write_i32(&writer, settings->wheel_sector_index));

    for (i = 0U; i < SPINWIN_SETTINGS_GRID_COUNT; ++i) {
        WRITE_FIELD(write_i32(&writer, settings->grid_values[i]));
    }
    for (i = 0U; i < SPINWIN_SETTINGS_MATCHING_CARD_COUNT; ++i) {
        WRITE_FIELD(write_i32(&writer, settings->matching_card_values[i]));
    }

    WRITE_FIELD(write_float(&writer, settings->sfx_master_volume));
    WRITE_FIELD(write_float(&writer, settings->ambience_volume));
    WRITE_FIELD(write_float(&writer, settings->wheel_rotation_fraction));
    WRITE_FIELD(write_float(&writer, settings->wheel_spin_progress));
    WRITE_FIELD(write_float(&writer, settings->wheel_spin_offset));

    WRITE_FIELD(write_u32(&writer, settings->double_prize_multiplier_owned));
    WRITE_FIELD(write_u32(&writer, settings->saved_game_resume_marker));
    WRITE_FIELD(write_u32(&writer, settings->fullscreen_windowed_selector));
    WRITE_FIELD(write_i32(&writer, settings->display_pixel_depth));
    for (i = 0U; i < SPINWIN_SETTINGS_POSITION_STATE_COUNT; ++i) {
        WRITE_FIELD(write_i32(&writer, settings->position_state[i]));
    }

    for (i = 0U; i < SPINWIN_SETTINGS_LEADERBOARD_COUNT; ++i) {
        WRITE_FIELD(write_c_string(&writer, settings->leaderboard_names[i]));
        WRITE_FIELD(write_i32(&writer, settings->leaderboard_scores[i]));
    }
    for (i = 0U; i < SPINWIN_SETTINGS_GRID_COUNT; ++i) {
        WRITE_FIELD(write_i32(&writer, settings->companion_grid_values[i]));
    }

#undef WRITE_FIELD

    if (bytes_written != NULL) {
        *bytes_written = writer.offset;
    }
    return SPINWIN_SETTINGS_OK;
}
