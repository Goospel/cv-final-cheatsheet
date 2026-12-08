// Self-test for answers p9 ~ p12 (includes the real answer files).
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <cassert>
#include <iostream>
using namespace cv;
using namespace std;

#define main main_p9
#include "../answers/p_mask_paste_click.cpp"
#undef main
#define main main_p10
#include "../answers/p_motion_diff_video.cpp"
#undef main
#define main main_p11
#include "../answers/p_bc_trackbar_hist.cpp"
#undef main
#define main main_p12
#include "../answers/p_filter_keys_video.cpp"
#undef main

static int countGreen(const Mat& img)
{
    Mat m;
    inRange(img, Scalar(0, 255, 0), Scalar(0, 255, 0), m);
    return countNonZero(m);
}

int main()
{
    // ---- p9 pasteObject: obj 20x10, mask = right half only.
    Mat obj(10, 20, CV_8UC3, Scalar(0, 255, 0));
    Mat mask = Mat::zeros(10, 20, CV_8UC1);
    mask(Rect(10, 0, 10, 10)).setTo(255);

    Mat dst = Mat::zeros(100, 100, CV_8UC3);
    pasteObject(dst, obj, mask, Point(50, 50));
    assert(countGreen(dst) == 100);                              // only mask pixels copied.
    assert(countGreen(dst(Rect(50, 45, 10, 10))) == 100);        // right half lands right of center.

    dst.setTo(0);
    pasteObject(dst, obj, mask, Point(0, 0));                    // top-left corner: partly outside.
    assert(countGreen(dst) == 50 && countGreen(dst(Rect(0, 0, 10, 5))) == 50);

    dst.setTo(0);
    pasteObject(dst, obj, mask, Point(99, 99));                  // bottom-right corner.
    assert(countGreen(dst) == 6);

    dst.setTo(0);
    pasteObject(dst, obj, mask, Point(-100, -100));              // fully outside: no change, no crash.
    pasteObject(dst, obj, mask, Point(500, 50));
    assert(countGreen(dst) == 0);

    Mat planeMask = imread("mask_plane.bmp", IMREAD_GRAYSCALE);
    if (planeMask.empty()) { cerr << "Image load failed!" << endl; return -1; }
    Rect box = boundingRect(planeMask > 128);
    assert(box.area() > 0 && box.area() < planeMask.cols * planeMask.rows);

    // ---- p10 motionMask: strictly greater than th, both directions.
    Mat prev = Mat::zeros(4, 4, CV_8UC1), cur = Mat::zeros(4, 4, CV_8UC1);
    cur.at<uchar>(0, 0) = 50;   // moved.
    cur.at<uchar>(0, 1) = 31;   // moved (31 > 30).
    cur.at<uchar>(0, 2) = 30;   // not moved (30 is not > 30).
    prev.at<uchar>(1, 0) = 200; cur.at<uchar>(1, 0) = 100;   // got darker: moved.
    Mat mm = motionMask(prev, cur, 30);
    assert(mm.type() == CV_8UC1 && countNonZero(mm) == 3);
    assert(mm.at<uchar>(0, 0) == 255 && mm.at<uchar>(0, 2) == 0 && mm.at<uchar>(1, 0) == 255);
    assert(countNonZero(motionMask(cur, cur, 0)) == 0);

    // ---- p11 brightContrast + histImage.
    Mat px(1, 4, CV_8UC1);
    px.at<uchar>(0, 0) = 128; px.at<uchar>(0, 1) = 200; px.at<uchar>(0, 2) = 10; px.at<uchar>(0, 3) = 100;
    Mat bc = brightContrast(px, 0, 1.0);
    assert(bc.at<uchar>(0, 0) == 128 && bc.at<uchar>(0, 1) == 255 && bc.at<uchar>(0, 2) == 0 && bc.at<uchar>(0, 3) == 72);
    assert(brightContrast(px, 50, 0.0).at<uchar>(0, 3) == 150);
    assert(brightContrast(px, -100, 0.0).at<uchar>(0, 2) == 0);

    Mat lenna = imread("lenna.bmp", IMREAD_GRAYSCALE);
    if (lenna.empty()) { cerr << "Image load failed!" << endl; return -1; }
    assert(norm(brightContrast(lenna, 0, 0.0), lenna, NORM_INF) == 0);   // start values = original.
    Mat flat = brightContrast(lenna, 0, -1.0);                           // alpha -1 -> all 128.
    double mn, mx; minMaxLoc(flat, &mn, &mx);
    assert(mn == 128 && mx == 128);

    Mat h = histImage(flat);
    assert(h.rows == 100 && h.cols == 256);
    assert(countNonZero(h.col(128)) == 0);     // the only bin is full height (black).
    assert(countNonZero(h.col(0)) == 100);     // empty bin stays white.

    // ---- p12 applyFilter on a flat color image.
    Mat gray100(50, 60, CV_8UC3, Scalar(100, 100, 100));
    for (int m = 1; m <= 5; m++) {
        Mat f = applyFilter(gray100, m);
        assert(f.size() == gray100.size() && f.type() == gray100.type());
    }
    assert(norm(applyFilter(gray100, 1), gray100, NORM_INF) == 0);
    assert(norm(applyFilter(gray100, 2), Mat(gray100.size(), CV_8UC3, Scalar(128, 128, 128)), NORM_INF) == 0);   // emboss: sum 0 + 128.
    assert(norm(applyFilter(gray100, 3), gray100, NORM_INF) == 0);   // sharpen keeps flat areas.
    Mat lennaC = imread("lenna.bmp", IMREAD_COLOR);
    assert(norm(applyFilter(lennaC, 3), lennaC, NORM_INF) > 0);

    cout << "p9-p12 selftest OK" << endl;
    return 0;
}
