// 중간고사 2번: 동영상 명암비 조절 + 저장.
// 키: '+' 명암비 증가, '-' 명암비 감소, r/R 원래대로, ESC 종료  (문제가 정한 키로 바꿔 쓸 것)
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
using namespace cv;
using namespace std;

// (3) 명암비 조절: dst = (1+alpha)*src - 128*alpha  (alpha>0 대비 증가, alpha<0 대비 감소)
Mat applyContrast(const Mat& src, double alpha)
{
    Mat dst;
    src.convertTo(dst, -1, 1 + alpha, -128 * alpha);   // convertTo가 0~255로 자동 포화(saturate_cast)
    return dst;
}

int main()
{
    // (1) 동영상 열기.
    VideoCapture cap("stopwatch.avi");
    if (!cap.isOpened()) { cerr << "Video open failed!" << endl; return -1; }

    // (5) 입력과 같은 크기·fps로 저장할 VideoWriter 준비.
    int w = cvRound(cap.get(CAP_PROP_FRAME_WIDTH));
    int h = cvRound(cap.get(CAP_PROP_FRAME_HEIGHT));
    double fps = cap.get(CAP_PROP_FPS);
    if (fps <= 0) fps = 30;                              // fps를 못 읽는 영상 대비.
    VideoWriter writer("output.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, Size(w, h));
    if (!writer.isOpened()) { cerr << "VideoWriter open failed!" << endl; return -1; }
    int delay = cvRound(1000 / fps);                     // 원래 속도로 재생.

    int level = 0;   // (2) 명암비 단계: 0이면 원본, 한 단계 = alpha 0.1
    Mat frame;
    while (true) {
        // (1) 프레임 단위로 읽기 — 끝나면 종료.
        cap >> frame;
        if (frame.empty()) break;

        // (4) 현재 단계를 이후 모든 프레임에 적용 (level은 루프 밖 변수라 계속 유지된다)
        Mat dst = applyContrast(frame, level * 0.1);

        // (5) 처리된 프레임 저장 (frame과 같은 크기·같은 컬러)
        writer << dst;

        imshow("original", frame);
        imshow("contrast", dst);

        // (2) 키로 단계 증가/감소, (4) r/R로 원래 상태 복원.
        int key = waitKey(delay);
        if (key == 27) break;                            // ESC
        else if (key == '+' || key == '=') { level = min(level + 1, 20); cout << "level = " << level << endl; }
        else if (key == '-') { level = max(level - 1, -9); cout << "level = " << level << endl; }
        else if (key == 'r' || key == 'R') { level = 0; cout << "reset" << endl; }
    }
    // cap, writer는 main이 끝날 때 자동으로 닫힌다 (output.avi 완성)
    return 0;
}
