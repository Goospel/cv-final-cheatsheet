// 자체 점검 A: 중간고사 답안(mid1_roi_hist.cpp, mid2_video_contrast.cpp)의 계산 함수를.
// 글자 그대로 복사해 assert로 검사한다. GUI 없음. 실패하면 abort(exit != 0).
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
#include <cassert>
using namespace cv;
using namespace std;

// ---- mid2_video_contrast.cpp 에서 복사 ----
// (3) 명암비 조절: dst = (1+alpha)*src - 128*alpha  (alpha>0 대비 증가, alpha<0 대비 감소)
Mat applyContrast(const Mat& src, double alpha)
{
    Mat dst;
    src.convertTo(dst, -1, 1 + alpha, -128 * alpha);   // convertTo가 0~255로 자동 포화(saturate_cast)
    return dst;
}

// ---- mid1_roi_hist.cpp 에서 복사 ----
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

// ---- 검사 ----
int main()
{
    // [명암비] 0~255 포화, 크기·타입 유지.
    uchar v[] = { 0, 128, 255 };
    Mat px(1, 3, CV_8UC1, v);
    Mat up = applyContrast(px, 1.0);             // (1+1)*v - 128
    assert(up.type() == CV_8UC1 && up.size() == px.size());
    assert(up.at<uchar>(0) == 0);                // -128 -> 0 (아래 포화)
    assert(up.at<uchar>(1) == 128);              // 128은 기준점이라 그대로.
    assert(up.at<uchar>(2) == 255);              // 382 -> 255 (위 포화)
    Mat down = applyContrast(px, -0.5);          // 0.5*v + 64
    assert(down.at<uchar>(0) == 64 && down.at<uchar>(2) == 192);
    assert(applyContrast(px, 0.0).at<uchar>(2) == 255);  // alpha 0 = 원본.

    Mat color(2, 2, CV_8UC3, Scalar(10, 128, 250));       // 동영상 프레임(컬러)도 그대로 처리.
    Mat cUp = applyContrast(color, 1.0);
    assert(cUp.type() == CV_8UC3);
    Vec3b c = cUp.at<Vec3b>(0, 0);
    assert(c[0] == 0 && c[1] == 128 && c[2] == 255);

    // [히스토그램] 60픽셀=50, 40픽셀=200
    Mat gray(10, 10, CV_8UC1, Scalar(50));
    gray.rowRange(6, 10).setTo(200);
    Mat hist = calcGrayHist(gray);
    assert(hist.total() == 256);
    assert(cvRound(hist.at<float>(50)) == 60 && cvRound(hist.at<float>(200)) == 40);
    assert(cvRound(sum(hist)[0]) == 100);

    // [그래프] 최댓값 막대 = 그래프 높이 전체, 나머지는 비율대로.
    Mat graph = drawHistImage(hist);
    assert(graph.rows == 100 && graph.cols == 256 && graph.type() == CV_8UC1);
    assert(countNonZero(graph.col(50)) == 0);             // 최댓값(60) 막대: 0~99행 전부 검정.
    assert(countNonZero(graph.col(200)) == 100 - 67);      // 40/60*100 = 67행 검정.
    assert(graph.at<uchar>(33, 200) == 0 && graph.at<uchar>(32, 200) == 255);
    assert(countNonZero(graph.col(0)) == 100);             // 0개 구간: 막대 없음.

    // 그래프 높이는 값 크기와 무관하게 최댓값 기준(2배로 늘려도 같은 그림)
    Mat graph2 = drawHistImage(hist * 2);
    assert(countNonZero(graph2 != graph) == 0);

    cout << "selftest A: all passed" << endl;
    return 0;
}
