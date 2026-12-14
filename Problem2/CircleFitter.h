#ifndef CircleFitter_h
#define CircleFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

struct CircleFitResult
{
    CircleFitResult()
    : success(false)
    , centerX(0.0)
    , centerY(0.0)
    , radius(0.0)
    , errorMessage()
    {
    }

    bool success;
    double centerX;
    double centerY;
    double radius;
    std::string errorMessage;
};

class CircleFitter
{
public:
    static CircleFitResult fit(
        const std::vector<GeometryUtils::Point2i>& selectedPoints);
};

#endif // CircleFitter_h
