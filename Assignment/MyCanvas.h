#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "GridModel.h"

class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    struct CircleData
    {
        CircleData()
        : centerX(0)
        , centerY(0)
        , radius(0.0)
        , valid(false)
        {
        }

        void clear()
        {
            centerX = 0;
            centerY = 0;
            radius = 0.0;
            valid = false;
        }

        int centerX;
        int centerY;
        double radius;
        bool valid;
    };

    void updatePreviewCircle(int x, int y);
    void rasterizeCircle();
    void calculateInnerOuterCircles();

    GridModel _grid;
    bool _isDragging;
    int _currentMouseX;
    int _currentMouseY;
    CircleData _previewCircle;
    CircleData _finalizedCircle;
    CircleData _innerCircle;
    CircleData _outerCircle;
};

#endif // MyCanvas_h
