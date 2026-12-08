/* 예상 문제: lenna.bmp에서 마우스로 드래그한 영역만 블러 또는 모자이크 처리하라.
   (1) lenna.bmp를 불러와 "img" 창에 표시한다(불러오기 실패 시 메시지 출력 후 종료).
   (2) 마우스 왼쪽 버튼으로 드래그하는 동안 선택 사각형을 잔상 없이 표시한다.
   (3) 버튼을 놓으면 선택 영역에만 현재 방식(블러 또는 모자이크)을 적용한다. 여러 번 적용하면 누적된다.
   (4) 'm' 키로 방식(blur <-> mosaic)을 바꾸고, 현재 방식을 화면에 글자로 표시한다.
   (5) 'r' 키: 원본으로 복원, 's' 키: 결과를 result.png로 저장, ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>

using namespace cv;
using namespace std;

// 마우스·키보드가 쓰는 상태는 전역 변수로 둔다.
Mat src, img;             // 원본, 누적 결과.
Point startPt;            // 드래그 시작점.
bool dragging = false;
int mode = 0;             // 0: blur, 1: mosaic

// 모자이크: 작게 줄였다가 INTER_NEAREST로 다시 키우면 블록이 생긴다.
void mosaic(Mat roi, int block)   // Mat을 값으로 받아도 img(rect)와 데이터를 공유하므로 원본에 반영됨.
{
	Mat small;
	resize(roi, small, Size(max(1, roi.cols / block), max(1, roi.rows / block)), 0, 0, INTER_AREA);
	resize(small, roi, roi.size(), 0, 0, INTER_NEAREST);
}

// 결과 영상 + (드래그 중이면) 선택 사각형 + 현재 방식 글자를 그려서 표시.
void show(Rect sel)
{
	Mat disp = img.clone();   // 매번 복사본에 그려야 사각형 잔상이 안 남는다.
	if (sel.area() > 0) rectangle(disp, sel, Scalar(0, 0, 255), 2);
	putText(disp, mode == 0 ? "mode: blur (m)" : "mode: mosaic (m)", Point(10, 30),
		FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 0), 2);
	imshow("img", disp);
}

void on_mouse(int event, int x, int y, int flags, void*)
{
	if (event == EVENT_LBUTTONDOWN) {
		dragging = true;
		startPt = Point(x, y);
	}
	else if (event == EVENT_MOUSEMOVE && dragging) {
		// (2) 드래그 중 사각형 표시.
		show(Rect(startPt, Point(x, y)));
	}
	else if (event == EVENT_LBUTTONUP && dragging) {
		dragging = false;
		// 어느 방향으로 드래그해도 되게 Rect(점, 점), 영상 밖으로 나간 부분은 & 로 잘라낸다.
		Rect r = Rect(startPt, Point(x, y)) & Rect(0, 0, img.cols, img.rows);
		if (r.width > 1 && r.height > 1) {
			// (3) 선택 영역에만 적용 (img에 바로 쓰므로 누적됨)
			Mat roi = img(r);
			if (mode == 0) {
				Mat blurred;
				GaussianBlur(roi, blurred, Size(), 5);
				blurred.copyTo(roi);
			}
			else {
				mosaic(roi, 10);
			}
		}
		show(Rect());
	}
}

int main()
{
	// (1) 영상 불러와 표시.
	src = imread("lenna.bmp");
	if (src.empty()) {
		cerr << "Image load failed!" << endl;
		return -1;
	}
	img = src.clone();

	namedWindow("img");
	setMouseCallback("img", on_mouse);
	show(Rect());
	cout << "Drag: apply, m: blur/mosaic, r: reset, s: save, ESC: quit" << endl;

	while (true) {
		int key = waitKey(0);
		if (key == 27) break;                          // (5) ESC 종료.
		if (key == 'm' || key == 'M') {                // (4) 방식 전환.
			mode = 1 - mode;
			show(Rect());
		}
		else if (key == 'r' || key == 'R') {           // (5) 원본 복원.
			img = src.clone();
			show(Rect());
		}
		else if (key == 's' || key == 'S') {           // (5) 저장.
			if (imwrite("result.png", img)) cout << "Saved result.png" << endl;
			else cerr << "Save failed!" << endl;
		}
	}
	return 0;
}
