#include "spinwin_runtime_helpers.h"

#include <math.h>
#include <stdio.h>

static unsigned int passed;
static unsigned int failed;

static void check(const char *name, int condition)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}

int main(void)
{
    const double distance = spinwin_point_distance(1.0f, 2.0f, 4.0f, 6.0f);
    const double angle = spinwin_point_angle(1.0f, 2.0f, 4.0f, 6.0f);

    check("3-4-5 vector distance is five", fabs(distance - 5.0) < 1e-12);
    check("angle follows x87 FPATAN operand order",
          fabs(angle - atan2(3.0, 4.0)) < 1e-12);
    check("negative horizontal vector produces negative angle",
          spinwin_point_angle(4.0f, 2.0f, 1.0f, 6.0f) < 0.0);
    check("zero vector yields the same NaN class as x87 division",
          isnan(spinwin_point_angle(2.0f, 3.0f, 2.0f, 3.0f)));

    printf("Spin & Win runtime-helper math tests: %u passed, %u failed\n",
           passed, failed);
    return failed == 0U ? 0 : 1;
}
