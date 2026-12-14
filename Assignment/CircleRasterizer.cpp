#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    struct SectorCandidate
    {
        SectorCandidate()
        : hasPoint(false)
        , pointIndex(0)
        , radialError(0.0)
        {
        }

        bool hasPoint;
        std::size_t pointIndex;
        double radialError;
    };
}

std::vector<std::size_t> CircleRasterizer::rasterize(
    double centerX,
    double centerY,
    double radius,
    unsigned int gridSpacing,
    const std::vector<GridModel::GridPoint>& gridPoints)
{
    std::vector<std::size_t> selectedIndices;
    if (gridPoints.empty() || gridSpacing == 0 || !(radius > 0.0)) {
        return selectedIndices;
    }

    const double pi = std::atan2(0.0, -1.0);
    const double twoPi = 2.0 * pi;
    const std::size_t minimumSectorCount = 8; // Keep angular resolution for sub-grid circles.
    const double sectorCountEstimate =
        std::max(static_cast<double>(minimumSectorCount),
            std::ceil(twoPi * radius / gridSpacing));

    std::size_t sectorCount = 1;
    if (sectorCountEstimate >= static_cast<double>(gridPoints.size())) {
        sectorCount = gridPoints.size();
    }
    else if (sectorCountEstimate > 1.0) {
        sectorCount = static_cast<std::size_t>(sectorCountEstimate);
    }

    const double spacing = static_cast<double>(gridSpacing);
    // A grid-cell corner is at most half a cell diagonal from its grid point.
    const double radialTolerance = spacing / std::sqrt(2.0);
    std::vector<SectorCandidate> sectors(sectorCount);
    bool hasCenterCandidate = false;
    std::size_t centerCandidateIndex = 0;
    double centerCandidateError = 0.0;

    for (std::size_t i = 0; i < gridPoints.size(); ++i) {
        const double dx = static_cast<double>(gridPoints[i].x) - centerX;
        const double dy = static_cast<double>(gridPoints[i].y) - centerY;
        const double pointDistance = std::sqrt(dx * dx + dy * dy);
        const double radialError = std::fabs(pointDistance - radius);
        if (radialError > radialTolerance) {
            continue;
        }

        if (pointDistance == 0.0) {
            hasCenterCandidate = true;
            centerCandidateIndex = i;
            centerCandidateError = radialError;
            continue;
        }

        double angle = std::atan2(dy, dx);
        if (angle < 0.0) {
            angle += twoPi;
        }

        std::size_t sectorIndex =
            static_cast<std::size_t>(angle / twoPi * sectorCount);
        if (sectorIndex >= sectorCount) {
            sectorIndex = sectorCount - 1;
        }

        SectorCandidate& sector = sectors[sectorIndex];
        if (!sector.hasPoint || radialError < sector.radialError
            || (radialError == sector.radialError && i < sector.pointIndex)) {
            sector.hasPoint = true;
            sector.pointIndex = i;
            sector.radialError = radialError;
        }
    }

    bool hasSectorCandidate = false;
    for (std::size_t i = 0; i < sectors.size(); ++i) {
        if (sectors[i].hasPoint) {
            hasSectorCandidate = true;
            break;
        }
    }
    if (!hasSectorCandidate && hasCenterCandidate) {
        sectors[0].hasPoint = true;
        sectors[0].pointIndex = centerCandidateIndex;
        sectors[0].radialError = centerCandidateError;
    }

    std::vector<bool> alreadySelected(gridPoints.size(), false);
    for (std::size_t i = 0; i < sectors.size(); ++i) {
        if (sectors[i].hasPoint && !alreadySelected[sectors[i].pointIndex]) {
            selectedIndices.push_back(sectors[i].pointIndex);
            alreadySelected[sectors[i].pointIndex] = true;
        }
    }

    return selectedIndices;
}
