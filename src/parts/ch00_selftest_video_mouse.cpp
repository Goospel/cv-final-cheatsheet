// Self-test for answers/p_video_mouse_mosaic.cpp (includes the real answer file).
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <cassert>
#include <iostream>
using namespace cv;
using namespace std;

// 진짜 답안 파일을 그대로 끌어와 검사한다 (복사본이 어긋날 일이 없게)
#define main answer_main
#include "../answers/p_video_mouse_mosaic.cpp"
#undef main

int main()
{
    Mat frame = imread("lenna.bmp", IMREAD_COLOR);
    if (frame.empty()) { cerr << "Image load failed!" << endl; return -1; }
    Mat before = frame.clone();

    // ROI 없음 -> 그대로.
    Mat out0 = processFrame(frame, Rect(), 10);
    assert(norm(out0, frame, NORM_INF) == 0);

    // 일부가 영상 밖으로 나간 ROI -> 죽지 않고 안쪽만 처리, 원본 frame은 그대로.
    Rect r(400, 400, 300, 300);
    Mat out = processFrame(frame, r, 10);
    assert(norm(frame, before, NORM_INF) == 0);
    assert(out.size() == frame.size() && out.type() == frame.type());

    Rect inside = r & Rect(0, 0, frame.cols, frame.rows);
    Mat outside = Mat::ones(frame.size(), CV_8UC1) * 255;
    outside(inside).setTo(0);
    Mat diff; absdiff(out, frame, diff);
    Mat diffGray; cvtColor(diff, diffGray, COLOR_BGR2GRAY);
    assert(countNonZero(diffGray & outside) == 0);          // ROI 밖은 한 픽셀도 안 바뀜.
    assert(countNonZero(diffGray(inside)) > 0);              // ROI 안은 바뀜.

    // ROI 안은 10x10 칸마다 한 색 (모자이크)
    Mat blk = out(Rect(inside.x, inside.y, 10, 10));
    Mat blkGray; cvtColor(blk, blkGray, COLOR_BGR2GRAY);
    double mn, mx; minMaxLoc(blkGray, &mn, &mx);
    assert(mn == mx);

    // 넓이 0 ROI (클릭만 함) -> 그대로.
    assert(norm(processFrame(frame, Rect(50, 50, 0, 0), 10), frame, NORM_INF) == 0);

    // 블록(10)보다 작은 ROI, 음수 원점 ROI -> 죽지 않아야 한다 (mosaic의 max(1, ...) 보호)
    processFrame(frame, Rect(10, 10, 3, 3), 10);
    processFrame(frame, Rect(-50, -50, 100, 100), 10);

    cout << "video_mouse selftest OK" << endl;
    return 0;
}
