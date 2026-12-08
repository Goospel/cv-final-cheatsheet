/* 예상 문제: card.bmp에서 마우스로 카드 네 모서리를 클릭해 카드를 반듯하게 펴고 저장하라.
   (1) card.bmp를 불러와 "src" 창에 표시한다(불러오기 실패 시 메시지 출력 후 종료).
   (2) 마우스 왼쪽 버튼으로 네 점(왼쪽 위 -> 오른쪽 위 -> 오른쪽 아래 -> 왼쪽 아래)을 클릭하고, 클릭한 곳에 빨간 점을 그린다.
   (3) 네 점이 모이면 투시 변환으로 200x300 영상으로 펴서 "dst" 창에 표시한다.
   (4) 결과 영상을 card_dst.png 파일로 저장한다.
   (5) 'r' 키를 누르면 점과 결과를 지우고 처음부터 다시 찍는다. ESC 키는 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>

using namespace cv;
using namespace std;

// 마우스 콜백이 쓰는 상태는 전역 변수로 둔다.
Mat src, disp, dst;       // 원본, 점을 그린 표시용, 결과.
Point2f srcQuad[4];       // 클릭한 네 점.
int cnt = 0;              // 지금까지 클릭한 점 수.
const int W = 200, H = 300;   // 펼 결과 크기.

void on_mouse(int event, int x, int y, int flags, void*)
{
	if (event != EVENT_LBUTTONDOWN || cnt >= 4) return;

	// (2) 클릭한 점 저장 + 빨간 점 표시.
	srcQuad[cnt++] = Point2f((float)x, (float)y);
	circle(disp, Point(x, y), 5, Scalar(0, 0, 255), -1);
	imshow("src", disp);

	if (cnt == 4) {
		// (3) 투시 변환: 네 점 -> 결과 영상의 네 모서리.
		Point2f dstQuad[4] = { Point2f(0, 0), Point2f(W - 1.f, 0), Point2f(W - 1.f, H - 1.f), Point2f(0, H - 1.f) };
		Mat pers = getPerspectiveTransform(srcQuad, dstQuad);   // 3x3 투시 행렬.
		warpPerspective(src, dst, pers, Size(W, H));
		imshow("dst", dst);

		// (4) 결과 저장.
		if (imwrite("card_dst.png", dst)) cout << "Saved card_dst.png" << endl;
		else cerr << "Save failed!" << endl;
	}
}

int main()
{
	// (1) 영상 불러와 표시.
	src = imread("card.bmp");
	if (src.empty()) {
		cerr << "Image load failed!" << endl;
		return -1;
	}
	disp = src.clone();

	namedWindow("src");
	setMouseCallback("src", on_mouse);
	imshow("src", disp);
	cout << "Click 4 corners: top-left, top-right, bottom-right, bottom-left. r: reset, ESC: quit" << endl;

	while (true) {
		int key = waitKey(0);
		if (key == 27) break;   // (5) ESC 종료.

		// (5) r: 처음부터 다시.
		if (key == 'r' || key == 'R') {
			cnt = 0;
			disp = src.clone();
			imshow("src", disp);
			if (!dst.empty()) {
				destroyWindow("dst");
				dst.release();
			}
			cout << "Reset" << endl;
		}
	}
	return 0;
}
