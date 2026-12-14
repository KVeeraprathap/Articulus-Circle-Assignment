#include "../Assignment/GridModel.h"
#include "../Problem2/CircleFitter.h"
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    int failures = 0;

    void expect(bool condition, const char* message)
    {
        if (condition) {
            std::cout << "PASS: " << message << '\n';
        }
        else {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    bool near(double actual, double expected, double tolerance)
    {
        return std::fabs(actual - expected) <= tolerance;
    }

    std::vector<GeometryUtils::Point2i> circlePoints(
        int centerX, int centerY, int radius)
    {
        std::vector<GeometryUtils::Point2i> points;
        const int offsets[][2] = {
            { radius, 0 }, { -radius, 0 }, { 0, radius }, { 0, -radius },
            { radius * 3 / 5, radius * 4 / 5 },
            { -radius * 3 / 5, radius * 4 / 5 },
            { radius * 3 / 5, -radius * 4 / 5 },
            { -radius * 3 / 5, -radius * 4 / 5 }
        };

        for (std::size_t index = 0;
            index < sizeof(offsets) / sizeof(offsets[0]); ++index) {
            GeometryUtils::Point2i point = {
                centerX + offsets[index][0],
                centerY + offsets[index][1]
            };
            points.push_back(point);
        }
        return points;
    }

    void testGridResize()
    {
        GridModel grid;
        expect(grid.points().size() == 400, "grid contains 400 points");
        expect(grid.resize(400, 300), "initial grid resize updates coordinates");
        expect(grid.spacing() == 15, "spacing follows the smaller canvas dimension");

        const std::vector<GridModel::GridPoint>& points = grid.points();
        expect(points[0].x == 57 && points[0].y == 7,
            "400x300 grid is centered at its first point");
        expect(points[19].x == 342 && points[19].y == 7,
            "400x300 grid has equal horizontal spacing");
        expect(points[380].x == 57 && points[380].y == 292,
            "400x300 grid has equal vertical spacing");
        expect(points[399].x == 342 && points[399].y == 292,
            "400x300 grid has the expected last point");

        expect(grid.resize(800, 600), "resizing recalculates grid coordinates");
        expect(grid.spacing() == 30, "resized grid spacing is recalculated");
        expect(points[0].x == 115 && points[0].y == 15
            && points[399].x == 685 && points[399].y == 585,
            "resized grid remains centered");
        expect(!grid.resize(800, 600), "same-size resize does not recalculate");

        grid.resize(10, 15);
        GridModel::GridPoint nearestPoint = { 0, 0, 0, 0, false };
        double distance = 0.0;
        expect(grid.spacing() == 0
            && !grid.findNearestPoint(5, 5, nearestPoint, distance),
            "zero-spacing grid safely rejects point selection");
    }

    void testCircleFit(int centerX, int centerY, int radius,
        double tolerance, const char* description)
    {
        const std::vector<GeometryUtils::Point2i> points =
            circlePoints(centerX, centerY, radius);
        const CircleFitResult result = CircleFitter::fit(points);
        expect(result.success, description);
        if (!result.success) {
            std::cerr << "  Fitter error: " << result.errorMessage << '\n';
            return;
        }
        expect(near(result.centerX, centerX, tolerance),
            "fitted center X is within tolerance");
        expect(near(result.centerY, centerY, tolerance),
            "fitted center Y is within tolerance");
        expect(near(result.radius, radius, tolerance),
            "fitted radius is within tolerance");
    }

    void testCollinearInput()
    {
        std::vector<GeometryUtils::Point2i> points;
        for (int x = 0; x < 4; ++x) {
            GeometryUtils::Point2i point = { x, 2 * x + 1 };
            points.push_back(point);
        }
        const CircleFitResult result = CircleFitter::fit(points);
        expect(!result.success && !result.errorMessage.empty(),
            "collinear input is rejected with an error");
    }
}

int main()
{
    testGridResize();
    testCircleFit(100, -50, 5, 1e-7,
        "small exact circle fit succeeds");
    testCircleFit(123456789, -987654321, 1000, 1e-4,
        "large translated exact circle fit succeeds");
    testCollinearInput();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed.\n";
        return 1;
    }
    std::cout << "All geometry tests passed.\n";
    return 0;
}
