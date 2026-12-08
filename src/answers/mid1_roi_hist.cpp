// 중간고사 1번: 마우스 드래그 ROI의 그레이 히스토그램.
// 사용법: 그레이 창에서 왼쪽 버튼으로 드래그 -> 놓으면 그 영역의 히스토그램 표시. 다시 드래그하면 교체. 아무 키나 누르면 종료.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
using namespace cv;
using namespace std;

// 마우스 콜백에서 쓰는 상태는 전역 변수로 (userdata 쓰지 않음)
Mat gray;              // 그레이 원본 (절대 그 위에 그리지 않는다)
Rect roi;              // (3) 확정된 ROI
Point startPt;         // 드래그 시작점.
bool dragging = false;

// 그레이 영상의 히스토그램(256칸) 계산.
Mat calcGrayHist(const Mat& gray)
{
    Mat hist;
    int channels[] = { 0 };
    int histSize[] = { 256 };
    float range[] = { 0, 256 };
    const float* ranges[] = { range };
    calcHist(&gray, 1, channels, Mat(), hist, 1, histSize, ranges);
    return hist;   // 값은 hist.at<float>(i) 로 읽는다 (4.x/5.0 공통)
}

// 히스토그램 막대그래프(256x100): 가장 큰 칸이 그래프 높이 100에 꽉 차게 맞춘다.
Mat drawHistImage(const Mat& hist)
{
    double histMax;
    minMaxLoc(hist, 0, &histMax);                        // 최댓값 찾기.
    Mat imgHist(100, 256, CV_8UC1, Scalar(255));         // 흰 배경.
    for (int i = 0; i < 256; i++) {
        int h = cvRound(hist.at<float>(i) * 100 / histMax);   // 최댓값 기준으로 높이 조절.
        line(imgHist, Point(i, 100), Point(i, 100 - h), Scalar(0));   // 아래에서 위로 검은 막대.
    }
    return imgHist;
}

void onMouse(int event, int x, int y, int flags, void*)
{
    if (event == EVENT_LBUTTONDOWN) {
        dragging = true;
        startPt = Point(x, y);
    }
    // (2) 드래그 중 사각형 표시 — 잔상 없음: 매번 원본 복사본에 새로 그린다.
    else if (event == EVENT_MOUSEMOVE && dragging) {
        Mat view;
        cvtColor(gray, view, COLOR_GRAY2BGR);            // 원본 복사본(컬러로 바꿔 빨간 사각형이 보이게)
        rectangle(view, startPt, Point(x, y), Scalar(0, 0, 255), 2);
        imshow("gray", view);
    }
    // (3) 버튼을 놓으면 Rect로 저장하고 히스토그램 계산.
    else if (event == EVENT_LBUTTONUP && dragging) {
        dragging = false;
        roi = Rect(startPt, Point(x, y)) & Rect(0, 0, gray.cols, gray.rows);   // 어느 방향 드래그든 OK, 영상 밖은 잘라냄.
        if (roi.area() == 0) return;                     // 클릭만 한 경우 무시.
        cout << "ROI = " << roi << endl;

        Mat hist = calcGrayHist(gray(roi));              // ROI 부분만 히스토그램.

        // (4) 히스토그램을 별도 영상에 막대그래프로 (최댓값 기준 높이)
        // (5) 새 ROI를 고르면 같은 창 이름으로 imshow -> 교체·재출력.
        Mat view;
        cvtColor(gray, view, COLOR_GRAY2BGR);
        rectangle(view, roi, Scalar(0, 0, 255), 2);      // 확정된 ROI 표시.
        imshow("gray", view);
        imshow("roi", gray(roi));
        imshow("histogram", drawHistImage(hist));
    }
}

int main()
{
    // (1) 컬러 영상을 읽어 그레이스케일로 변환·출력.
    Mat src = imread("lenna.bmp", IMREAD_COLOR);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }
    cvtColor(src, gray, COLOR_BGR2GRAY);

    imshow("src", src);
    imshow("gray", gray);                                // 콜백 등록 전에 창을 먼저 만든다.
    setMouseCallback("gray", onMouse);

    waitKey(0);                                          // 키를 누를 때까지 마우스 이벤트 처리.
    return 0;
}
