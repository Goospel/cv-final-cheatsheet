// 뼈대 5: 트랙바 — 값은 전역 int, 트랙바 콜백에서 결과를 다시 그린다.
// 예시는 밝기(-100~+100). ESC 종료.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
using namespace cv;
using namespace std;

Mat src;            // 콜백에서 쓰는 영상은 전역으로.
int brightness = 0; // 트랙바 값 (콜백이 갱신)

// 결과를 다시 계산해서 표시.
void redraw()
{
    Mat dst = src + Scalar(brightness);                  // 0~255 자동 포화.
    imshow("dst", dst);
}

// 트랙바를 움직이면 호출: pos = 트랙바 위치(0~200)
void onBrightness(int pos, void*)
{
    brightness = pos - 100;                              // 트랙바는 0부터라 음수는 이렇게 옮긴다.
    redraw();
}

int main()
{
    src = imread("lenna.bmp", IMREAD_GRAYSCALE);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }

    namedWindow("dst");                                  // 트랙바를 붙일 창을 먼저 만든다.
    // 값 포인터는 nullptr (4.x에서 포인터 방식은 deprecated 경고), 값은 콜백에서 받는다.
    createTrackbar("brightness", "dst", nullptr, 200, onBrightness);
    setTrackbarPos("brightness", "dst", 100);            // 초기 위치 = 가운데(밝기 0)
    onBrightness(100, 0);                                // 첫 화면 그리기.

    while (true) {
        int key = waitKey(0);
        if (key == 27) break;                            // ESC
    }
    return 0;
}
