// 7장 필터링 부품 — 각 [snip] 구간을 복사해 쓴다. main은 자체 점검(assert)이다.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <cassert>

using namespace cv;
using namespace std;

// [snip:ch07-blur] 평균값 필터로 흐리게 할 때 (blur, k x k 커널)
Mat meanBlur(const Mat& src, int k)
{
	Mat dst;
	blur(src, dst, Size(k, k));   // k가 클수록 더 흐려짐 (3, 5, 7 ...)
	return dst;
}
// [/snip]

// [snip:ch07-gaussian] 가우시안 필터로 자연스럽게 흐리게 할 때 (GaussianBlur, sigma)
Mat gaussianBlur(const Mat& src, double sigma)
{
	Mat dst;
	GaussianBlur(src, dst, Size(), sigma);   // Size()면 커널 크기를 sigma로 자동 결정.
	return dst;
}
// [/snip]

// [snip:ch07-unsharp] 언샤프 마스크로 영상을 날카롭게 할 때 (sigma = 흐림 정도, alpha = 강도)
Mat unsharp(const Mat& src, double sigma, double alpha)
{
	Mat blurred;
	GaussianBlur(src, blurred, Size(), sigma);
	Mat dst = (1 + alpha) * src - alpha * blurred;   // 8비트면 0~255로 자동 포화.
	return dst;
}
// [/snip]

// [snip:ch07-noise-gauss] 가우시안 잡음을 추가할 때 (stddev = 잡음 표준편차, 흑백·컬러 모두)
Mat addGaussianNoise(const Mat& src, int stddev)
{
	Mat noise(src.size(), CV_32SC(src.channels()));
	randn(noise, Scalar::all(0), Scalar::all(stddev));   // 평균 0, 표준편차 stddev
	Mat dst;
	add(src, noise, dst, Mat(), src.depth());   // 결과는 원본과 같은 8비트(0~255)로 포화.
	return dst;
}
// [/snip]

// [snip:ch07-noise-saltpepper] 소금후추 잡음을 추가할 때 (ratio = 잡음 픽셀 비율, 0.1 = 10%)
Mat addSaltPepper(const Mat& src, double ratio)
{
	Mat dst = src.clone();
	int num = (int)(src.total() * ratio);
	for (int i = 0; i < num; i++) {
		int x = rand() % src.cols;
		int y = rand() % src.rows;
		dst(Rect(x, y, 1, 1)).setTo(Scalar::all((i % 2) * 255));   // 번갈아 검은 점(0)·흰 점(255)
	}
	return dst;
}
// [/snip]

// [snip:ch07-median] 미디안 필터로 소금후추 잡음을 없앨 때 (ksize = 3, 5, 7 홀수)
Mat median(const Mat& src, int ksize)
{
	Mat dst;
	medianBlur(src, dst, ksize);
	return dst;
}
// [/snip]

// [snip:ch07-bilateral] 엣지는 살리고 잡음만 줄일 때 (양방향 필터, 교재 예: 10, 5)
Mat bilateral(const Mat& src, double sigmaColor, double sigmaSpace)
{
	Mat dst;
	bilateralFilter(src, dst, -1, sigmaColor, sigmaSpace);   // -1: 커널 크기를 sigmaSpace로 자동 결정.
	return dst;
}
// [/snip]

// [snip:ch07-emboss] 엠보싱(양각) 효과를 줄 때 (filter2D + 커널, +128로 회색 바탕)
Mat emboss(const Mat& src)
{
	float data[] = { -1, -1, 0,
	                 -1,  0, 1,
	                  0,  1, 1 };
	Mat kernel(3, 3, CV_32FC1, data);
	Mat dst;
	filter2D(src, dst, -1, kernel, Point(-1, -1), 128);
	return dst;
}
// [/snip]

// [snip:ch07-sharpen] 샤프닝 커널로 날카롭게 할 때 (filter2D, 커널만 바꾸면 다른 필터)
Mat sharpen(const Mat& src)
{
	float data[] = {  0, -1,  0,
	                 -1,  5, -1,
	                  0, -1,  0 };
	Mat kernel(3, 3, CV_32FC1, data);
	Mat dst;
	filter2D(src, dst, -1, kernel);
	return dst;
}
// [/snip]

// [snip:ch07-mosaic] 영역(ROI)만 모자이크할 때 (block = 한 칸 크기, 예: mosaic(img(rect), 10))
void mosaic(Mat roi, int block)   // Mat을 값으로 받아도 img(rect)와 데이터를 공유하므로 원본에 반영됨.
{
	Mat small;
	resize(roi, small, Size(max(1, roi.cols / block), max(1, roi.rows / block)), 0, 0, INTER_AREA);
	resize(small, roi, roi.size(), 0, 0, INTER_NEAREST);   // 같은 크기로 다시 키우면 roi에 그대로 써짐.
}
// [/snip]

// ---- 이하 자체 점검 ----

// 고주파(엣지) 세기: 라플라시안 절댓값 평균. 블러면 작아지고 샤프닝이면 커진다.
static double sharpness(const Mat& img)
{
	Mat lap;
	Laplacian(img, lap, CV_16S);
	return mean(abs(lap))[0];
}

// 원본과의 평균 절대 오차.
static double err(const Mat& a, const Mat& b)
{
	return norm(a, b, NORM_L1) / a.total();
}

// 0 또는 255인 픽셀 수(소금후추 개수)
static int saltPepperCount(const Mat& gray)
{
	return countNonZero(gray == 0) + countNonZero(gray == 255);
}

int main()
{
	Mat src = imread("lenna.bmp", IMREAD_GRAYSCALE);
	if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }
	Mat color = imread("lenna.bmp");
	if (color.empty()) { cerr << "Image load failed!" << endl; return -1; }
	double s0 = sharpness(src);

	Mat b = meanBlur(src, 5);
	assert(b.size() == src.size() && b.type() == CV_8UC1);
	assert(sharpness(b) < s0 * 0.6);
	assert(sharpness(meanBlur(src, 7)) < sharpness(b));        // 커널이 클수록 더 흐림.

	Mat g = gaussianBlur(src, 2.0);
	assert(g.size() == src.size() && sharpness(g) < s0 * 0.6);
	assert(sharpness(gaussianBlur(src, 4.0)) < sharpness(g));  // sigma가 클수록 더 흐림.

	Mat u = unsharp(src, 2.0, 1.0);
	assert(u.type() == CV_8UC1 && sharpness(u) > s0 * 1.3);
	assert(sharpness(unsharp(src, 2.0, 2.0)) > sharpness(u));  // alpha가 클수록 더 날카로움.
	assert(unsharp(color, 2.0, 1.0).type() == CV_8UC3);         // 컬러도 그대로.

	Mat gn = addGaussianNoise(src, 10);
	assert(gn.size() == src.size() && gn.type() == CV_8UC1);
	double e = err(src, gn);
	assert(e > 5 && e < 12);                                    // sigma 10 -> 평균 절대오차 약 8
	assert(err(src, addGaussianNoise(src, 30)) > e * 2);
	assert(addGaussianNoise(color, 10).type() == CV_8UC3);
	assert(err(src, gaussianBlur(gn, 1.0)) < e);                // 블러가 가우시안 잡음을 줄인다.
	Mat bf = bilateral(gn, 10, 5);
	assert(bf.size() == src.size() && err(src, bf) < e);        // 양방향 필터도 잡음을 줄인다.
	assert(sharpness(bf) > sharpness(gaussianBlur(gn, 5)));      // 같은 범위 가우시안보다 엣지 보존.

	Mat sp = addSaltPepper(src, 0.1);
	int spCount = saltPepperCount(sp), base = saltPepperCount(src);
	assert(spCount > base + (int)(src.total() * 0.08));         // 약 10% 픽셀이 0/255
	assert(src.at<uchar>(0, 0) == imread("lenna.bmp", IMREAD_GRAYSCALE).at<uchar>(0, 0)); // 원본 보존.
	Mat md = median(sp, 3);
	assert(saltPepperCount(md) < base + (spCount - base) / 10); // 미디안이 점을 90% 넘게 지움.
	assert(err(src, md) < err(src, meanBlur(sp, 3)));           // 소금후추에는 미디안이 평균보다 낫다.
	Mat spc = addSaltPepper(color, 0.1);
	assert(spc.type() == CV_8UC3);

	Mat em = emboss(src);
	assert(em.type() == CV_8UC1);
	assert(fabs(mean(em)[0] - 128) < 10);                        // 평탄한 곳은 128(회색)
	Mat sh = sharpen(src);
	assert(sh.type() == CV_8UC1 && sharpness(sh) > s0 * 1.3);

	Mat m = src.clone();
	Rect r(100, 100, 80, 60);
	mosaic(m(r), 10);
	assert(m(r).at<uchar>(0, 0) == m(r).at<uchar>(9, 9));       // 한 블록은 한 색.
	assert(m(r).at<uchar>(0, 0) != m(r).at<uchar>(0, 10) || m(r).at<uchar>(0, 0) != m(r).at<uchar>(10, 0));
	assert(countNonZero(m(Rect(0, 0, 100, 100)) != src(Rect(0, 0, 100, 100))) == 0); // ROI 밖은 그대로.

	cout << "ch07 OK" << endl;
	return 0;
}
