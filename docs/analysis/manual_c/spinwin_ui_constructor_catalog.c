#include "spinwin_ui_constructor_catalog.h"

static const SpinWinUiConstructorInfo constructor_catalog[] = {
    {
        SPINWIN_UI_CONSTRUCTOR_POPUP_INFO_GLYPH_46,
        UINT32_C(0x00403870),
        UINT32_C(0x004038B0),
        UINT32_C(0x008EAD88),
        UINT32_C(0x0041D25C),
        { UINT32_C(0x004038D0), 0U },
        1U,
        UINT32_C(0x00403D60),
        UINT32_C(0x008EAD8C),
        166, 153, 309, 174,
        UINT32_C(0x40),
        0U, 0U, 0U,
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE |
            SPINWIN_UI_CONSTRUCTOR_FLAG_REGISTERED_BY_OPENER
    },
    {
        SPINWIN_UI_CONSTRUCTOR_POPUP_NOTICE_GLYPH_51,
        UINT32_C(0x00403D90),
        UINT32_C(0x00403DD0),
        UINT32_C(0x008EAC58),
        UINT32_C(0x0041D290),
        { UINT32_C(0x00403DF0), UINT32_C(0x00403FC0) },
        2U,
        UINT32_C(0x00403F30),
        UINT32_C(0x008EAC5C),
        166, 149, 309, 182,
        UINT32_C(0x38),
        0U, 0U, 0U,
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE |
            SPINWIN_UI_CONSTRUCTOR_FLAG_REGISTERED_BY_OPENER
    },
    {
        SPINWIN_UI_CONSTRUCTOR_POPUP_TITLE_ROWS_GLYPH_47,
        UINT32_C(0x00403F60),
        UINT32_C(0x00403FA0),
        UINT32_C(0x008EADD8),
        UINT32_C(0x0041D294),
        { UINT32_C(0x00403FC0), 0U },
        1U,
        UINT32_C(0x00404340),
        UINT32_C(0x008EADDC),
        166, 165, 309, 151,
        UINT32_C(0x38),
        0U, 0U, 0U,
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE |
            SPINWIN_UI_CONSTRUCTOR_FLAG_REGISTERED_BY_OPENER
    },
    {
        SPINWIN_UI_CONSTRUCTOR_STATIC_8EC418,
        UINT32_C(0x0040ADD0),
        UINT32_C(0x0040ADF0),
        UINT32_C(0x008EC418),
        UINT32_C(0x0041D428),
        { UINT32_C(0x0040AE50), 0U },
        1U,
        0U, 0U,
        0, 0, 0, 0,
        0U,
        UINT32_C(0x0040CCC0),
        UINT32_C(0x44),
        UINT32_C(0x40),
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE |
            SPINWIN_UI_CONSTRUCTOR_FLAG_HAS_SECONDARY_INIT
    },
    {
        SPINWIN_UI_CONSTRUCTOR_STATIC_8EC498,
        UINT32_C(0x0040B170),
        UINT32_C(0x0040B190),
        UINT32_C(0x008EC498),
        UINT32_C(0x0041D42C),
        { UINT32_C(0x0040B1B0), 0U },
        1U,
        0U, 0U,
        0, 0, 0, 0,
        0U,
        0U, 0U, 0U,
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE
    },
    {
        SPINWIN_UI_CONSTRUCTOR_STATIC_8EC1D0,
        UINT32_C(0x0040B2C0),
        UINT32_C(0x0040B2E0),
        UINT32_C(0x008EC1D0),
        UINT32_C(0x0041D430),
        { UINT32_C(0x0040B300), 0U },
        1U,
        0U, 0U,
        0, 0, 0, 0,
        0U,
        0U, 0U, 0U,
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE
    },
    {
        SPINWIN_UI_CONSTRUCTOR_DEFAULT_BASE,
        0U,
        UINT32_C(0x0040B480),
        0U,
        UINT32_C(0x0041D434),
        { UINT32_C(0x0040B840), 0U },
        1U,
        0U, 0U,
        0, 0, 0, 0,
        0U,
        0U, 0U, 0U,
        0U
    },
    {
        SPINWIN_UI_CONSTRUCTOR_ROOT_8EEEA0,
        UINT32_C(0x00413E90),
        UINT32_C(0x00413EE0),
        UINT32_C(0x008EEEA0),
        UINT32_C(0x0041D464),
        { UINT32_C(0x00413F00), 0U },
        1U,
        UINT32_C(0x00414173),
        0U,
        0, 0, 0, 0,
        0U,
        0U, 0U, 0U,
        SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE |
            SPINWIN_UI_CONSTRUCTOR_FLAG_REGISTERED_BY_OPENER |
            SPINWIN_UI_CONSTRUCTOR_FLAG_FULL_CLIENT_RECT
    }
};

const SpinWinUiConstructorInfo *spinwin_ui_constructor_catalog_at(size_t index)
{
    if (index >= spinwin_ui_constructor_catalog_count()) {
        return NULL;
    }
    return &constructor_catalog[index];
}

const SpinWinUiConstructorInfo *spinwin_ui_constructor_catalog_find(
    SpinWinUiConstructorFamily family)
{
    size_t i;

    for (i = 0U; i < spinwin_ui_constructor_catalog_count(); ++i) {
        if (constructor_catalog[i].family == family) {
            return &constructor_catalog[i];
        }
    }
    return NULL;
}

size_t spinwin_ui_constructor_catalog_count(void)
{
    return sizeof(constructor_catalog) / sizeof(constructor_catalog[0]);
}
