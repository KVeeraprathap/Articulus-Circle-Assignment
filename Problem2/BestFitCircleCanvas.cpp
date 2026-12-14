#include "BestFitCircleCanvas.h"
#include <cstdlib>

BestFitCircleCanvas::BestFitCircleCanvas()
: _grid()
, _fitResult()
, _errorMessage()
{
}

BestFitCircleCanvas::~BestFitCircleCanvas()
{
}

void BestFitCircleCanvas::display()
{
    _grid.resize(_width, _height);
    clear();

    const std::vector<GridModel::GridPoint>& points = _grid.points();
    for (std::vector<GridModel::GridPoint>::const_iterator point = points.begin();
        point != points.end(); ++point) {
        if (point->selected) {
            drawPoint(point->x, point->y, 0, 0, 255);
        }
        else {
            drawPoint(point->x, point->y, 127, 127, 127);
        }
    }

    if (_fitResult.success) {
        glLineWidth(2.0f);
        drawCircle(static_cast<GLfloat>(_fitResult.centerX),
            static_cast<GLfloat>(_fitResult.centerY),
            static_cast<GLfloat>(_fitResult.radius), 255, 0, 0);
        glLineWidth(1.3f);
    }

    drawErrorMessage();
    swapBuffers();
}

void BestFitCircleCanvas::onKeyboard(unsigned char key, int, int)
{
    switch (key) {
    case 'g':
    case 'G':
        fitCircle();
        break;
    case 'c':
    case 'C':
        reset();
        break;
    case 27:
        std::exit(0);
        break;
    default:
        break;
    }

    refresh();
}

void BestFitCircleCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    _grid.resize(_width, _height);

    GridModel::GridPoint nearestPoint;
    double distance = 0.0;
    const bool foundPoint = _grid.findNearestPoint(x, y, nearestPoint, distance);
    static_cast<void>(distance);
    if (foundPoint) {
        _grid.toggleSelection(nearestPoint.row, nearestPoint.column);
        _fitResult = CircleFitResult();
        _errorMessage.clear();
    }

    refresh();
}

void BestFitCircleCanvas::fitCircle()
{
    _fitResult = CircleFitResult();
    _errorMessage.clear();

    std::vector<GeometryUtils::Point2i> selectedPoints;
    const std::vector<GridModel::GridPoint>& points = _grid.points();
    for (std::vector<GridModel::GridPoint>::const_iterator point = points.begin();
        point != points.end(); ++point) {
        if (point->selected) {
            GeometryUtils::Point2i selectedPoint = { point->x, point->y };
            selectedPoints.push_back(selectedPoint);
        }
    }

    _fitResult = CircleFitter::fit(selectedPoints);
    if (!_fitResult.success) {
        _errorMessage = _fitResult.errorMessage;
        if (_errorMessage.empty()) {
            _errorMessage = "Circle fitting failed.";
        }
    }
}

void BestFitCircleCanvas::reset()
{
    _grid.clearSelection();
    _fitResult = CircleFitResult();
    _errorMessage.clear();
}

void BestFitCircleCanvas::drawErrorMessage() const
{
    const int margin = 8;
    const int usableWidth = static_cast<int>(_width) - margin * 2;
    if (_errorMessage.empty() || _height < 20 || usableWidth <= 0) {
        return;
    }

    const int lineSpacing = 16;
    int lineY = static_cast<int>(_height) - 18;
    int lineWidth = 0;
    void* font = GLUT_BITMAP_8_BY_13;

    glColor3ub(200, 0, 0);
    glRasterPos2i(margin, lineY);

    std::string::size_type position = 0;
    while (position < _errorMessage.size()) {
        while (position < _errorMessage.size()
            && _errorMessage[position] == ' ') {
            ++position;
        }
        if (position == _errorMessage.size()) {
            break;
        }

        const std::string::size_type nextSpace =
            _errorMessage.find(' ', position);
        const std::string::size_type wordEnd =
            nextSpace == std::string::npos ? _errorMessage.size() : nextSpace;
        int wordWidth = 0;
        for (std::string::size_type index = position; index < wordEnd; ++index) {
            wordWidth += glutBitmapWidth(font,
                static_cast<unsigned char>(_errorMessage[index]));
        }

        const int spaceWidth = lineWidth == 0
            ? 0 : glutBitmapWidth(font, ' ');
        if (lineWidth > 0 && lineWidth + spaceWidth + wordWidth > usableWidth) {
            lineY -= lineSpacing;
            if (lineY < 13) {
                return;
            }
            glRasterPos2i(margin, lineY);
            lineWidth = 0;
        }
        else if (lineWidth > 0) {
            glutBitmapCharacter(font, ' ');
            lineWidth += spaceWidth;
        }

        for (std::string::size_type index = position; index < wordEnd; ++index) {
            const unsigned char character =
                static_cast<unsigned char>(_errorMessage[index]);
            const int characterWidth = glutBitmapWidth(font, character);
            if (lineWidth > 0 && lineWidth + characterWidth > usableWidth) {
                lineY -= lineSpacing;
                if (lineY < 13) {
                    return;
                }
                glRasterPos2i(margin, lineY);
                lineWidth = 0;
            }
            glutBitmapCharacter(font, character);
            lineWidth += characterWidth;
        }
        position = wordEnd;
    }
}
