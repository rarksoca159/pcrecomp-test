#ifndef SPINWIN_UI_CONSTRUCTOR_CATALOG_H
#define SPINWIN_UI_CONSTRUCTOR_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPINWIN_UI_CONSTRUCTOR_MAX_VTABLE_METHODS 2U

typedef enum SpinWinUiConstructorFamily {
    SPINWIN_UI_CONSTRUCTOR_INVALID = 0,
    SPINWIN_UI_CONSTRUCTOR_POPUP_INFO_GLYPH_46,
    SPINWIN_UI_CONSTRUCTOR_POPUP_NOTICE_GLYPH_51,
    SPINWIN_UI_CONSTRUCTOR_POPUP_TITLE_ROWS_GLYPH_47,
    SPINWIN_UI_CONSTRUCTOR_STATIC_8EC418,
    SPINWIN_UI_CONSTRUCTOR_STATIC_8EC498,
    SPINWIN_UI_CONSTRUCTOR_STATIC_8EC1D0,
    SPINWIN_UI_CONSTRUCTOR_DEFAULT_BASE,
    SPINWIN_UI_CONSTRUCTOR_ROOT_8EEEA0
} SpinWinUiConstructorFamily;

enum {
    SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE = 1U << 0,
    SPINWIN_UI_CONSTRUCTOR_FLAG_REGISTERED_BY_OPENER = 1U << 1,
    SPINWIN_UI_CONSTRUCTOR_FLAG_FULL_CLIENT_RECT = 1U << 2,
    SPINWIN_UI_CONSTRUCTOR_FLAG_HAS_SECONDARY_INIT = 1U << 3
};

typedef struct SpinWinUiConstructorInfo {
    SpinWinUiConstructorFamily family;
    uint32_t constructor_wrapper_address;
    uint32_t constructor_body_address;
    uint32_t static_object_address;
    uint32_t vtable_address;
    uint32_t vtable_method_addresses[SPINWIN_UI_CONSTRUCTOR_MAX_VTABLE_METHODS];
    uint8_t vtable_method_count;

    uint32_t registration_opener_address;
    uint32_t occupied_slot_global_address;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    uint32_t transition_progress_offset;

    uint32_t secondary_initializer_address;
    uint32_t secondary_initializer_offset;
    uint32_t secondary_zeroed_field_offset;
    uint32_t flags;
} SpinWinUiConstructorInfo;

/*
 * Read-only catalog of constructor call sites found in SpinWin.exe.
 * "Wrapper" identifies the static-this/SEH wrapper when one is present.
 * "Body" is the function that calls sub_0040B480 and writes the specific
 * vtable pointer. For the shared base family, the base initializer itself
 * is the body and there is no separate wrapper.
 *
 * The vtable method addresses are the DWORDs stored at the vtable address.
 * A two-entry vtable is recorded as-is; the catalog does not assume every
 * entry is called by the generic frame manager.
 *
 * Popup rectangle and progress offsets are included only where the opener
 * and callback paths were directly observed. Other object semantics remain
 * unnamed rather than inferred.
 */
const SpinWinUiConstructorInfo *spinwin_ui_constructor_catalog_at(size_t index);
const SpinWinUiConstructorInfo *spinwin_ui_constructor_catalog_find(
    SpinWinUiConstructorFamily family);
size_t spinwin_ui_constructor_catalog_count(void);

#ifdef __cplusplus
}
#endif

#endif
