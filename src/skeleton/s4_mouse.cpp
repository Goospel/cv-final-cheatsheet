// 뼈대 4: 마우스 두 모드.
//  모드 0(키 '1'): 드래그로 사각형 ROI — 드래그 중 사각형 표시, 잔상 없음.
//  모드 1(키 '2'): 클릭으로 점 4개 모으기 (투시 변환 등에 사용)
//  r/R 리셋, ESC 종료.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
#include <vector>
using namespace cv;
using namespace std;

// 콜백에서 쓰는 상태는 전역 변수로 (userdata를 쓰면 형 변환 실수가 잦다)
Mat src;                   // 원본 — 그 위에 직접 그리지 않는다.
int mode = 0;              // 0: 드래그 ROI, 1: 점 찍기.
Point startPt;
bool dragging = false;
Rect roi;                  // 확정된 ROI
vector<Point2f> pts;       // 찍은 점들.
const int N = 4;           // 모을 점 개수.

// 원본 복사본에 현재 상태를 그려서 표시 (잔상이 안 남는 이유: 매번 새 복사본)
void redraw()
{
    Mat view = src.clone();
    if (roi.area() > 0) rectangle(view, roi, Scalar(0, 0, 255), 2);
    for (size_t i = 0; i < pts.size(); i++) circle(view, pts[i], 5, Scalar(0, 255, 0), -1);
    imshow("src", view);
}

void onMouse(int event, int x, int y, int flags, void*)
{
    if (mode == 0) {   // ---- 드래그 ROI ----
        if (event == EVENT_LBUTTONDOWN) { dragging = true; startPt = Point(x, y); }
        else if (event == EVENT_MOUSEMOVE && dragging) {
            Mat view = src.clone();                      // 매번 원본 복사본에 그림 -> 잔상 없음.
            rectangle(view, startPt, Point(x, y), Scalar(0, 0, 255), 2);
            imshow("src", view);
        }
        else if (event == EVENT_LBUTTONUP && dragging) {
            dragging = false;
            roi = Rect(startPt, Point(x, y)) & Rect(0, 0, src.cols, src.rows);   // 방향 무관, 영상 밖 잘라냄.
            if (roi.area() == 0) return;
            cout << "ROI = " << roi << endl;
            redraw();
            imshow("roi", src(roi));                     // ROI 영상: src(roi) (복사본이 필요하면 .clone())
        }
    }
    else {             // ---- 점 N개 찍기 ----
        if (event == EVENT_LBUTTONDOWN && (int)pts.size() < N) {
            pts.push_back(Point2f((float)x, (float)y));
            cout << "point " << pts.size() << " = (" << x << ", " << y << ")" << endl;
            redraw();
            if ((int)pts.size() == N) {
                cout << "all points collected" << endl;
                // 여기서 처리 (예: getPerspectiveTransform(pts, dstPts) -> warpPerspective)
            }
        }
    }
}

int main()
{
    src = imread("lenna.bmp", IMREAD_COLOR);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }

    imshow("src", src);                                  // 창을 먼저 만든 뒤.
    setMouseCallback("src", onMouse);                    // 콜백 등록.

    while (true) {
        int key = waitKey(0);
        if (key == 27) break;                            // ESC
        else if (key == '1') { mode = 0; cout << "mode: drag ROI" << endl; }
        else if (key == '2') { mode = 1; cout << "mode: click points" << endl; }
        else if (key == 'r' || key == 'R') { roi = Rect(); pts.clear(); redraw(); }
    }
    return 0;
}
