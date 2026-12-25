#include "spinwin_image_resource_dispatch.h"
#include "spinwin_bmp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

typedef struct FakeFile {
    const uint8_t *bytes;
    size_t size;
    size_t read_count;
    size_t release_count;
    int fail_read;
} FakeFile;

static void write_u16le(uint8_t *buffer, size_t offset, uint16_t value)
{
    buffer[offset] = (uint8_t)value;
    buffer[offset + 1U] = (uint8_t)(value >> 8U);
}

static void write_u32le(uint8_t *buffer, size_t offset, uint32_t value)
{
    buffer[offset] = (uint8_t)value;
    buffer[offset + 1U] = (uint8_t)(value >> 8U);
    buffer[offset + 2U] = (uint8_t)(value >> 16U);
    buffer[offset + 3U] = (uint8_t)(value >> 24U);
}

static void make_one_pixel_bmp(uint8_t file_data[57])
{
    memset(file_data, 0, 57U);
    file_data[0] = 'B';
    file_data[1] = 'M';
    write_u32le(file_data, 2U, 57U);
    write_u32le(file_data, 10U, 54U);
    write_u32le(file_data, 14U, 40U);
    write_u32le(file_data, 18U, 1U);
    write_u32le(file_data, 22U, 1U);
    write_u16le(file_data, 26U, 1U);
    write_u16le(file_data, 28U, 24U);
    write_u32le(file_data, 34U, 3U);
    file_data[54] = 1U; /* B */
    file_data[55] = 2U; /* G */
    file_data[56] = 3U; /* R */
}

static void set_resource_name(SpinWinImageResource *resource,
                              const char *name)
{
    size_t length = strlen(name) + 1U;

    resource->allocation_00 = malloc(length);
    if (resource->allocation_00 != NULL) {
        memcpy(resource->allocation_00, name, length);
    }
}

static int fake_read_file(void *context,
                          const char *path,
                          uint8_t **file_data,
                          size_t *file_size)
{
    FakeFile *fake = (FakeFile *)context;

    if (file_data == NULL || file_size == NULL) {
        return 0;
    }
    if (fake->fail_read) {
        *file_data = (uint8_t *)malloc(1U);
        return 0;
    }
    if (strcmp(path, "assets/player.bmp") != 0) {
        return 0;
    }

    *file_data = (uint8_t *)malloc(fake->size == 0U ? 1U : fake->size);
    if (*file_data == NULL) {
        return 0;
    }
    memcpy(*file_data, fake->bytes, fake->size);
    *file_size = fake->size;
    fake->read_count++;
    return 1;
}

static void fake_release_file(void *context, uint8_t *file_data)
{
    FakeFile *fake = (FakeFile *)context;

    fake->release_count++;
    free(file_data);
}

static int test_load_bmp_data_preserves_registry_fields(void)
{
    uint8_t file_data[57];
    SpinWinImageResource resource = {0};
    SpinWinImageResourceFormat format = SPINWIN_IMAGE_RESOURCE_FORMAT_UNKNOWN;

    make_one_pixel_bmp(file_data);
    set_resource_name(&resource, "assets/player.bmp");
    CHECK(resource.allocation_00 != NULL);
    resource.opaque_14 = 0xFFFFFFFFU;
    resource.conversion_option = 0x12345678U;

    CHECK(spinwin_load_image_resource_data(
              &resource, file_data, sizeof(file_data), &format) ==
          SPINWIN_IMAGE_RESOURCE_DISPATCH_OK);
    CHECK(format == SPINWIN_IMAGE_RESOURCE_FORMAT_BMP24);
    CHECK(resource.width == 1U && resource.height == 1U);
    CHECK(resource.bits_per_pixel == 24U && resource.bytes_per_pixel == 3U);
    CHECK(resource.pixels != NULL);
    CHECK(resource.pixels[0] == 3U);
    CHECK(resource.pixels[1] == 2U);
    CHECK(resource.pixels[2] == 1U);
    CHECK(strcmp((const char *)resource.allocation_00,
                 "assets/player.bmp") == 0);
    CHECK(resource.opaque_14 == 0xFFFFFFFFU);
    CHECK(resource.conversion_option == 0x12345678U);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_callback_reads_and_releases_file_bytes(void)
{
    uint8_t bmp[57];
    SpinWinImageResource resource = {0};
    FakeFile fake = {0};
    SpinWinImageResourceFileBackend backend = {0};

    make_one_pixel_bmp(bmp);
    fake.bytes = bmp;
    fake.size = sizeof(bmp);
    backend.read_file = fake_read_file;
    backend.release_file = fake_release_file;
    backend.context = &fake;

    set_resource_name(&resource, "assets/player.bmp");
    CHECK(resource.allocation_00 != NULL);
    resource.conversion_option = 3U;

    CHECK(spinwin_image_resource_load_callback(
              &resource, "assets/player.bmp", &backend) == 1);
    CHECK(fake.read_count == 1U && fake.release_count == 1U);
    CHECK(resource.pixels != NULL && resource.conversion_option == 3U);
    CHECK(spinwin_image_resource_destroy(&resource, NULL, NULL) ==
          SPINWIN_IMAGE_RESOURCE_OK);
    return 0;
}

static int test_selected_but_truncated_bmp_does_not_fall_through(void)
{
    uint8_t complete_file[57];
    SpinWinImageResource resource = {0};
    SpinWinImageResourceFormat format = SPINWIN_IMAGE_RESOURCE_FORMAT_UNKNOWN;

    make_one_pixel_bmp(complete_file);
    CHECK(spinwin_probe_bmp24(complete_file, 54U) != 0);
    CHECK(spinwin_load_image_resource_data(
              &resource, complete_file, 54U, &format) ==
          SPINWIN_IMAGE_RESOURCE_DISPATCH_DECODE_FAILED);
    CHECK(format == SPINWIN_IMAGE_RESOURCE_FORMAT_BMP24);
    CHECK(resource.pixels == NULL && resource.width == 0U);
    return 0;
}

static int test_file_read_failure_is_reported(void)
{
    SpinWinImageResource resource = {0};
    FakeFile fake = {0};
    SpinWinImageResourceFileBackend backend = {0};

    fake.fail_read = 1;
    backend.read_file = fake_read_file;
    backend.release_file = fake_release_file;
    backend.context = &fake;

    CHECK(spinwin_load_image_resource_path(
              &resource, "assets/player.bmp", &backend, NULL) ==
          SPINWIN_IMAGE_RESOURCE_DISPATCH_FILE_READ_FAILED);
    CHECK(fake.read_count == 0U && fake.release_count == 1U);
    return 0;
}

static int test_unknown_format(void)
{
    const uint8_t data[8] = {'N', 'O', 'T', 'I', 'M', 'A', 'G', 'E'};
    SpinWinImageResource resource = {0};
    SpinWinImageResourceFormat format = SPINWIN_IMAGE_RESOURCE_FORMAT_BMP24;

    CHECK(spinwin_load_image_resource_data(
              &resource, data, sizeof(data), &format) ==
          SPINWIN_IMAGE_RESOURCE_DISPATCH_NOT_SUPPORTED);
    CHECK(format == SPINWIN_IMAGE_RESOURCE_FORMAT_UNKNOWN);
    return 0;
}

int main(void)
{
    CHECK(test_load_bmp_data_preserves_registry_fields() == 0);
    CHECK(test_callback_reads_and_releases_file_bytes() == 0);
    CHECK(test_selected_but_truncated_bmp_does_not_fall_through() == 0);
    CHECK(test_file_read_failure_is_reported() == 0);
    CHECK(test_unknown_format() == 0);
    puts("SpinWin image-resource dispatch tests: PASS");
    return 0;
}
