#include "CircleFitter.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    bool isFinite(double value)
    {
        const double maximum = (std::numeric_limits<double>::max)();
        return value <= maximum && value >= -maximum;
    }

    bool solveNormalEquations(double augmented[3][4], double solution[3])
    {
        double matrixScale = 0.0;
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                if (!isFinite(augmented[row][column])) {
                    return false;
                }
                matrixScale = (std::max)(matrixScale,
                    std::fabs(augmented[row][column]));
            }
        }

        if (!(matrixScale > 0.0)) {
            return false;
        }

        // The normal matrix squares the design matrix's condition number.
        const double pivotTolerance =
            std::sqrt((std::numeric_limits<double>::epsilon)()) * matrixScale;

        for (int column = 0; column < 3; ++column) {
            int pivotRow = column;
            double pivotMagnitude = std::fabs(augmented[column][column]);
            for (int row = column + 1; row < 3; ++row) {
                const double candidateMagnitude =
                    std::fabs(augmented[row][column]);
                if (candidateMagnitude > pivotMagnitude) {
                    pivotMagnitude = candidateMagnitude;
                    pivotRow = row;
                }
            }

            if (!isFinite(pivotMagnitude) || pivotMagnitude <= pivotTolerance) {
                return false;
            }

            if (pivotRow != column) {
                for (int entry = column; entry < 4; ++entry) {
                    (std::swap)(augmented[column][entry], augmented[pivotRow][entry]);
                }
            }

            for (int row = column + 1; row < 3; ++row) {
                const double factor =
                    augmented[row][column] / augmented[column][column];
                if (!isFinite(factor)) {
                    return false;
                }
                augmented[row][column] = 0.0;

                for (int entry = column + 1; entry < 4; ++entry) {
                    augmented[row][entry] -= factor * augmented[column][entry];
                    if (!isFinite(augmented[row][entry])) {
                        return false;
                    }
                }
            }
        }

        for (int row = 2; row >= 0; --row) {
            double value = augmented[row][3];
            for (int column = row + 1; column < 3; ++column) {
                value -= augmented[row][column] * solution[column];
            }

            const double pivot = augmented[row][row];
            if (!isFinite(value) || !isFinite(pivot)
                || std::fabs(pivot) <= pivotTolerance) {
                return false;
            }

            solution[row] = value / pivot;
            if (!isFinite(solution[row])) {
                return false;
            }
        }

        return true;
    }
}

CircleFitResult CircleFitter::fit(
    const std::vector<GeometryUtils::Point2i>& selectedPoints)
{
    CircleFitResult result;
    if (selectedPoints.size() < static_cast<std::size_t>(3)) {
        result.errorMessage = "At least three points are required to fit a circle.";
        return result;
    }

    double minimumX = static_cast<double>(selectedPoints[0].x);
    double maximumX = minimumX;
    double minimumY = static_cast<double>(selectedPoints[0].y);
    double maximumY = minimumY;

    for (std::vector<GeometryUtils::Point2i>::const_iterator point =
            selectedPoints.begin(); point != selectedPoints.end(); ++point) {
        const double x = static_cast<double>(point->x);
        const double y = static_cast<double>(point->y);
        if (!isFinite(x) || !isFinite(y)) {
            result.errorMessage = "Point coordinates must be finite.";
            return result;
        }

        minimumX = (std::min)(minimumX, x);
        maximumX = (std::max)(maximumX, x);
        minimumY = (std::min)(minimumY, y);
        maximumY = (std::max)(maximumY, y);
    }

    const double midpointX = minimumX + (maximumX - minimumX) * 0.5;
    const double midpointY = minimumY + (maximumY - minimumY) * 0.5;
    const double scale = (std::max)(maximumX - minimumX, maximumY - minimumY);
    if (!isFinite(midpointX) || !isFinite(midpointY)
        || !isFinite(scale) || !(scale > 0.0)) {
        result.errorMessage = "Selected points do not define a finite circle.";
        return result;
    }

    // Center and scale coordinates before forming the normal equations.
    double sumNormalizedX = 0.0;
    double sumNormalizedY = 0.0;
    for (std::vector<GeometryUtils::Point2i>::const_iterator point =
            selectedPoints.begin(); point != selectedPoints.end(); ++point) {
        sumNormalizedX += (static_cast<double>(point->x) - midpointX) / scale;
        sumNormalizedY += (static_cast<double>(point->y) - midpointY) / scale;
    }

    const double pointCount = static_cast<double>(selectedPoints.size());
    const double meanNormalizedX = sumNormalizedX / pointCount;
    const double meanNormalizedY = sumNormalizedY / pointCount;
    const double originX = midpointX + scale * meanNormalizedX;
    const double originY = midpointY + scale * meanNormalizedY;
    if (!isFinite(sumNormalizedX) || !isFinite(sumNormalizedY)
        || !isFinite(meanNormalizedX) || !isFinite(meanNormalizedY)
        || !isFinite(originX) || !isFinite(originY)) {
        result.errorMessage = "Point coordinates are too large to fit reliably.";
        return result;
    }

    double sumX = 0.0;
    double sumY = 0.0;
    double sumXX = 0.0;
    double sumXY = 0.0;
    double sumYY = 0.0;
    double sumXRadiusSquared = 0.0;
    double sumYRadiusSquared = 0.0;
    double sumRadiusSquared = 0.0;

    // Fit u^2 + v^2 + A*u + B*v + C = 0 in normalized coordinates.
    for (std::vector<GeometryUtils::Point2i>::const_iterator point =
            selectedPoints.begin(); point != selectedPoints.end(); ++point) {
        const double x =
            (static_cast<double>(point->x) - originX) / scale;
        const double y =
            (static_cast<double>(point->y) - originY) / scale;
        const double radiusSquared = x * x + y * y;

        sumX += x;
        sumY += y;
        sumXX += x * x;
        sumXY += x * y;
        sumYY += y * y;
        sumXRadiusSquared += x * radiusSquared;
        sumYRadiusSquared += y * radiusSquared;
        sumRadiusSquared += radiusSquared;
    }

    if (!isFinite(sumX) || !isFinite(sumY) || !isFinite(sumXX)
        || !isFinite(sumXY) || !isFinite(sumYY)
        || !isFinite(sumXRadiusSquared) || !isFinite(sumYRadiusSquared)
        || !isFinite(sumRadiusSquared)) {
        result.errorMessage = "Point summations overflowed.";
        return result;
    }

    double augmented[3][4] = {
        { sumXX, sumXY, sumX, -sumXRadiusSquared },
        { sumXY, sumYY, sumY, -sumYRadiusSquared },
        { sumX, sumY, pointCount, -sumRadiusSquared }
    };
    double coefficients[3] = { 0.0, 0.0, 0.0 };
    if (!solveNormalEquations(augmented, coefficients)) {
        result.errorMessage =
            "Selected points are collinear or too poorly conditioned to fit.";
        return result;
    }

    const double coefficientA = coefficients[0];
    const double coefficientB = coefficients[1];
    const double coefficientC = coefficients[2];
    const double centerNormalizedX = -coefficientA / 2.0;
    const double centerNormalizedY = -coefficientB / 2.0;
    const double radiusSquaredNormalized =
        (coefficientA * coefficientA + coefficientB * coefficientB) / 4.0
        - coefficientC;
    if (!isFinite(coefficientA) || !isFinite(coefficientB)
        || !isFinite(coefficientC)
        || !isFinite(centerNormalizedX) || !isFinite(centerNormalizedY)
        || !isFinite(radiusSquaredNormalized)
        || !(radiusSquaredNormalized > 0.0)) {
        result.errorMessage = "The fitted circle has an invalid radius.";
        return result;
    }

    const double centerX = originX + scale * centerNormalizedX;
    const double centerY = originY + scale * centerNormalizedY;
    const double radius = scale * std::sqrt(radiusSquaredNormalized);
    if (!isFinite(centerX) || !isFinite(centerY)
        || !isFinite(radius) || !(radius > 0.0)) {
        result.errorMessage = "The fitted circle parameters are not finite.";
        return result;
    }

    result.success = true;
    result.centerX = centerX;
    result.centerY = centerY;
    result.radius = radius;
    result.errorMessage.clear();
    return result;
}
