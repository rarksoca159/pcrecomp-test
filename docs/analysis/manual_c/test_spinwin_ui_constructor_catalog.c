#include "spinwin_ui_constructor_catalog.h"

#include <assert.h>
#include <stdio.h>

static void test_three_popup_constructor_families(void)
{
    const SpinWinUiConstructorInfo *info;
    const SpinWinUiConstructorInfo *notice;
    const SpinWinUiConstructorInfo *title;

    info = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_POPUP_INFO_GLYPH_46);
    notice = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_POPUP_NOTICE_GLYPH_51);
    title = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_POPUP_TITLE_ROWS_GLYPH_47);

    assert(info != NULL && notice != NULL && title != NULL);

    assert(info->constructor_wrapper_address == UINT32_C(0x00403870));
    assert(info->constructor_body_address == UINT32_C(0x004038B0));
    assert(info->static_object_address == UINT32_C(0x008EAD88));
    assert(info->vtable_address == UINT32_C(0x0041D25C));
    assert(info->vtable_method_addresses[0] == UINT32_C(0x004038D0));
    assert(info->registration_opener_address == UINT32_C(0x00403D60));
    assert(info->occupied_slot_global_address == UINT32_C(0x008EAD8C));
    assert(info->transition_progress_offset == UINT32_C(0x40));
    assert(info->x == 166 && info->y == 153);
    assert(info->width == 309 && info->height == 174);

    assert(notice->constructor_wrapper_address == UINT32_C(0x00403D90));
    assert(notice->constructor_body_address == UINT32_C(0x00403DD0));
    assert(notice->static_object_address == UINT32_C(0x008EAC58));
    assert(notice->vtable_address == UINT32_C(0x0041D290));
    assert(notice->vtable_method_count == 2U);
    assert(notice->vtable_method_addresses[0] == UINT32_C(0x00403DF0));
    assert(notice->vtable_method_addresses[1] == UINT32_C(0x00403FC0));
    assert(notice->registration_opener_address == UINT32_C(0x00403F30));
    assert(notice->occupied_slot_global_address == UINT32_C(0x008EAC5C));
    assert(notice->transition_progress_offset == UINT32_C(0x38));
    assert(notice->x == 166 && notice->y == 149);
    assert(notice->width == 309 && notice->height == 182);

    assert(title->constructor_wrapper_address == UINT32_C(0x00403F60));
    assert(title->constructor_body_address == UINT32_C(0x00403FA0));
    assert(title->static_object_address == UINT32_C(0x008EADD8));
    assert(title->vtable_address == UINT32_C(0x0041D294));
    assert(title->vtable_method_addresses[0] == UINT32_C(0x00403FC0));
    assert(title->registration_opener_address == UINT32_C(0x00404340));
    assert(title->occupied_slot_global_address == UINT32_C(0x008EADDC));
    assert(title->transition_progress_offset == UINT32_C(0x38));
    assert(title->x == 166 && title->y == 165);
    assert(title->width == 309 && title->height == 151);
}

static void test_other_static_object_vtables(void)
{
    const SpinWinUiConstructorInfo *type;

    type = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_STATIC_8EC418);
    assert(type != NULL);
    assert(type->constructor_body_address == UINT32_C(0x0040ADF0));
    assert(type->vtable_address == UINT32_C(0x0041D428));
    assert(type->vtable_method_addresses[0] == UINT32_C(0x0040AE50));
    assert(type->secondary_initializer_address == UINT32_C(0x0040CCC0));
    assert(type->secondary_initializer_offset == UINT32_C(0x44));
    assert(type->secondary_zeroed_field_offset == UINT32_C(0x40));
    assert((type->flags & SPINWIN_UI_CONSTRUCTOR_FLAG_HAS_SECONDARY_INIT) != 0U);

    type = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_STATIC_8EC498);
    assert(type != NULL);
    assert(type->constructor_body_address == UINT32_C(0x0040B190));
    assert(type->vtable_address == UINT32_C(0x0041D42C));
    assert(type->vtable_method_addresses[0] == UINT32_C(0x0040B1B0));

    type = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_STATIC_8EC1D0);
    assert(type != NULL);
    assert(type->constructor_body_address == UINT32_C(0x0040B2E0));
    assert(type->vtable_address == UINT32_C(0x0041D430));
    assert(type->vtable_method_addresses[0] == UINT32_C(0x0040B300));
}

static void test_default_base_and_root_object_families(void)
{
    const SpinWinUiConstructorInfo *type;

    type = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_DEFAULT_BASE);
    assert(type != NULL);
    assert(type->constructor_body_address == UINT32_C(0x0040B480));
    assert(type->vtable_address == UINT32_C(0x0041D434));
    assert(type->vtable_method_addresses[0] == UINT32_C(0x0040B840));
    assert((type->flags & SPINWIN_UI_CONSTRUCTOR_FLAG_STATIC_STORAGE) == 0U);

    type = spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_ROOT_8EEEA0);
    assert(type != NULL);
    assert(type->constructor_wrapper_address == UINT32_C(0x00413E90));
    assert(type->constructor_body_address == UINT32_C(0x00413EE0));
    assert(type->static_object_address == UINT32_C(0x008EEEA0));
    assert(type->vtable_address == UINT32_C(0x0041D464));
    assert(type->vtable_method_addresses[0] == UINT32_C(0x00413F00));
    assert(type->registration_opener_address == UINT32_C(0x00414173));
    assert((type->flags & SPINWIN_UI_CONSTRUCTOR_FLAG_FULL_CLIENT_RECT) != 0U);
}

static void test_catalog_lookup_and_bounds(void)
{
    const SpinWinUiConstructorInfo *first;
    const SpinWinUiConstructorInfo *past_end;

    assert(spinwin_ui_constructor_catalog_count() == 8U);
    assert(spinwin_ui_constructor_catalog_find(
        SPINWIN_UI_CONSTRUCTOR_INVALID) == NULL);
    assert(spinwin_ui_constructor_catalog_find(
        (SpinWinUiConstructorFamily)99) == NULL);

    first = spinwin_ui_constructor_catalog_at(0U);
    assert(first != NULL);
    assert(first->family == SPINWIN_UI_CONSTRUCTOR_POPUP_INFO_GLYPH_46);

    past_end = spinwin_ui_constructor_catalog_at(
        spinwin_ui_constructor_catalog_count());
    assert(past_end == NULL);
    assert(spinwin_ui_constructor_catalog_at((size_t)-1) == NULL);
}

int main(void)
{
    test_three_popup_constructor_families();
    test_other_static_object_vtables();
    test_default_base_and_root_object_families();
    test_catalog_lookup_and_bounds();
    puts("Spin & Win UI constructor catalog tests: PASS");
    return 0;
}
