#include "spinwin_rect_border.h"

#include <stddef.h>

static void fill_edge(const SpinWinRectBorderBackend *backend,
                      uint32_t x, uint32_t y,
                      uint32_t width, uint32_t height,
                      uint32_t color)
{
    SpinWinRectBorderFill fill;

    fill.x = x;
    fill.y = y;
    fill.width = width;
    fill.height = height;
    fill.color = color;
    backend->fill(backend->context, &fill);
}

uint32_t spinwin_rect_border_draw(
    const SpinWinRectBorderInput *input,
    const SpinWinRectBorderBackend *backend)
{
    if (input == NULL || backend == NULL || backend->fill == NULL) {
        return 0U;
    }

    /* Unsigned arithmetic preserves the original x86 32-bit wraparound. */
    fill_edge(backend, input->x, input->y,
              input->width, 1U, input->color);
    fill_edge(backend, input->x, input->y,
              1U, input->height, input->color);
    fill_edge(backend, input->x,
              input->y + input->height - 1U,
              input->width, 1U, input->color);
    fill_edge(backend,
              input->x + input->width - 1U, input->y,
              1U, input->height, input->color);

    return UINT32_MAX;
}
