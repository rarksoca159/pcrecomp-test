#include "spinwin_image_loader.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct FakeImageLoader {
    int bmp_accepts;
    int ilbm_accepts;
    int gfx_accepts;
    uint32_t bmp_result;
    uint32_t ilbm_result;
    uint32_t gfx_result;
    const void *expected_file_argument;
    uintptr_t expected_load_argument;
    char calls[16];
    size_t call_count;
    const void *failure_file_argument;
} FakeImageLoader;

static void record_call(FakeImageLoader *fake, char call)
{
    if (fake->call_count < sizeof(fake->calls)) {
        fake->calls[fake->call_count] = call;
    }
    ++fake->call_count;
}

static int probe_bmp(void *context, const void *file_argument)
{
    FakeImageLoader *fake = context;
    if (file_argument != fake->expected_file_argument) {
        return 0;
    }
    record_call(fake, 'b');
    return fake->bmp_accepts;
}

static uint32_t load_bmp(void *context,
                         const void *file_argument,
                         uintptr_t load_argument)
{
    FakeImageLoader *fake = context;
    if (file_argument != fake->expected_file_argument ||
        load_argument != fake->expected_load_argument) {
        return UINT32_MAX;
    }
    record_call(fake, 'B');
    return fake->bmp_result;
}

static int probe_ilbm(void *context, const void *file_argument)
{
    FakeImageLoader *fake = context;
    if (file_argument != fake->expected_file_argument) {
        return 0;
    }
    record_call(fake, 'i');
    return fake->ilbm_accepts;
}

static uint32_t load_ilbm(void *context,
                          const void *file_argument,
                          uintptr_t load_argument)
{
    FakeImageLoader *fake = context;
    if (file_argument != fake->expected_file_argument ||
        load_argument != fake->expected_load_argument) {
        return UINT32_MAX;
    }
    record_call(fake, 'I');
    return fake->ilbm_result;
}

static int probe_gfx(void *context, const void *file_argument)
{
    FakeImageLoader *fake = context;
    if (file_argument != fake->expected_file_argument) {
        return 0;
    }
    record_call(fake, 'g');
    return fake->gfx_accepts;
}

static uint32_t load_gfx(void *context,
                         const void *file_argument,
                         uintptr_t load_argument)
{
    FakeImageLoader *fake = context;
    if (file_argument != fake->expected_file_argument ||
        load_argument != fake->expected_load_argument) {
        return UINT32_MAX;
    }
    record_call(fake, 'G');
    return fake->gfx_result;
}

static void report_failure(void *context, const void *file_argument)
{
    FakeImageLoader *fake = context;
    fake->failure_file_argument = file_argument;
    record_call(fake, '!');
}

static void fatal_cleanup(void *context)
{
    FakeImageLoader *fake = context;
    record_call(fake, 'x');
}

static SpinWinImageLoaderBackend make_backend(FakeImageLoader *fake)
{
    SpinWinImageLoaderBackend backend = {
        probe_bmp, load_bmp,
        probe_ilbm, load_ilbm,
        probe_gfx, load_gfx,
        report_failure, fatal_cleanup,
        fake
    };
    return backend;
}

static int test_bmp_has_first_priority(void)
{
    FakeImageLoader fake = {0};
    SpinWinImageLoaderBackend backend = make_backend(&fake);
    const char filename[] = "image.bmp";

    fake.expected_file_argument = filename;
    fake.expected_load_argument = (uintptr_t)0x12345678U;
    fake.bmp_accepts = 1;
    fake.ilbm_accepts = 1;
    fake.gfx_accepts = 1;
    fake.bmp_result = UINT32_C(0x11223344);

    CHECK(spinwin_dispatch_image_loader(
              filename, fake.expected_load_argument, &backend) ==
          UINT32_C(0x11223344));
    CHECK(fake.call_count == 2U);
    CHECK(memcmp(fake.calls, "bB", 2U) == 0);
    CHECK(fake.failure_file_argument == NULL);
    return 0;
}

static int test_ilbm_runs_only_after_bmp_rejects(void)
{
    FakeImageLoader fake = {0};
    SpinWinImageLoaderBackend backend = make_backend(&fake);
    const char filename[] = "image.iff";

    fake.expected_file_argument = filename;
    fake.expected_load_argument = 77U;
    fake.ilbm_accepts = 1;
    fake.gfx_accepts = 1;
    fake.ilbm_result = UINT32_C(0x55667788);

    CHECK(spinwin_dispatch_image_loader(
              filename, fake.expected_load_argument, &backend) ==
          UINT32_C(0x55667788));
    CHECK(fake.call_count == 3U);
    CHECK(memcmp(fake.calls, "biI", 3U) == 0);
    return 0;
}

static int test_gfx_runs_only_after_bmp_and_ilbm_reject(void)
{
    FakeImageLoader fake = {0};
    SpinWinImageLoaderBackend backend = make_backend(&fake);
    const char filename[] = "image.gfx";

    fake.expected_file_argument = filename;
    fake.expected_load_argument = 91U;
    fake.gfx_accepts = 1;
    fake.gfx_result = UINT32_C(0xAABBCCDD);

    CHECK(spinwin_dispatch_image_loader(
              filename, fake.expected_load_argument, &backend) ==
          UINT32_C(0xAABBCCDD));
    CHECK(fake.call_count == 4U);
    CHECK(memcmp(fake.calls, "bigG", 4U) == 0);
    return 0;
}

static int test_selected_loader_failure_does_not_fall_through(void)
{
    FakeImageLoader fake = {0};
    SpinWinImageLoaderBackend backend = make_backend(&fake);
    const char filename[] = "bad.bmp";

    fake.expected_file_argument = filename;
    fake.expected_load_argument = 5U;
    fake.bmp_accepts = 1;
    fake.bmp_result = 0U;
    fake.ilbm_accepts = 1;
    fake.gfx_accepts = 1;

    CHECK(spinwin_dispatch_image_loader(
              filename, fake.expected_load_argument, &backend) == 0U);
    CHECK(fake.call_count == 2U);
    CHECK(memcmp(fake.calls, "bB", 2U) == 0);
    return 0;
}

static int test_no_match_reports_error_then_cleans_up(void)
{
    FakeImageLoader fake = {0};
    SpinWinImageLoaderBackend backend = make_backend(&fake);
    const char filename[] = "unknown.img";

    fake.expected_file_argument = filename;
    fake.expected_load_argument = 0U;

    CHECK(spinwin_dispatch_image_loader(filename, 0U, &backend) == 0U);
    CHECK(fake.call_count == 5U);
    CHECK(memcmp(fake.calls, "big!x", 5U) == 0);
    CHECK(fake.failure_file_argument == filename);
    return 0;
}

int main(void)
{
    CHECK(test_bmp_has_first_priority() == 0);
    CHECK(test_ilbm_runs_only_after_bmp_rejects() == 0);
    CHECK(test_gfx_runs_only_after_bmp_and_ilbm_reject() == 0);
    CHECK(test_selected_loader_failure_does_not_fall_through() == 0);
    CHECK(test_no_match_reports_error_then_cleans_up() == 0);
    puts("SpinWin image-loader tests: PASS");
    return 0;
}
