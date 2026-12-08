/* 예상 문제: 밝기·명암비 트랙바 두 개 + 실시간 히스토그램 (5장)
   (1) lenna.bmp 를 그레이스케일로 불러온다.
   (2) 트랙바 두 개: brightness(-100 ~ +100), contrast(alpha -1.0 ~ +2.0, 0.1 단위).
   (3) dst = src + (src - 128) * alpha + brightness 로 바꾸고 0 ~ 255 를 넘지 않게 한다.
   (4) 결과 영상의 히스토그램을 다른 창에 그리고, 트랙바를 움직이면 둘 다 바로 바뀐다.
   (5) 'r' 키: 두 트랙바를 처음 값으로. 's' 키: 결과를 bc.png 로 저장. ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

// 트랙바는 0 이상 정수만 되므로 오프셋을 둔다: brightness = pos - 100, alpha = (pos - 10) / 10.
int gBrightPos = 100;   // 0 ~ 200, 처음 = 밝기 0.
int gAlphaPos = 10;     // 0 ~ 30,  처음 = alpha 0.0 (원본 그대로).

// (2) 트랙바를 움직이면 호출되어 위치를 전역에 기록 (그리기는 루프에서).
void onBright(int pos, void*) { gBrightPos = pos; }
void onAlpha(int pos, void*) { gAlphaPos = pos; }

// (3) 명암비 + 밝기. saturate_cast 로 0 ~ 255 를 넘지 않게.
Mat brightContrast(const Mat& src, int brightness, double alpha)
{
    Mat dst(src.size(), CV_8UC1);
    for (int y = 0; y < src.rows; y++)
        for (int x = 0; x < src.cols; x++) {
            int v = src.at<uchar>(y, x);
            dst.at<uchar>(y, x) = saturate_cast<uchar>(v + (v - 128) * alpha + brightness);
        }
    return dst;
}

// (4) 256 칸 히스토그램을 256 x 100 영상으로 그리기 (가장 큰 칸 = 높이 100).
Mat histImage(const Mat& gray)
{
    Mat hist;
    int channels[] = { 0 };
    int histSize[] = { 256 };
    float range[] = { 0, 256 };
    const float* ranges[] = { range };
    calcHist(&gray, 1, channels, Mat(), hist, 1, histSize, ranges);

    double maxVal = 0;
    minMaxLoc(hist, 0, &maxVal);
    Mat img(100, 256, CV_8UC1, Scalar(255));
    for (int i = 0; i < 256; i++) {
        int h = cvRound(hist.at<float>(i) * 100 / maxVal);   // at<float>(i): 4.x / 5.0 모두 동작.
        line(img, Point(i, 100), Point(i, 100 - h), Scalar(0));
    }
    return img;
}

int main()
{
    // (1)
    Mat src = imread("lenna.bmp", IMREAD_GRAYSCALE);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }

    // (2) 트랙바 두 개 (값 포인터는 nullptr, 값은 콜백에서 받는다).
    namedWindow("dst");
    createTrackbar("brightness", "dst", nullptr, 200, onBright);
    createTrackbar("contrast", "dst", nullptr, 30, onAlpha);
    setTrackbarPos("brightness", "dst", 100);   // 처음 위치 = 밝기 0.
    setTrackbarPos("contrast", "dst", 10);      // 처음 위치 = alpha 0.0.

    Mat dst;
    while (true) {
        // (3)(4) 매 루프 다시 계산하니 트랙바를 움직이면 바로 반영된다.
        int brightness = gBrightPos - 100;
        double alpha = (gAlphaPos - 10) / 10.0;
        dst = brightContrast(src, brightness, alpha);
        imshow("dst", dst);
        imshow("histogram", histImage(dst));

        int key = waitKey(30);
        if (key == 27) break;   // ESC
        if (key == 'r' || key == 'R') {          // (5) 리셋 (setTrackbarPos 가 콜백도 불러 전역 값이 같이 바뀐다).
            setTrackbarPos("brightness", "dst", 100);
            setTrackbarPos("contrast", "dst", 10);
        }
        else if (key == 's' || key == 'S') {     // (5) 저장.
            if (imwrite("bc.png", dst)) cout << "Saved bc.png (b=" << brightness << ", alpha=" << alpha << ")" << endl;
            else cerr << "Save failed!" << endl;
        }
    }
    destroyAllWindows();
    return 0;
}
