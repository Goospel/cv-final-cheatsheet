// Self-test for answers/p_video_mouse_mosaic.cpp: processFrame must be a verbatim copy of the answer's.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <cassert>
#include <iostream>
using namespace cv;
using namespace std;

// 7장 부품 ch07-mosaic 그대로: roi를 block 크기 칸으로 모자이크.
void mosaic(Mat roi, int block)   // Mat을 값으로 받아도 img(rect)와 데이터를 공유하므로 원본에 반영됨.
{
    Mat small;
    resize(roi, small, Size(max(1, roi.cols / block), max(1, roi.rows / block)), 0, 0, INTER_AREA);
    resize(small, roi, roi.size(), 0, 0, INTER_NEAREST);   // 같은 크기로 다시 키우면 roi에 그대로 써짐.
}

// (3) 한 프레임 처리: 원본은 두고 복사본에서 영상 안으로 자른 ROI만 모자이크.
Mat processFrame(const Mat& frame, Rect r, int block)
{
    Mat out = frame.clone();
    r &= Rect(0, 0, frame.cols, frame.rows);   // 영상 밖으로 나간 부분은 잘라냄.
    if (r.area() > 0) mosaic(out(r), block);
    return out;
}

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

    cout << "video_mouse selftest OK" << endl;
    return 0;
}
