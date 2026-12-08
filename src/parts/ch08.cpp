// 8장 기하학적 변환 부품 — 각 [snip] 구간을 복사해 쓴다. main은 자체 점검(assert)이다.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <vector>
#include <cassert>

using namespace cv;
using namespace std;

// [snip:ch08-translate] 영상을 가로 tx, 세로 ty 픽셀만큼 이동할 때 (2x3 어파인 행렬 직접 만들기)
Mat translate(const Mat& src, double tx, double ty)
{
	double m[] = { 1, 0, tx,
	               0, 1, ty };
	Mat M(2, 3, CV_64FC1, m);
	Mat dst;
	warpAffine(src, dst, M, Size());   // Size(): 원본과 같은 크기, 빈 곳은 검정.
	return dst;
}
// [/snip]

// [snip:ch08-shear] 영상을 가로 방향으로 기울일 때 (전단 변환, mx = 기울기, 예 0.3)
Mat shearX(const Mat& src, double mx)
{
	double m[] = { 1, mx, 0,
	               0, 1,  0 };
	Mat M(2, 3, CV_64FC1, m);
	Mat dst;
	warpAffine(src, dst, M, Size(cvRound(src.cols + src.rows * mx), src.rows));   // 잘리지 않게 가로를 늘림.
	return dst;
}
// [/snip]

// [snip:ch08-resize] 영상을 f배 확대·축소할 때 (보간: INTER_NEAREST 최근방 / INTER_LINEAR 양선형 / INTER_CUBIC 3차, 축소는 INTER_AREA)
Mat scaleImage(const Mat& src, double f, int interp)
{
	Mat dst;
	resize(src, dst, Size(), f, f, interp);   // 정해진 크기로: resize(src, dst, Size(640, 480));
	return dst;
}
// [/snip]

// [snip:ch08-rotate] 영상 중심 기준으로 회전·확대할 때 (angle > 0 이면 반시계, scale 1.0 = 원래 크기)
Mat rotateImage(const Mat& src, double angle, double scale)
{
	Point2f cp(src.cols / 2.f, src.rows / 2.f);
	Mat M = getRotationMatrix2D(cp, angle, scale);   // 2x3 회전 행렬 (5.0은 geometry.hpp 필요)
	Mat dst;
	warpAffine(src, dst, M, Size());   // 원본과 같은 크기.
	return dst;
}
// [/snip]

// [snip:ch08-flip] 좌우·상하 대칭(뒤집기)할 때 (code: 1 좌우, 0 상하, -1 좌우+상하)
Mat flipImage(const Mat& src, int code)
{
	Mat dst;
	flip(src, dst, code);
	return dst;
}
// [/snip]

// [snip:ch08-affine3] 점 3개를 다른 점 3개로 옮기는 어파인 변환할 때 (getAffineTransform)
Mat affineByPoints(const Mat& src, const Point2f srcPts[3], const Point2f dstPts[3])
{
	Mat M = getAffineTransform(srcPts, dstPts);   // 2x3 어파인 행렬.
	Mat dst;
	warpAffine(src, dst, M, Size());
	return dst;
}
// [/snip]

// [snip:ch08-perspective] 네 점(왼위→오위→오아래→왼아래)을 w x h 직사각형으로 펼 때 (투시 변환)
Mat warpQuad(const Mat& src, const Point2f srcQuad[4], int w, int h)
{
	Point2f dstQuad[4] = { Point2f(0, 0), Point2f(w - 1.f, 0), Point2f(w - 1.f, h - 1.f), Point2f(0, h - 1.f) };
	Mat pers = getPerspectiveTransform(srcQuad, dstQuad);   // 3x3 투시 행렬 (5.0은 geometry.hpp 필요)
	Mat dst;
	warpPerspective(src, dst, pers, Size(w, h));
	return dst;
}
// [/snip]

// [snip:ch08-map-points] 변환 행렬로 점 좌표가 어디로 가는지 계산할 때 (2x3이면 transform, 3x3이면 perspectiveTransform)
vector<Point2f> mapPoints(const vector<Point2f>& pts, const Mat& M)
{
	vector<Point2f> out;
	if (M.rows == 2) transform(pts, out, M);   // 어파인(이동·회전·전단·크기)
	else perspectiveTransform(pts, out, M);    // 투시.
	return out;
}
// [/snip]

// ---- 이하 자체 점검 ----

static bool near2(Point2f a, Point2f b, float tol) { return fabs(a.x - b.x) <= tol && fabs(a.y - b.y) <= tol; }

// 가장 밝은 점의 위치.
static Point brightest(const Mat& gray)
{
	Point p;
	minMaxLoc(gray, 0, 0, 0, &p);
	return p;
}

int main()
{
	Mat src = imread("lenna.bmp", IMREAD_GRAYSCALE);
	if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }

	// 이동.
	Mat t = translate(src, 150, 100);
	assert(t.size() == src.size());
	assert(t.at<uchar>(100 + 10, 150 + 20) == src.at<uchar>(10, 20));
	assert(t.at<uchar>(50, 50) == 0);                         // 빈 곳은 검정.

	// 전단(x 방향)
	Mat sh = shearX(src, 0.5);
	assert(sh.rows == src.rows && sh.cols == src.cols + src.rows / 2);
	assert(sh.at<uchar>(100, 30 + 50) == src.at<uchar>(100, 30));   // y=100 행은 50픽셀 밀림.

	// 크기 변환 + 보간 3종.
	Mat n = scaleImage(src, 2.0, INTER_NEAREST);
	Mat l = scaleImage(src, 2.0, INTER_LINEAR);
	Mat c = scaleImage(src, 2.0, INTER_CUBIC);
	assert(n.cols == src.cols * 2 && n.rows == src.rows * 2 && l.size() == n.size() && c.size() == n.size());
	assert(n.at<uchar>(2 * 33, 2 * 44) == src.at<uchar>(33, 44));
	assert(n.at<uchar>(2 * 33 + 1, 2 * 44 + 1) == src.at<uchar>(33, 44));   // 최근방: 2x2가 같은 값.
	assert(countNonZero(n != c) > 0 && countNonZero(l != c) > 0);          // 보간 방법마다 결과가 다름.
	assert(scaleImage(src, 0.5, INTER_AREA).cols == src.cols / 2);

	// 회전: 중심 오른쪽 50px 점이 +90도(반시계) 회전 후 중심 위쪽 50px로.
	Mat dot = Mat::zeros(src.size(), CV_8UC1);
	Point2f cp(src.cols / 2.f, src.rows / 2.f);
	rectangle(dot, Rect((int)cp.x + 50 - 2, (int)cp.y - 2, 5, 5), Scalar(255), -1);
	Mat r = rotateImage(dot, 90, 1.0);
	assert(r.size() == src.size());
	Point pr = brightest(r);
	assert(abs(pr.x - (int)cp.x) <= 3 && abs(pr.y - ((int)cp.y - 50)) <= 3);
	Mat r2 = rotateImage(dot, 90, 0.5);                       // 0.5배: 위쪽 25px
	Point pr2 = brightest(r2);
	assert(abs(pr2.x - (int)cp.x) <= 3 && abs(pr2.y - ((int)cp.y - 25)) <= 3);
	// 같은 행렬로 점 좌표 변환.
	vector<Point2f> pts = mapPoints({ Point2f(cp.x + 50, cp.y) }, getRotationMatrix2D(cp, 90, 1.0));
	assert(near2(pts[0], Point2f(cp.x, cp.y - 50), 0.01f));

	// 대칭.
	Mat fh = flipImage(src, 1), fv = flipImage(src, 0), fb = flipImage(src, -1);
	assert(fh.at<uchar>(10, src.cols - 1 - 20) == src.at<uchar>(10, 20));
	assert(fv.at<uchar>(src.rows - 1 - 10, 20) == src.at<uchar>(10, 20));
	assert(fb.at<uchar>(src.rows - 1 - 10, src.cols - 1 - 20) == src.at<uchar>(10, 20));

	// 어파인(3점): 흰 삼각형이 목표 삼각형 자리로.
	Point2f a1[3] = { Point2f(100, 100), Point2f(300, 120), Point2f(120, 350) };
	Point2f a2[3] = { Point2f(50, 50), Point2f(400, 50), Point2f(50, 400) };
	Mat tri = Mat::zeros(src.size(), CV_8UC1);
	Point ip1[3] = { a1[0], a1[1], a1[2] };
	fillConvexPoly(tri, ip1, 3, Scalar(255));
	Mat aw = affineByPoints(tri, a1, a2);
	assert(aw.size() == src.size());
	assert(aw.at<uchar>(150, 150) == 255);                    // 목표 삼각형 안.
	assert(aw.at<uchar>(350, 350) == 0);                       // 목표 삼각형 밖.

	// 투시(4점): 흰 사각형이 결과(w x h) 전체를 채움, 네 꼭짓점이 결과 모서리로.
	Point2f q[4] = { Point2f(120, 80), Point2f(400, 130), Point2f(420, 450), Point2f(90, 400) };   // 왼위→오위→오아래→왼아래.
	Mat quad = Mat::zeros(src.size(), CV_8UC1);
	Point iq[4] = { q[0], q[1], q[2], q[3] };
	fillConvexPoly(quad, iq, 4, Scalar(128));
	circle(quad, Point(380, 145), 6, Scalar(255), -1);         // 둘째 점(오위) 근처 표식 — 순서가 틀리면 다른 모서리로 감.
	Mat pw = warpQuad(quad, q, 200, 300);
	assert(pw.cols == 200 && pw.rows == 300);
	assert(countNonZero(pw > 64) > 200 * 300 * 0.97);
	Point pm = brightest(pw);
	assert(pm.x > 150 && pm.y < 50);
	Point2f d[4] = { Point2f(0, 0), Point2f(199, 0), Point2f(199, 299), Point2f(0, 299) };
	vector<Point2f> qp = mapPoints(vector<Point2f>(q, q + 4), getPerspectiveTransform(q, d));
	for (int i = 0; i < 4; i++) assert(near2(qp[i], d[i], 0.01f));

	cout << "ch08 OK" << endl;
	return 0;
}
