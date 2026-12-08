/* 예상 문제: stopwatch.avi 동영상에 트랙바로 강도를 조절하는 언샤프 마스크 필터를 적용하고 저장하라.
   (1) stopwatch.avi를 재생하며 원본을 "src" 창에 표시한다(열기 실패 시 메시지 출력 후 종료).
   (2) "dst" 창에 트랙바 2개를 만든다: sigma(1~10), alpha x10(0~30 -> alpha 0.0~3.0).
   (3) 매 프레임 트랙바 값으로 언샤프 마스크를 적용해 "dst" 창에 실시간 표시하고, 현재 값을 글자로 표시한다.
   (4) 필터 결과를 원본과 같은 크기·fps로 output.avi에 저장한다.
   (5) ESC 키를 누르거나 동영상이 끝나면 종료한다.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>

using namespace cv;
using namespace std;

// 트랙바 값은 전역 변수로 두고 콜백에서 갱신한다.
int g_sigma = 3;    // 1~10
int g_alpha = 10;   // alpha * 10 (0~30)

void on_sigma(int pos, void*) { g_sigma = max(1, pos); }   // sigma 0은 GaussianBlur 오류라 최소 1
void on_alpha(int pos, void*) { g_alpha = pos; }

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

	// (4) 같은 크기·fps로 저장 준비.
	VideoWriter writer("output.avi", VideoWriter::fourcc('M', 'J', 'P', 'G'), fps, size);
	if (!writer.isOpened()) {
		cerr << "VideoWriter open failed!" << endl;
		return -1;
	}

	// (2) 트랙바 2개.
	namedWindow("dst");
	createTrackbar("sigma", "dst", nullptr, 10, on_sigma);
	createTrackbar("alpha x10", "dst", nullptr, 30, on_alpha);
	setTrackbarPos("sigma", "dst", g_sigma);
	setTrackbarPos("alpha x10", "dst", g_alpha);

	Mat frame;
	while (true) {
		cap >> frame;
		if (frame.empty()) break;   // (5) 동영상 끝.

		// (3) 언샤프 마스크: (1 + alpha) * 원본 - alpha * 블러.
		double sigma = g_sigma, alpha = g_alpha / 10.0;
		Mat blurred;
		GaussianBlur(frame, blurred, Size(), sigma);
		Mat dst = (1 + alpha) * frame - alpha * blurred;   // 8비트라 0~255로 자동 포화.

		writer << dst;   // (4) 저장 (글자 넣기 전 결과)

		putText(dst, format("sigma=%.0f alpha=%.1f", sigma, alpha), Point(10, 30),
			FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 0, 255), 2);
		imshow("src", frame);
		imshow("dst", dst);

		int key = waitKey(delay);
		if (key == 27) break;   // (5) ESC 종료.
	}
	cout << "Saved output.avi" << endl;
	return 0;
}
