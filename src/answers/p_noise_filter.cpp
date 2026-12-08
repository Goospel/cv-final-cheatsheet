/* 예상 문제: lenna.bmp에 잡음을 추가하고 네 가지 필터로 제거한 결과를 비교하라.
   (1) lenna.bmp를 흑백으로 불러온다(불러오기 실패 시 메시지 출력 후 종료).
   (2) 'g' 키: 가우시안 잡음(표준편차 10), 'p' 키: 소금후추 잡음(10%)을 원본에 새로 추가한다.
   (3) 잡음 영상에 평균(blur 5x5), 가우시안(sigma 2), 미디안(5), 양방향(10, 5) 필터를 적용한다.
   (4) 원본·잡음·필터 결과 4개를 한 창에 2x3으로 모아 이름을 붙여 보여 주고, 각 결과의 PSNR을 콘솔에 출력한다.
   (5) 's' 키: 비교 영상을 compare.png로 저장, ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

// 키보드로 바꾸는 상태는 전역 변수로 둔다.
Mat src, noisy, board;   // board: 비교 영상 (compare는 cv::compare와 이름이 겹쳐 쓰면 안 됨)

// (2) 가우시안 잡음.
Mat addGaussianNoise(const Mat& img, int stddev)
{
	Mat noise(img.size(), CV_32SC(img.channels()));
	randn(noise, Scalar::all(0), Scalar::all(stddev));
	Mat dst;
	add(img, noise, dst, Mat(), img.depth());   // 0~255로 포화.
	return dst;
}

// (2) 소금후추 잡음.
Mat addSaltPepper(const Mat& img, double ratio)
{
	Mat dst = img.clone();
	int num = (int)(img.total() * ratio);
	for (int i = 0; i < num; i++) {
		int x = rand() % img.cols;
		int y = rand() % img.rows;
		dst(Rect(x, y, 1, 1)).setTo(Scalar::all((i % 2) * 255));   // 번갈아 0, 255
	}
	return dst;
}

// 256x256으로 줄이고 왼쪽 위에 이름 쓰기.
Mat tile(const Mat& img, const String& name)
{
	Mat t;
	resize(img, t, Size(256, 256), 0, 0, INTER_AREA);
	putText(t, name, Point(5, 20), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0), 3);     // 검은 테두리.
	putText(t, name, Point(5, 20), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255), 1);   // 흰 글자.
	return t;
}

// (3)(4) 필터 4개 적용 -> 비교 창 갱신 + PSNR 출력.
void update()
{
	Mat m, g, md, bf;
	blur(noisy, m, Size(5, 5));
	GaussianBlur(noisy, g, Size(), 2);
	medianBlur(noisy, md, 5);
	bilateralFilter(noisy, bf, -1, 10, 5);

	Mat top, bottom;
	hconcat(vector<Mat>{ tile(src, "original"), tile(noisy, "noisy"), tile(m, "mean 5x5") }, top);
	hconcat(vector<Mat>{ tile(g, "gaussian s=2"), tile(md, "median 5"), tile(bf, "bilateral") }, bottom);
	vconcat(top, bottom, board);
	imshow("compare", board);

	// PSNR: 원본과 비슷할수록 큼(dB)
	cout << "PSNR noisy=" << PSNR(src, noisy) << " mean=" << PSNR(src, m) << " gaussian=" << PSNR(src, g)
		<< " median=" << PSNR(src, md) << " bilateral=" << PSNR(src, bf) << endl;
}

int main()
{
	// (1) 흑백으로 불러오기.
	src = imread("lenna.bmp", IMREAD_GRAYSCALE);
	if (src.empty()) {
		cerr << "Image load failed!" << endl;
		return -1;
	}
	cout << "g: gaussian noise, p: salt & pepper noise, s: save, ESC: quit" << endl;

	noisy = addGaussianNoise(src, 10);   // 처음엔 가우시안 잡음.
	update();

	while (true) {
		int key = waitKey(0);
		if (key == 27) break;                               // (5) ESC 종료.
		if (key == 'g' || key == 'G') {                     // (2) 가우시안 잡음.
			noisy = addGaussianNoise(src, 10);
			update();
		}
		else if (key == 'p' || key == 'P') {                // (2) 소금후추 잡음.
			noisy = addSaltPepper(src, 0.1);
			update();
		}
		else if (key == 's' || key == 'S') {                // (5) 저장.
			if (imwrite("compare.png", board)) cout << "Saved compare.png" << endl;
			else cerr << "Save failed!" << endl;
		}
	}
	return 0;
}
