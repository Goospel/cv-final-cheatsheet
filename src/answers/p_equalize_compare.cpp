/* 예상 문제: 히스토그램 스트레칭 / 평활화 비교 + 드래그한 영역만 처리하기 (5장)
   (1) hawkes.bmp 를 그레이스케일로 불러온다.
   (2) 히스토그램 스트레칭 결과와 히스토그램 평활화 결과를 만든다.
   (3) 원본 / 스트레칭 / 평활화 영상과 각각의 히스토그램 그래프를 창에 표시한다.
   (4) 원본(src) 창에서 마우스로 드래그한 사각형 영역(ROI)만 평활화해 roi 창에 보인다 (드래그 중에는 사각형 표시).
       'm' 키: ROI 처리 방식을 평활화 <-> 스트레칭으로 바꾼다. 여러 번 드래그하면 결과가 누적된다.
   (5) 'r' 키: roi 결과를 원본으로 되돌린다. 's' 키: 결과 영상을 파일로 저장한다. ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

// ---- 마우스 상태는 전역 변수 (콜백 userdata 는 쓰지 않는다) ----
Mat gSrc;               // 원본 (그레이)
Mat gRoiResult;         // (4) ROI 처리 결과 (누적)
bool gDragging = false;
Point gStart;
bool gUseEqualize = true;   // true: 평활화, false: 스트레칭 (m key)

// 그레이 영상 히스토그램 (256칸, 읽을 때는 hist.at<float>(i)).
Mat calcGrayHist(const Mat& img)
{
    CV_Assert(img.type() == CV_8UC1);
    Mat hist;
    int channels[] = { 0 };
    int dims = 1;
    const int histSize[] = { 256 };
    float graylevel[] = { 0, 256 };
    const float* ranges[] = { graylevel };
    calcHist(&img, 1, channels, noArray(), hist, dims, histSize, ranges);
    return hist;
}

// 히스토그램 막대그래프 (256x100, 가장 큰 칸 = 높이 100).
Mat getGrayHistImage(const Mat& hist)
{
    CV_Assert(hist.type() == CV_32FC1 && hist.total() == 256);
    double histMax;
    minMaxLoc(hist, 0, &histMax);
    Mat imgHist(100, 256, CV_8UC1, Scalar(255));
    for (int i = 0; i < 256; i++) {
        line(imgHist, Point(i, 100),
            Point(i, 100 - cvRound(hist.at<float>(i) * 100 / histMax)), Scalar(0));
    }
    return imgHist;
}

// 히스토그램 스트레칭: 최솟값 -> 0, 최댓값 -> 255.
Mat stretch(const Mat& src)
{
    double gmin, gmax;
    minMaxLoc(src, &gmin, &gmax);
    if (gmax <= gmin) return src.clone();   // 한 가지 값뿐이면 늘릴 수 없음 (0으로 나누기 방지)
    Mat dst = (src - gmin) * 255 / (gmax - gmin);
    return dst;
}

void showRoiResult()
{
    imshow("roi", gRoiResult);
    imshow("roiHist", getGrayHistImage(calcGrayHist(gRoiResult)));
}

// (4) 드래그로 ROI 선택 -> 그 영역만 처리.
void onMouse(int event, int x, int y, int flags, void*)
{
    if (event == EVENT_LBUTTONDOWN) {
        gDragging = true;
        gStart = Point(x, y);
    }
    else if (event == EVENT_MOUSEMOVE && gDragging) {
        Mat view;
        cvtColor(gSrc, view, COLOR_GRAY2BGR);   // 매번 원본 복사본에 그려서 잔상이 남지 않음 (no trail)
        rectangle(view, gStart, Point(x, y), Scalar(0, 0, 255), 2);
        imshow("src", view);
    }
    else if (event == EVENT_LBUTTONUP && gDragging) {
        gDragging = false;
        imshow("src", gSrc);   // 사각형 지우기 (clear)

        Rect roi = Rect(gStart, Point(x, y)) & Rect(0, 0, gSrc.cols, gSrc.rows);   // 창 밖으로 끌어도 안전 (clip)
        if (roi.width < 2 || roi.height < 2) return;   // 클릭만 한 경우 무시 (too small)

        Mat part = gRoiResult(roi);   // part 는 gRoiResult 의 그 영역을 가리킨다 (복사 아님, shared)
        if (gUseEqualize) equalizeHist(part, part);
        else stretch(part).copyTo(part);
        cout << (gUseEqualize ? "Equalized" : "Stretched") << " ROI " << roi << endl;
        showRoiResult();
    }
}

int main()
{
    // (1) 그레이스케일로 읽기.
    gSrc = imread("hawkes.bmp", IMREAD_GRAYSCALE);
    if (gSrc.empty()) {
        cerr << "Image load failed!" << endl;
        return -1;
    }

    // (2) 스트레칭 / 평활화.
    Mat stretched = stretch(gSrc);
    Mat equalized;
    equalizeHist(gSrc, equalized);

    // (3) 영상 + 히스토그램 그래프 표시.
    imshow("src", gSrc);
    imshow("srcHist", getGrayHistImage(calcGrayHist(gSrc)));
    imshow("stretched", stretched);
    imshow("stretchedHist", getGrayHistImage(calcGrayHist(stretched)));
    imshow("equalized", equalized);
    imshow("equalizedHist", getGrayHistImage(calcGrayHist(equalized)));

    // (4) ROI 결과 창 + 마우스 콜백 (콜백 등록 전에 창이 있어야 함).
    gRoiResult = gSrc.clone();
    showRoiResult();
    setMouseCallback("src", onMouse);

    while (true) {
        int key = waitKey(0);
        if (key == 27) break;   // ESC

        // (4) ROI 처리 방식 전환.
        if (key == 'm' || key == 'M') {
            gUseEqualize = !gUseEqualize;
            cout << "ROI mode: " << (gUseEqualize ? "equalize" : "stretch") << endl;
        }
        // (5) 리셋.
        else if (key == 'r' || key == 'R') {
            gRoiResult = gSrc.clone();
            showRoiResult();
        }
        // (5) 저장.
        else if (key == 's' || key == 'S') {
            bool ok = imwrite("stretched.png", stretched)
                && imwrite("equalized.png", equalized)
                && imwrite("roi_result.png", gRoiResult);
            if (ok) cout << "Saved stretched.png, equalized.png, roi_result.png" << endl;
            else cerr << "Save failed!" << endl;
        }
    }

    destroyAllWindows();
    return 0;
}
