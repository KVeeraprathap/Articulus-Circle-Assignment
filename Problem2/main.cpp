#include "BestFitCircleCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    BestFitCircleCanvas* canvas = new BestFitCircleCanvas();
    canvas->create(400, 400, "Best-Fit Circle");
    glutMainLoop();
    return 0;
}
