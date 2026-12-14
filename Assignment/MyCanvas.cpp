
#include "MyCanvas.h"
#include "CircleRasterizer.h"
#include "GeometryUtils.h"
#include <cstdlib>
#include <iostream>

MyCanvas::MyCanvas()
: _grid()
, _isDragging(false)
, _currentMouseX(0)
, _currentMouseY(0)
, _previewCircle()
, _finalizedCircle()
, _innerCircle()
, _outerCircle()
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::display()
{
    static const GLfloat normalLineWidth = 1.3f;
    static const GLfloat originalCircleLineWidth = 3.0f;
    static const GLfloat boundaryCircleLineWidth = 1.0f;

    const bool gridResized = _grid.resize(_width, _height);
    if (gridResized && _finalizedCircle.valid && !_isDragging) {
        rasterizeCircle();
    }

    // Clear the canvas
    clear();

    const std::vector<GridModel::GridPoint>& points = _grid.points();
    for (std::vector<GridModel::GridPoint>::const_iterator point = points.begin();
        point != points.end(); ++point) {
        if (!point->selected) {
            drawPoint(point->x, point->y, 127, 127, 127);
        }
    }

    if (_innerCircle.valid || _outerCircle.valid) {
        glLineWidth(boundaryCircleLineWidth);
        if (_innerCircle.valid) {
            drawCircle(_innerCircle.centerX, _innerCircle.centerY,
                static_cast<GLfloat>(_innerCircle.radius), 255, 0, 0);
        }
        if (_outerCircle.valid
            && (!_innerCircle.valid || _outerCircle.radius != _innerCircle.radius)) {
            drawCircle(_outerCircle.centerX, _outerCircle.centerY,
                static_cast<GLfloat>(_outerCircle.radius), 255, 0, 0);
        }
        glLineWidth(normalLineWidth);
    }

    const CircleData* circleToDraw = 0;
    if (_isDragging && _previewCircle.valid) {
        circleToDraw = &_previewCircle;
    }
    else if (_finalizedCircle.valid) {
        circleToDraw = &_finalizedCircle;
    }
    if (circleToDraw != 0) {
        glLineWidth(originalCircleLineWidth);
        drawCircle(circleToDraw->centerX, circleToDraw->centerY,
            static_cast<GLfloat>(circleToDraw->radius), 0, 0, 255);
        glLineWidth(normalLineWidth);
    }

    for (std::vector<GridModel::GridPoint>::const_iterator point = points.begin();
        point != points.end(); ++point) {
        if (point->selected) {
            drawPoint(point->x, point->y, 0, 0, 255);
        }
    }

    // Make changes appear on screen
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    // Process mouse button events.
    switch (button) {
    case GLUT_LEFT_BUTTON:
        std::cout << "Canvas::onMouseButton: " << state << ", " << x << ", " << y << std::endl;
        if (state == GLUT_DOWN) {
            _grid.resize(_width, _height);
            _grid.clearSelection();

            _previewCircle.clear();
            _finalizedCircle.clear();
            _previewCircle.centerX = x;
            _previewCircle.centerY = y;
            _currentMouseX = x;
            _currentMouseY = y;
            _isDragging = true;
            _innerCircle.clear();
            _outerCircle.clear();

            GridModel::GridPoint nearestPoint;
            double distance = 0.0;
            if (_grid.findNearestPoint(x, y, nearestPoint, distance)) {
                std::cout << "Nearest grid point: row " << nearestPoint.row
                    << ", column " << nearestPoint.column
                    << ", distance " << distance << std::endl;
            }
            else {
                std::cout << "Click is outside the grid or too far from a grid point."
                    << std::endl;
            }
        }
        else if (state == GLUT_UP) {
            if (_isDragging) {
                updatePreviewCircle(x, y);
                _isDragging = false;
                if (_previewCircle.valid) {
                    _finalizedCircle = _previewCircle;
                }
                _previewCircle.clear();
                rasterizeCircle();
            }
        }
        break;
    default:
        break;
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }

    updatePreviewCircle(x, y);
    refresh();
}

void MyCanvas::updatePreviewCircle(int x, int y)
{
    _currentMouseX = x;
    _currentMouseY = y;

    const GeometryUtils::Point2i center =
        GeometryUtils::toOpenGL(_previewCircle.centerX, _previewCircle.centerY, _height);
    const GeometryUtils::Point2i current =
        GeometryUtils::toOpenGL(_currentMouseX, _currentMouseY, _height);
    _previewCircle.radius = GeometryUtils::distance(center, current);
    _previewCircle.valid = _previewCircle.radius > 0.0;
}

void MyCanvas::rasterizeCircle()
{
    _grid.clearSelection();
    _innerCircle.clear();
    _outerCircle.clear();

    if (!_finalizedCircle.valid || _finalizedCircle.radius <= 0.0) {
        return;
    }

    _grid.resize(_width, _height);
    const std::vector<std::size_t> selectedIndices = CircleRasterizer::rasterize(
        _finalizedCircle.centerX,
        _finalizedCircle.centerY,
        _finalizedCircle.radius,
        _grid.spacing(),
        _grid.points());
    _grid.setSelectedIndices(selectedIndices);
    calculateInnerOuterCircles();
}

void MyCanvas::calculateInnerOuterCircles()
{
    _innerCircle.clear();
    _outerCircle.clear();

    const GeometryUtils::Point2i center = {
        _finalizedCircle.centerX,
        _finalizedCircle.centerY
    };
    const std::vector<GridModel::GridPoint>& points = _grid.points();
    bool hasSelectedPoint = false;
    double minimumDistance = 0.0;
    double maximumDistance = 0.0;

    for (std::vector<GridModel::GridPoint>::const_iterator point = points.begin();
        point != points.end(); ++point) {
        if (!point->selected) {
            continue;
        }

        const GeometryUtils::Point2i selectedPoint = { point->x, point->y };
        const double pointDistance = GeometryUtils::distance(center, selectedPoint);
        if (!hasSelectedPoint) {
            minimumDistance = pointDistance;
            maximumDistance = pointDistance;
            hasSelectedPoint = true;
        }
        else {
            if (pointDistance < minimumDistance) {
                minimumDistance = pointDistance;
            }
            if (pointDistance > maximumDistance) {
                maximumDistance = pointDistance;
            }
        }
    }

    if (!hasSelectedPoint) {
        return;
    }

    _innerCircle.centerX = _finalizedCircle.centerX;
    _innerCircle.centerY = _finalizedCircle.centerY;
    _innerCircle.radius = minimumDistance;
    _innerCircle.valid = true;

    _outerCircle.centerX = _finalizedCircle.centerX;
    _outerCircle.centerY = _finalizedCircle.centerY;
    _outerCircle.radius = maximumDistance;
    _outerCircle.valid = true;
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    // Process keyboard events.
    std::cout << "Canvas::onKeyboard: '" << key << "', " << x << ", " << y << std::endl;
    switch (key) {
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
    refresh();
}
