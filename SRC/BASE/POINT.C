#include "BASE/@BASE.H"

Point Point_New(int16_t _x, int16_t _y){
    Point point = {0};

    point.x = _x;
    point.y = _y;

    return point;
}