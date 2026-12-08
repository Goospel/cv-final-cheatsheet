// 뼈대 2: 동영상 프레임 단위 재생 + 같은 크기·fps로 output.avi 저장, ESC 종료.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
using namespace cv;
using namespace std;

int main()
{
    VideoCapture cap("stopwatch.avi");   // 카메라면 VideoCapture cap(0);
    if (!cap.isOpened()) { cerr << "Video open failed!" << endl; return -1; }

    // 입력과 같은 크기·fps
    int w = cvRound(cap.get(CAP_PROP_FRAME_WIDTH));
    int h = cvRound(cap.get(CAP_PROP_FRAME_HEIGHT));
    double fps = cap.get(CAP_PROP_FPS);
    if (fps <= 0) fps = 30;                              // 카메라 등 fps를 못 읽는 경우.
    int delay = cvRound(1000 / fps);

    // 저장: 코덱 MJPG, 크기는 반드시 실제로 쓰는 프레임과 같게.
    // 그레이 프레임을 저장하려면 마지막 인자 isColor = false 를 추가한다.
    VideoWriter writer("output.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, Size(w, h));
    if (!writer.isOpened()) { cerr << "VideoWriter open failed!" << endl; return -1; }

    Mat frame;
    while (true) {
        cap >> frame;
        if (frame.empty()) break;                        // 영상 끝.

        // 여기서 처리 ------------------------------
        Mat dst = frame.clone();
        // ------------------------------------------

        writer << dst;                                   // 처리한 프레임 저장.
        imshow("frame", frame);
        imshow("dst", dst);

        int key = waitKey(delay);
        if (key == 27) break;                            // ESC
    }
    return 0;   // cap, writer는 자동으로 닫힌다.
}
