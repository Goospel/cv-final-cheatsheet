// 뼈대 3: 키보드로 값 증가/감소/리셋, 현재 값을 화면에 putText
// 예시는 밝기: '+' 증가, '-' 감소, r/R 원래대로, ESC 종료.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
using namespace cv;
using namespace std;

int main()
{
    Mat src = imread("lenna.bmp", IMREAD_GRAYSCALE);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }

    int value = 0;   // 키로 바꾸는 값 (루프 밖에 두어야 계속 유지된다)
    while (true) {
        // 현재 값으로 결과 만들기 (Mat + Scalar는 0~255로 자동 포화)
        Mat dst = src + Scalar(value);

        // 현재 값 표시는 결과 복사본에 (결과 자체를 저장할 땐 글자가 안 들어가게)
        Mat view = dst.clone();
        putText(view, format("value = %d", value), Point(10, 30), FONT_HERSHEY_SIMPLEX, 1, Scalar(255), 2);
        imshow("dst", view);

        int key = waitKey(0);                            // 동영상이면 waitKey(delay)
        if (key == 27) break;                            // ESC
        else if (key == '+' || key == '=') value += 10;  // '='는 Shift 없이 누른 '+'
        else if (key == '-') value -= 10;
        else if (key == 'r' || key == 'R') value = 0;    // 리셋.
        else if (key == 's' || key == 'S') imwrite("result.bmp", dst);
    }
    return 0;
}
