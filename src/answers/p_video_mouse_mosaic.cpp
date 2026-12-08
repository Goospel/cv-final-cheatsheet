/* 예상 문제: 동영상 재생 중 마우스로 고른 영역만 모자이크하여 새 동영상으로 저장하시오.
(1) 동영상 파일을 읽어 프레임 단위로 재생한다.
(2) 마우스 드래그로 사각형 영역을 지정한다. 드래그 중에도 사각형이 보이고 잔상이 없어야 한다.
(3) 버튼을 놓으면 영역을 Rect로 저장하고, 이후 모든 프레임의 그 영역을 모자이크한다.
(4) 새 영역을 고르면 교체한다. r/R 키는 모자이크 해제, 스페이스바는 일시정지/재생.
(5) 처리된 프레임을 입력과 같은 크기의 새 동영상으로 저장한다 (드래그 사각형은 저장하지 않는다).
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

// 핵심: 마우스 콜백은 좌표만 전역 변수에 적고, 그리기와 모자이크는 재생 루프가 매 프레임 한다.
// (정지 영상과 달리 프레임이 계속 바뀌므로 콜백에서 imshow 하면 바로 덮어써진다)
Rect roi;              // (3) 확정된 모자이크 영역.
Point startPt, curPt;  // 드래그 시작점, 현재 마우스 위치.
bool dragging = false;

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

void onMouse(int event, int x, int y, int, void*)
{
    if (event == EVENT_LBUTTONDOWN) {
        dragging = true;
        startPt = curPt = Point(x, y);
    }
    else if (event == EVENT_MOUSEMOVE && dragging) {
        curPt = Point(x, y);                    // (2) 위치만 기록, 그리기는 루프에서.
    }
    else if (event == EVENT_LBUTTONUP && dragging) {
        dragging = false;
        Rect r(startPt, Point(x, y));           // 어느 방향으로 드래그해도 OK.
        if (r.area() > 0) roi = r;              // (4) 새 영역으로 교체 (클릭만 하면 무시)
    }
}

int main()
{
    // (1) 동영상 열기.
    VideoCapture cap("stopwatch.avi");          // 웹캠이면 VideoCapture cap(0);
    if (!cap.isOpened()) { cerr << "Video open failed!" << endl; return -1; }

    int w = cvRound(cap.get(CAP_PROP_FRAME_WIDTH));
    int h = cvRound(cap.get(CAP_PROP_FRAME_HEIGHT));
    double fps = cap.get(CAP_PROP_FPS);
    if (fps <= 0) fps = 30;                     // 웹캠 등 fps를 못 읽는 경우.
    int delay = cvRound(1000 / fps);

    // (5) 입력과 같은 크기·fps로 저장 준비.
    VideoWriter writer("output.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, Size(w, h));
    if (!writer.isOpened()) { cerr << "VideoWriter open failed!" << endl; return -1; }

    namedWindow("video");                       // 콜백 등록 전에 창을 먼저 만든다.
    setMouseCallback("video", onMouse);

    Mat frame;
    bool paused = false;
    while (true) {
        // (1) 일시정지가 아니면 다음 프레임 (일시정지 중에는 마지막 프레임 유지)
        if (!paused) {
            cap >> frame;
            if (frame.empty()) break;
        }

        // (3) 확정된 ROI를 매 프레임 모자이크.
        Mat out = processFrame(frame, roi, 15);

        // (5) 새 프레임일 때만 저장 (일시정지 중 같은 프레임 중복 저장 방지)
        if (!paused) writer << out;

        // (2) 화면용 복사본에만 사각형을 그린다 -> 잔상 없음, 저장 영상에도 안 들어감.
        Mat view = out.clone();
        if (dragging) rectangle(view, startPt, curPt, Scalar(0, 0, 255), 2);
        else if (roi.area() > 0) rectangle(view, roi, Scalar(0, 255, 0), 1);
        imshow("video", view);

        int key = waitKey(paused ? 30 : delay);
        if (key == 27) break;                                  // ESC
        else if (key == ' ') paused = !paused;                 // (4) 일시정지 중에 드래그하면 편하다.
        else if (key == 'r' || key == 'R') roi = Rect();       // (4) 모자이크 해제.
    }
    // cap, writer는 main이 끝날 때 자동으로 닫힌다 (output.avi 완성)
    return 0;
}
