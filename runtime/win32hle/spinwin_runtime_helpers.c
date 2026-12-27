#include "spinwin_runtime_helpers.h"

#include <math.h>

double spinwin_point_distance(float x1, float y1, float x2, float y2)
{
    const double dx = (double)x1 - (double)x2;
    const double dy = (double)y1 - (double)y2;

    return sqrt(dx * dx + dy * dy);
}

double spinwin_point_angle(float x1, float y1, float x2, float y2)
{
    /*
     * The PE loads the horizontal delta into ST(1), vertical delta into ST(0),
     * divides both by the distance, then executes FPATAN. x87 FPATAN therefore
     * returns atan2(horizontal_delta, vertical_delta), not atan2(dy, dx).
     */
    const double dx = (double)x2 - (double)x1;
    const double dy = (double)y2 - (double)y1;

    const double distance = spinwin_point_distance(x1, y1, x2, y2);

    return atan2(dx / distance, dy / distance);
}
