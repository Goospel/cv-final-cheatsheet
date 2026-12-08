/* 예상 문제: 키보드로 필터를 바꿔 가며 동영상 저장하기 (7장 filter2D 엠보싱·샤프닝 + 블러)
   (1) stopwatch.avi 를 원래 속도로 재생한다.
   (2) 숫자 키로 필터를 바꾼다: '1' 원본, '2' 엠보싱, '3' 샤프닝, '4' 가우시안 블러(sigma 3), '5' 미디안(5).
   (3) 엠보싱과 샤프닝은 3x3 마스크를 직접 만들어 filter2D 로 적용한다 (엠보싱은 128 을 더해 회색 바탕).
   (4) 지금 필터 이름을 화면에 표시하고, 스페이스 키: 일시정지 / 다시 재생.
   (5) 필터가 적용된 프레임을 filtered.avi 로 저장한다 (입력과 같은 크기, 같은 fps). ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

// (2)(3) mode 번호에 맞는 필터 적용. 결과는 입력과 같은 크기·타입.
Mat applyFilter(const Mat& src, int mode)
{
    Mat dst;
    if (mode == 2) {
        float e[] = { -1, -1, 0,
                      -1,  0, 1,
                       0,  1, 1 };
        filter2D(src, dst, -1, Mat(3, 3, CV_32FC1, e), Point(-1, -1), 128);   // delta 128 = 회색 바탕.
    }
    else if (mode == 3) {
        float s[] = {  0, -1,  0,
                      -1,  5, -1,
                       0, -1,  0 };
        filter2D(src, dst, -1, Mat(3, 3, CV_32FC1, s));
    }
    else if (mode == 4) GaussianBlur(src, dst, Size(), 3);
    else if (mode == 5) medianBlur(src, dst, 5);
    else dst = src.clone();   // 1 = 원본.
    return dst;
}

int main()
{
    // (1) 동영상 열기 + fps (0 이 나오면 30 으로).
    VideoCapture cap("stopwatch.avi");
    if (!cap.isOpened()) { cerr << "Video open failed!" << endl; return -1; }
    double fps = cap.get(CAP_PROP_FPS);
    if (fps <= 0) fps = 30;
    int delay = cvRound(1000 / fps);
    Size size((int)cap.get(CAP_PROP_FRAME_WIDTH), (int)cap.get(CAP_PROP_FRAME_HEIGHT));

    // (5) 저장 준비.
    VideoWriter writer("filtered.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, size);
    if (!writer.isOpened()) { cerr << "VideoWriter open failed!" << endl; return -1; }

    const char* names[] = { "", "original", "emboss", "sharpen", "gaussian", "median" };
    int mode = 1;
    bool paused = false;
    Mat frame, out;

    while (true) {
        if (!paused) {
            cap >> frame;
            if (frame.empty()) break;
            out = applyFilter(frame, mode);
            writer << out;   // 일시정지 중에는 저장하지 않는다 (같은 프레임이 반복 저장되지 않게).
        }
        else out = applyFilter(frame, mode);   // 멈춘 화면에서도 필터를 바꿔 볼 수 있게.

        // (4) 필터 이름 표시 (보기용 복사본에만).
        Mat view = out.clone();
        putText(view, names[mode], Point(10, 30), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 0, 255), 2);
        imshow("filter", view);

        int key = waitKey(delay);
        if (key == 27) break;   // ESC
        if (key >= '1' && key <= '5') mode = key - '0';   // (2)
        else if (key == ' ') paused = !paused;           // (4)
    }
    cout << "Saved filtered.avi" << endl;
    destroyAllWindows();
    return 0;
}
