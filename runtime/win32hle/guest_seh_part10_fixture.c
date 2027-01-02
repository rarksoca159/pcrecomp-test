/*
 * guest_seh_part10_fixture.c
 *
 * Include the generated part that owns sub_004149D2 for this isolated test.
 * Rename the functions also supplied by spinwin_runtime_helpers_entry.c so
 * the fixture can link only the real C++ handler and its direct dependencies.
 */
#define sub_00414D74 sub_00414D74_part10_fixture
#define sub_00414E5C sub_00414E5C_part10_fixture
#define sub_00414F66 sub_00414F66_part10_fixture
#define sub_00414FF2 sub_00414FF2_part10_fixture
#define sub_00415004 sub_00415004_part10_fixture
#define sub_00415066 sub_00415066_part10_fixture
#define sub_00415232 sub_00415232_part10_fixture
#define sub_004154DC sub_004154DC_part10_fixture
#define sub_004158A6 sub_004158A6_part10_fixture
#define sub_00415A97 sub_00415A97_part10_fixture
#define RECOMP_GENERATED_CODE
#include "win32hle.h"

/* The generated IAT thunk routes into the same bounded RtlUnwind shim
 * exercised by the host-side integration test. */
void sub_0041C440(void) {
    hle_guest_seh_rtl_unwind();
}

#include "../../android/app/src/main/cpp/reconstructed/c/recomp_0000_split/recomp_0000_part10.c"
