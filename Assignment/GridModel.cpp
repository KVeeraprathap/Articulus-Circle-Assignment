#include "GridModel.h"
#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

GridModel::GridModel()
: _width(0)
, _height(0)
, _spacing(0)
{
    _points.reserve(RowCount * ColumnCount);

    for (int row = 0; row < RowCount; ++row) {
        for (int column = 0; column < ColumnCount; ++column) {
            GridPoint point;
            point.row = row;
            point.column = column;
            point.x = 0;
            point.y = 0;
            point.selected = false;
            _points.push_back(point);
        }
    }
}

bool GridModel::resize(unsigned int width, unsigned int height)
{
    if (width == _width && height == _height) {
        return false;
    }

    _width = width;
    _height = height;

    const unsigned int horizontalSpacing = width / ColumnCount;
    const unsigned int verticalSpacing = height / RowCount;
    _spacing = (std::min)(horizontalSpacing, verticalSpacing);
    const int gridWidth = (ColumnCount - 1) * static_cast<int>(_spacing);
    const int gridHeight = (RowCount - 1) * static_cast<int>(_spacing);
    const int startX = (static_cast<int>(width) - gridWidth) / 2;
    const int startY = (static_cast<int>(height) - gridHeight) / 2;

    for (std::vector<GridPoint>::iterator point = _points.begin();
        point != _points.end(); ++point) {
        point->x = startX + point->column * static_cast<int>(_spacing);
        point->y = startY + point->row * static_cast<int>(_spacing);
    }

    return true;
}

void GridModel::clearSelection()
{
    for (std::vector<GridPoint>::iterator point = _points.begin();
        point != _points.end(); ++point) {
        point->selected = false;
    }
}

void GridModel::setSelectedIndices(const std::vector<std::size_t>& indices)
{
    for (std::size_t i = 0; i < indices.size(); ++i) {
        if (indices[i] >= _points.size()) {
            throw std::out_of_range("Grid point index is out of range.");
        }
    }

    clearSelection();
    for (std::size_t i = 0; i < indices.size(); ++i) {
        _points[indices[i]].selected = true;
    }
}

void GridModel::toggleSelection(int row, int column)
{
    if (row < 0 || row >= RowCount || column < 0 || column >= ColumnCount) {
        throw std::out_of_range("Grid point coordinates are out of range.");
    }

    const std::size_t index =
        static_cast<std::size_t>(row * ColumnCount + column);
    if (index >= _points.size()) {
        throw std::out_of_range("Grid point index is out of range.");
    }

    _points[index].selected = !_points[index].selected;
}

const std::vector<GridModel::GridPoint>& GridModel::points() const
{
    return _points;
}

bool GridModel::findNearestPoint(int screenX, int screenY, GridPoint& nearestPoint,
    double& distance) const
{
    if (_width == 0 || _height == 0 || _spacing == 0 || _points.empty()
        || screenX < 0 || screenY < 0
        || static_cast<unsigned int>(screenX) >= _width
        || static_cast<unsigned int>(screenY) >= _height) {
        return false;
    }

    const GeometryUtils::Point2i mousePoint =
        GeometryUtils::toOpenGL(screenX, screenY, _height);
    const GeometryUtils::Point2i firstPoint =
        GeometryUtils::toOpenGL(_points.front().x, _points.front().y, _height);
    const GeometryUtils::Point2i lastPoint =
        GeometryUtils::toOpenGL(_points.back().x, _points.back().y, _height);

    if (mousePoint.x < firstPoint.x || mousePoint.x > lastPoint.x
        || mousePoint.y > firstPoint.y || mousePoint.y < lastPoint.y) {
        return false;
    }

    std::size_t nearestIndex = _points.size();
    double nearestDistanceSquared = 0.0;
    for (std::size_t i = 0; i < _points.size(); ++i) {
        const GeometryUtils::Point2i candidate =
            GeometryUtils::toOpenGL(_points[i].x, _points[i].y, _height);
        const double candidateDistanceSquared =
            GeometryUtils::squaredDistance(mousePoint, candidate);
        if (nearestIndex == _points.size()
            || candidateDistanceSquared < nearestDistanceSquared) {
            nearestIndex = i;
            nearestDistanceSquared = candidateDistanceSquared;
        }
    }

    const double spacing = static_cast<double>(_spacing);
    const double selectionThresholdSquared = spacing * spacing / 2.0;
    if (nearestIndex == _points.size()
        || nearestDistanceSquared > selectionThresholdSquared) {
        return false;
    }

    nearestPoint = _points[nearestIndex];
    const GeometryUtils::Point2i nearestOpenGLPoint =
        GeometryUtils::toOpenGL(nearestPoint.x, nearestPoint.y, _height);
    distance = GeometryUtils::distance(mousePoint, nearestOpenGLPoint);
    return true;
}

unsigned int GridModel::spacing() const
{
    return _spacing;
}
