#ifndef BestFitCircleCanvas_h
#define BestFitCircleCanvas_h

#include "Canvas.h"
#include "CircleFitter.h"
#include "GridModel.h"
#include <string>

class BestFitCircleCanvas : public Canvas
{
public:
    BestFitCircleCanvas();
    virtual ~BestFitCircleCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void fitCircle();
    void reset();
    void drawErrorMessage() const;

    GridModel _grid;
    CircleFitResult _fitResult;
    std::string _errorMessage;
};

#endif // BestFitCircleCanvas_h
