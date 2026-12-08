// 5장 부품: 밝기·명암비·히스토그램·스트레칭·평활화. main은 각 함수를 assert로 검사(GUI 없음).
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <cassert>
using namespace cv;
using namespace std;

// [snip:ch05-brightness] 밝기 조절: 영상 전체를 delta만큼 밝게(+)/어둡게(-) (0~255 자동 포화, 컬러 OK)
Mat brightness(const Mat& src, int delta)
{
    Mat dst;
    src.convertTo(dst, -1, 1, delta);   // dst = src + delta (그레이 전용 간단식: Mat dst = src + delta;)
    return dst;
}
// [/snip]

// [snip:ch05-brightness-loop] 밝기 조절 직접 구현: 픽셀 for문 + saturate_cast (그레이, 교수 예제 5-3)
Mat brightnessLoop(const Mat& src, int delta)
{
    Mat dst(src.rows, src.cols, src.type());
    for (int y = 0; y < src.rows; y++)
        for (int x = 0; x < src.cols; x++)
            dst.at<uchar>(y, x) = saturate_cast<uchar>(src.at<uchar>(y, x) + delta);   // 255 넘으면 255, 0 미만이면 0
    return dst;
}
// [/snip]

// [snip:ch05-contrast] 명암비 조절: alpha>0 대비 증가, -1<alpha<0 대비 감소 (128 기준, 컬러 OK)
Mat contrast(const Mat& src, float alpha)
{
    Mat dst;
    src.convertTo(dst, -1, 1 + alpha, -128 * alpha);   // dst = src + (src - 128) * alpha (교수 예제 5-6)
    return dst;
}
// 그레이 영상이면 교수 예제 그대로 한 줄도 됨: Mat dst = src + (src - 128) * alpha;
// [/snip]

// [snip:ch05-calc-hist] 히스토그램 계산: 그레이 영상 -> 256칸 CV_32FC1 (hist.at<float>(i) = 값 i의 개수)
Mat calcGrayHist(const Mat& img)
{
    CV_Assert(img.type() == CV_8UC1);   // 컬러면 먼저 cvtColor(..., COLOR_BGR2GRAY)

    Mat hist;
    int channels[] = { 0 };
    int dims = 1;
    const int histSize[] = { 256 };
    float graylevel[] = { 0, 256 };
    const float* ranges[] = { graylevel };

    calcHist(&img, 1, channels, noArray(), hist, dims, histSize, ranges);
    return hist;   // 4.x는 256x1, 5.0은 1x256 -> 읽을 때는 꼭 hist.at<float>(i)
}
// [/snip]

// [snip:ch05-hist-image] 히스토그램 막대그래프 영상(256x100): imshow("hist", getGrayHistImage(calcGrayHist(src)));
Mat getGrayHistImage(const Mat& hist)
{
    CV_Assert(hist.type() == CV_32FC1 && hist.total() == 256);   // 교재의 Size(1,256) 비교는 5.0에서 실패 -> total()

    double histMax;
    minMaxLoc(hist, 0, &histMax);   // 가장 큰 칸 = 높이 100

    Mat imgHist(100, 256, CV_8UC1, Scalar(255));
    for (int i = 0; i < 256; i++) {
        line(imgHist, Point(i, 100),
            Point(i, 100 - cvRound(hist.at<float>(i) * 100 / histMax)), Scalar(0));
    }
    return imgHist;
}
// [/snip]

// [snip:ch05-stretch] 히스토그램 스트레칭: 최솟값->0, 최댓값->255로 늘리기 (교수 예제 5-9)
Mat stretch(const Mat& src)
{
    double gmin, gmax;
    minMaxLoc(src, &gmin, &gmax);
    Mat dst = (src - gmin) * 255 / (gmax - gmin);
    return dst;
}
// 한 줄 대안: normalize(src, dst, 0, 255, NORM_MINMAX);
// [/snip]

// [snip:ch05-ends-in] 엔드인 탐색 스트레칭: low 이하 0, high 이상 255, 사이는 직선 (low < high)
Mat endsInStretch(const Mat& src, int low, int high)
{
    Mat dst;
    double scale = 255.0 / (high - low);
    src.convertTo(dst, -1, scale, -low * scale);   // 범위 밖은 포화되어 0 또는 255
    return dst;
}
// [/snip]

// [snip:ch05-equalize] 히스토그램 평활화: 그레이 영상 명암 분포를 고르게 (equalizeHist)
Mat equalizeGray(const Mat& src)
{
    Mat dst;
    equalizeHist(src, dst);   // 입력은 CV_8UC1만 (컬러는 아래 ch05-equalize-color)
    return dst;
}
// [/snip]

// [snip:ch05-equalize-color] 컬러 영상 평활화: YCrCb로 바꿔 밝기(Y)만 평활화 (색 유지)
Mat equalizeColor(const Mat& src)
{
    Mat ycrcb;
    cvtColor(src, ycrcb, COLOR_BGR2YCrCb);
    vector<Mat> planes;
    split(ycrcb, planes);
    equalizeHist(planes[0], planes[0]);   // planes[0] = Y(밝기)
    merge(planes, ycrcb);
    Mat dst;
    cvtColor(ycrcb, dst, COLOR_YCrCb2BGR);
    return dst;
}
// [/snip]

// ---- 검사 ----
int main()
{
    Mat lenna = imread("lenna.bmp", IMREAD_GRAYSCALE);
    Mat hawkes = imread("hawkes.bmp", IMREAD_GRAYSCALE);
    Mat lennaColor = imread("lenna.bmp", IMREAD_COLOR);
    if (lenna.empty() || hawkes.empty() || lennaColor.empty()) { cerr << "Image load failed!" << endl; return -1; }

    uchar pv[] = { 0, 64, 128, 200, 255 };
    Mat px(1, 5, CV_8UC1, pv);

    // [밝기] +100: 200 -> 255(위 포화), -100: 64 -> 0(아래 포화)
    Mat b1 = brightness(px, 100);
    assert(b1.type() == CV_8UC1 && b1.size() == px.size());
    assert(b1.at<uchar>(0) == 100 && b1.at<uchar>(3) == 255 && b1.at<uchar>(4) == 255);
    assert(brightness(px, -100).at<uchar>(1) == 0);
    Vec3b bc = brightness(lennaColor, 300).at<Vec3b>(0, 0);   // 컬러: 세 채널 모두 255
    assert(bc[0] == 255 && bc[1] == 255 && bc[2] == 255);
    assert(norm(brightnessLoop(lenna, 100), brightness(lenna, 100), NORM_INF) == 0);
    assert(norm(brightnessLoop(lenna, -70), brightness(lenna, -70), NORM_INF) == 0);

    // [명암비] alpha=1: 64->0, 128->128, 200->255 / alpha=-0.5: 0->64, 255->192
    Mat c1 = contrast(px, 1.0f);
    assert(c1.type() == CV_8UC1);
    assert(c1.at<uchar>(1) == 0 && c1.at<uchar>(2) == 128 && c1.at<uchar>(3) == 255);
    Mat c2 = contrast(px, -0.5f);
    assert(c2.at<uchar>(0) == 64 && c2.at<uchar>(4) == 192);
    Mat prof = lenna + (lenna - 128) * 1.f;                   // 교수 예제 5-6 형태 (alpha = 1)
    assert(norm(prof, contrast(lenna, 1.0f), NORM_INF) <= 1);
    Vec3b cc = contrast(Mat(1, 1, CV_8UC3, Scalar(64, 128, 200)), 1.0f).at<Vec3b>(0, 0);
    assert(cc[0] == 0 && cc[1] == 128 && cc[2] == 255);      // 컬러: 세 채널 모두 적용 (B,G,R)

    // [히스토그램 계산] 256칸, 합 = 픽셀 수 (rows*cols)
    Mat g(10, 10, CV_8UC1, Scalar(50));
    g.rowRange(6, 10).setTo(200);                            // 60픽셀=50, 40픽셀=200
    Mat h = calcGrayHist(g);
    assert(h.type() == CV_32FC1 && h.total() == 256);
    assert(cvRound(h.at<float>(50)) == 60 && cvRound(h.at<float>(200)) == 40);
    assert(cvRound(sum(calcGrayHist(lenna))[0]) == lenna.rows * lenna.cols);

    // [히스토그램 그래프] 256x100 흰 배경, 최댓값 막대는 꼭대기까지, 나머지는 비율대로 (x100/max)
    Mat hi = getGrayHistImage(h);
    assert(hi.type() == CV_8UC1 && hi.cols == 256 && hi.rows == 100);
    assert(hi.at<uchar>(0, 50) == 0);                        // 최대 빈(50): 맨 위 y=0까지 검정 (0)
    assert(hi.at<uchar>(33, 200) == 0 && hi.at<uchar>(32, 200) == 255);  // 40/60*100 = 67픽셀 -> y=33..99
    assert(hi.at<uchar>(99, 0) == 255);                      // 빈 0은 0개 -> 흰색 (255)

    // [스트레칭] 최솟값 -> 0, 최댓값 -> 255
    double smin, smax;
    minMaxLoc(hawkes, &smin, &smax);
    assert(smin > 0 || smax < 255);                          // 입력이 실제로 좁은 범위인지(검사가 의미 있으려면)
    Mat st = stretch(hawkes);
    double dmin, dmax;
    minMaxLoc(st, &dmin, &dmax);
    assert(st.type() == CV_8UC1 && st.size() == hawkes.size());
    assert(dmin == 0 && dmax == 255);
    Mat st2;
    normalize(hawkes, st2, 0, 255, NORM_MINMAX);             // 한 줄 대안 (normalize)
    assert(norm(st, st2, NORM_INF) <= 1);

    // [엔드인 스트레칭] low 이하 0, high 이상 255, 사이는 직선 (low=64, high=200)
    Mat ei = endsInStretch(px, 64, 200);
    assert(ei.at<uchar>(0) == 0 && ei.at<uchar>(1) == 0 && ei.at<uchar>(3) == 255 && ei.at<uchar>(4) == 255);
    assert(ei.at<uchar>(2) == cvRound((128 - 64) * 255.0 / (200 - 64)));  // 120

    // [평활화] 같은 크기·타입, 밝기 순서 유지(단조), 최댓값 255
    Mat eq = equalizeGray(hawkes);
    assert(eq.type() == CV_8UC1 && eq.size() == hawkes.size());
    int mapTo[256];
    for (int i = 0; i < 256; i++) mapTo[i] = -1;
    for (int y = 0; y < hawkes.rows; y++)
        for (int x = 0; x < hawkes.cols; x++) {
            int s = hawkes.at<uchar>(y, x), d = eq.at<uchar>(y, x);
            assert(mapTo[s] == -1 || mapTo[s] == d);         // 같은 입력값 -> 같은 출력값 (LUT)
            mapTo[s] = d;
        }
    int prev = -1;
    for (int i = 0; i < 256; i++)
        if (mapTo[i] >= 0) { assert(mapTo[i] >= prev); prev = mapTo[i]; }
    assert(prev == 255);

    // [컬러 평활화] 컬러 유지, Y 채널만 equalizeHist
    Mat ceq = equalizeColor(lennaColor);
    assert(ceq.type() == CV_8UC3 && ceq.size() == lennaColor.size());
    Mat ycc;
    cvtColor(lennaColor, ycc, COLOR_BGR2YCrCb);
    vector<Mat> ch;
    split(ycc, ch);
    Mat yEq, ceqY;
    equalizeHist(ch[0], yEq);
    cvtColor(ceq, ycc, COLOR_BGR2YCrCb);
    extractChannel(ycc, ceqY, 0);
    assert(norm(yEq, ceqY, NORM_L1) / yEq.total() < 3.0);    // 실측 1.8: BGR 왕복의 포화·반올림 오차만 (Y)
    assert(norm(ch[0], ceqY, NORM_L1) / yEq.total() > 10.0); // 실측 22.5: 원본 Y와는 확실히 다름 (평활화됨)

    cout << "ch05 all checks passed" << endl;
    return 0;
}
