#ifndef SPINWIN_SETTINGS_FILE_H
#define SPINWIN_SETTINGS_FILE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_SETTINGS_LEADERBOARD_COUNT 50U
#define SPINWIN_SETTINGS_NAME_CAPACITY 12U
#define SPINWIN_SETTINGS_GRID_COUNT 25U
#define SPINWIN_SETTINGS_MATCHING_CARD_COUNT 16U
#define SPINWIN_SETTINGS_POSITION_STATE_COUNT 16U

/*
 * Readable host-side view of settings.bin in the original serialization
 * order. This is not a packed guest-memory overlay. Fields with unknown_
 * names retain their address identity until their meaning is proven.
 */
typedef struct SpinWinSettings {
    uint32_t screen_state;                 /* 0x008EAC50 */
    uint32_t selected_game_mode;           /* 0x008EA718 */
    int32_t ui_action_result;              /* 0x0041F5A0 */
    int32_t menu_selection_index;           /* 0x008EAF50 */
    int32_t board_resource_index;           /* 0x008EAD1C */
    int32_t current_score_credits;          /* 0x008EAC4C */
    int32_t spins_remaining;                /* 0x0041F5A4 */
    uint32_t fortune_spin_count;            /* 0x008EAD34 */
    uint32_t fresh_game_init_count;              /* 0x008EAD40 */
    int32_t high_score_insert_rank;         /* 0x0041F5A8 */
    int32_t unknown_0041F5AC;               /* 0x0041F5AC */
    uint32_t wheel_advance_distance;        /* 0x008EA740 */
    int32_t wheel_sector_index;             /* 0x0041F5B0 */

    int32_t grid_values[SPINWIN_SETTINGS_GRID_COUNT]; /* 0x008EA7C4..824 */
    int32_t matching_card_values[SPINWIN_SETTINGS_MATCHING_CARD_COUNT];
                                                    /* 0x008EA75C..798 */

    float sfx_master_volume;                /* 0x0041F5B4 */
    float ambience_volume;                  /* 0x0041F5B8 */
    float wheel_rotation_fraction;          /* 0x008EAF58 */
    float wheel_spin_progress;              /* 0x0041F5BC */
    float wheel_spin_offset;                /* 0x008EACE8 */

    uint32_t double_prize_multiplier_owned;               /* raw DWORD */
    uint32_t saved_game_resume_marker;       /* 0x008EAD10, raw DWORD */
    uint32_t fullscreen_windowed_selector;   /* 0x008ED55C, raw DWORD */
    int32_t display_pixel_depth;              /* 0x008ECCB0 */
    int32_t position_state[SPINWIN_SETTINGS_POSITION_STATE_COUNT];
                                                    /* 0x008EAF08..F44 */

    char leaderboard_names[SPINWIN_SETTINGS_LEADERBOARD_COUNT]
                          [SPINWIN_SETTINGS_NAME_CAPACITY];
    int32_t leaderboard_scores[SPINWIN_SETTINGS_LEADERBOARD_COUNT];
    int32_t companion_grid_values[SPINWIN_SETTINGS_GRID_COUNT];
                                                    /* 0x008EAE14..E74 */
} SpinWinSettings;

typedef enum SpinWinSettingsResult {
    SPINWIN_SETTINGS_OK = 0,
    SPINWIN_SETTINGS_INVALID_ARGUMENT = 1,
    SPINWIN_SETTINGS_BUFFER_TOO_SMALL = 2,
    SPINWIN_SETTINGS_TRUNCATED = 3,
    SPINWIN_SETTINGS_NAME_TOO_LONG = 4,
    SPINWIN_SETTINGS_UNTERMINATED_NAME = 5
} SpinWinSettingsResult;

/* 616 fixed bytes plus 50 NUL-terminated strings. Zero means invalid names. */
size_t spinwin_settings_encoded_size(const SpinWinSettings *settings);

/* Decodes the original little-endian, headerless settings.bin field order. */
SpinWinSettingsResult spinwin_settings_decode(
    const uint8_t *source,
    size_t source_size,
    SpinWinSettings *settings,
    size_t *bytes_consumed);

/* Encodes that same field order. Names must fit within their 12-byte slots. */
SpinWinSettingsResult spinwin_settings_encode(
    const SpinWinSettings *settings,
    uint8_t *destination,
    size_t destination_size,
    size_t *bytes_written);

#ifdef __cplusplus
}
#endif

#endif
