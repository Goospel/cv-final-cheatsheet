// Self-test for answers/p_magnifier_mouse.cpp (includes the real answer file).
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <cassert>
#include <iostream>
using namespace cv;
using namespace std;

#define main main_p13
#include "../answers/p_magnifier_mouse.cpp"
#undef main

int main()
{
    Size img(512, 512);
    Rect all(Point(0, 0), img);
    assert(zoomRect(Point(256, 256), 80, img) == Rect(216, 216, 80, 80));
    assert(zoomRect(Point(0, 0), 80, img) == Rect(0, 0, 80, 80));          // pushed inside.
    assert(zoomRect(Point(511, 511), 80, img) == Rect(432, 432, 80, 80));
    assert(zoomRect(Point(-1, -1), 80, img) == Rect(0, 0, 80, 80));        // cursor left the window.
    assert(zoomRect(Point(600, 10), 80, img) == Rect(432, 0, 80, 80));
    assert(zoomRect(Point(10, 10), 80, Size(50, 30)) == Rect(0, 0, 50, 30));   // image smaller than box.

    for (int y = -20; y < 540; y += 7)
        for (int x = -20; x < 540; x += 7) {
            Rect r = zoomRect(Point(x, y), 80, img);
            assert((r & all) == r && r.width == 80 && r.height == 80);
        }

    Mat src = imread("lenna.bmp", IMREAD_COLOR);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }
    Mat zoom;
    resize(src(zoomRect(Point(5, 5), 80, src.size())), zoom, Size(), 4, 4, INTER_NEAREST);
    assert(zoom.size() == Size(320, 320));

    cout << "p13 selftest OK" << endl;
    return 0;
}
