#ifndef GridModel_h
#define GridModel_h

#include <cstddef>
#include <vector>

class GridModel
{
public:
    enum { RowCount = 20, ColumnCount = 20 };

    struct GridPoint
    {
        int row;
        int column;
        int x;
        int y;
        bool selected;
    };

    GridModel();
    bool resize(unsigned int width, unsigned int height);
    void clearSelection();
    void setSelectedIndices(const std::vector<std::size_t>& indices);
    void toggleSelection(int row, int column);
    const std::vector<GridPoint>& points() const;
    bool findNearestPoint(int screenX, int screenY, GridPoint& nearestPoint,
        double& distance) const;
    unsigned int spacing() const;

private:
    unsigned int _width;
    unsigned int _height;
    unsigned int _spacing;
    std::vector<GridPoint> _points;
};

#endif // GridModel_h
