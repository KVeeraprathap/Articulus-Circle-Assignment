#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <cstddef>
#include <vector>
#include "GridModel.h"

class CircleRasterizer
{
public:
    static std::vector<std::size_t> rasterize(
        double centerX,
        double centerY,
        double radius,
        unsigned int gridSpacing,
        const std::vector<GridModel::GridPoint>& gridPoints);
};

#endif // CircleRasterizer_h
