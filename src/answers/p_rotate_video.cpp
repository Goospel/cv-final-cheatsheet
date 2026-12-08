/* 예상 문제: stopwatch.avi를 재생하면서 키보드로 영상을 회전·확대하고 결과를 저장하라.
   (1) stopwatch.avi를 재생한다(열기 실패 시 메시지 출력 후 종료).
   (2) 'a' 키: 반시계 방향 10도, 'd' 키: 시계 방향 10도 회전한다(누적).
   (3) '+' 키: 0.1배 확대, '-' 키: 0.1배 축소한다(최소 0.1배).
   (4) 'r' 키: 각도 0도, 배율 1.0으로 되돌린다.
   (5) 회전·확대한 영상을 화면에 현재 각도·배율과 함께 표시하고, 원본과 같은 크기·fps로 output.avi에 저장한다. ESC 키는 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>

using namespace cv;
using namespace std;

// 키보드로 바꾸는 상태는 전역 변수로 둔다.
double g_angle = 0;     // 도(degree), +면 반시계.
double g_scale = 1.0;

int main()
{
	// (1) 동영상 열기.
	VideoCapture cap("stopwatch.avi");
	if (!cap.isOpened()) {
		cerr << "Video open failed!" << endl;
		return -1;
	}
	double fps = cap.get(CAP_PROP_FPS);
	if (fps <= 0) fps = 30;   // fps를 못 읽는 영상 대비.
	int delay = cvRound(1000 / fps);
	Size size((int)cap.get(CAP_PROP_FRAME_WIDTH), (int)cap.get(CAP_PROP_FRAME_HEIGHT));

	// (5) 같은 크기·fps로 저장 준비.
	VideoWriter writer("output.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, size);
	if (!writer.isOpened()) {
		cerr << "VideoWriter open failed!" << endl;
		return -1;
	}
	cout << "a/d: rotate +-10 deg, +/-: scale +-0.1, r: reset, ESC: quit" << endl;

	Mat frame;
	while (true) {
		cap >> frame;
		if (frame.empty()) break;

		// 영상 중심 기준 회전·확대 행렬 -> 같은 크기로 warpAffine
		Point2f cp(frame.cols / 2.f, frame.rows / 2.f);
		Mat M = getRotationMatrix2D(cp, g_angle, g_scale);   // 5.0은 geometry.hpp 필요.
		Mat dst;
		warpAffine(frame, dst, M, frame.size());

		writer << dst;   // (5) 저장 (글자 넣기 전 결과)

		putText(dst, format("angle=%.0f scale=%.1f", g_angle, g_scale), Point(10, 30),
			FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 0, 255), 2);
		imshow("dst", dst);

		int key = waitKey(delay);
		if (key == 27) break;                                   // ESC 종료.
		else if (key == 'a' || key == 'A') g_angle += 10;       // (2) 반시계.
		else if (key == 'd' || key == 'D') g_angle -= 10;       // (2) 시계.
		else if (key == '+' || key == '=') g_scale += 0.1;      // (3) 확대 ('='는 Shift 없이 같은 키)
		else if (key == '-') g_scale = max(0.1, g_scale - 0.1); // (3) 축소, 최소 0.1
		else if (key == 'r' || key == 'R') {                    // (4) 복원.
			g_angle = 0;
			g_scale = 1.0;
		}
	}
	cout << "Saved output.avi" << endl;
	return 0;
}
