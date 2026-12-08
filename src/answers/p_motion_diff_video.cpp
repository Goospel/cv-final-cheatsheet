/* 예상 문제: 동영상에서 움직인 부분 표시하기 (6장 absdiff 차영상 + 트랙바 + 동영상 저장)
   (1) stopwatch.avi 를 원래 속도로 재생한다.
   (2) 지금 프레임과 바로 앞 프레임을 그레이스케일로 바꿔 차영상(absdiff)을 구한다.
   (3) 차이가 임계값보다 큰 픽셀을 원본 프레임 위에 빨간색으로 칠한다.
   (4) 임계값은 트랙바(0 ~ 100, 처음 30)로 조절하고, 움직인 픽셀 비율(%)을 화면에 표시한다.
   (5) 빨간색이 칠해진 결과를 motion.avi 로 저장한다 (입력과 같은 크기, 같은 fps). ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

int gThresh = 30;   // 트랙바 콜백이 바꾸는 전역 값.

// (4) 트랙바를 움직이면 호출: pos = 트랙바 위치.
void onThresh(int pos, void*) { gThresh = pos; }

// (2)(3) 앞 프레임과 차이가 th 보다 큰 픽셀 = 255 인 마스크.
Mat motionMask(const Mat& prevGray, const Mat& gray, int th)
{
    Mat diff;
    absdiff(prevGray, gray, diff);
    return diff > th;   // 비교 연산 결과는 0 / 255 인 CV_8U 영상.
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

    // (5) 같은 크기, 같은 fps 로 저장 준비.
    VideoWriter writer("motion.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, size);
    if (!writer.isOpened()) { cerr << "VideoWriter open failed!" << endl; return -1; }

    // (4) 트랙바 (값 포인터는 nullptr: 포인터 방식은 deprecated 경고가 뜬다, 값은 콜백에서 받는다).
    namedWindow("motion");
    createTrackbar("threshold", "motion", nullptr, 100, onThresh);
    setTrackbarPos("threshold", "motion", 30);   // 처음 위치.

    Mat frame, gray, prevGray;
    while (true) {
        cap >> frame;
        if (frame.empty()) break;
        cvtColor(frame, gray, COLOR_BGR2GRAY);
        if (prevGray.empty()) gray.copyTo(prevGray);   // 첫 프레임은 자기 자신과 비교.

        // (2)(3) 움직인 픽셀만 빨간색.
        Mat mask = motionMask(prevGray, gray, gThresh);
        Mat out = frame.clone();
        out.setTo(Scalar(0, 0, 255), mask);
        writer << out;   // 저장은 글자 없는 결과.

        // (4) 움직인 비율 표시 (보기용 복사본에만).
        double ratio = 100.0 * countNonZero(mask) / mask.total();
        Mat view = out.clone();
        putText(view, cv::format("th=%d  moved=%.1f%%", gThresh, ratio), Point(10, 30),
            FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 255), 2);
        imshow("motion", view);

        gray.copyTo(prevGray);   // 다음 비교용으로 지금 프레임을 보관.
        if (waitKey(delay) == 27) break;   // ESC
    }
    cout << "Saved motion.avi" << endl;
    destroyAllWindows();
    return 0;
}
