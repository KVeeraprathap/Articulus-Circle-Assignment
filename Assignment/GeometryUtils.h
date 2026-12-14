#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <cmath>

namespace GeometryUtils
{
    struct Point2i
    {
        int x;
        int y;
    };

    inline Point2i toOpenGL(int x, int y, unsigned int canvasHeight)
    {
        Point2i point;
        point.x = x;
        point.y = static_cast<int>(canvasHeight) - y;
        return point;
    }

    inline double squaredDistance(const Point2i& first, const Point2i& second)
    {
        const double dx = static_cast<double>(first.x) - second.x;
        const double dy = static_cast<double>(first.y) - second.y;
        return dx * dx + dy * dy;
    }

    inline double distance(const Point2i& first, const Point2i& second)
    {
        return std::sqrt(squaredDistance(first, second));
    }
}

#endif // GeometryUtils_h
