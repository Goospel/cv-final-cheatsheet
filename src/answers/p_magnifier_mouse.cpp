/* 예상 문제: 마우스 돋보기 (8장 크기 변환 resize 보간법 + 마우스 이동 + 키보드)
   (1) lenna.bmp 를 불러와 창에 띄운다.
   (2) 마우스를 움직이면 커서 주변 80 x 80 영역을 배율만큼 확대(resize)해 "zoom" 창에 보여 준다.
   (3) 원본 창에는 지금 확대 중인 영역을 초록 사각형으로 표시한다 (사각형이 잔상으로 남으면 안 된다).
   (4) 커서가 가장자리에 있어도 영역이 영상 밖으로 나가지 않게 안쪽으로 밀어 넣는다.
   (5) '1' 최근접, '2' 양선형, '3' 3차 보간. '+' / '-' 키: 배율 2 ~ 8. 's' 키: zoom.png 저장. ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <algorithm>
using namespace cv;
using namespace std;

Point gCursor(-1, -1);   // 콜백은 좌표만 기록, 그리기는 루프에서.

void onMouse(int event, int x, int y, int, void*)
{
    if (event == EVENT_MOUSEMOVE) gCursor = Point(x, y);
}

// (2)(4) center 주변 side x side 영역. 영상 밖으로 나가면 안쪽으로 민다 (영상이 더 작으면 영상 전체).
Rect zoomRect(Point center, int side, Size img)
{
    int w = min(side, img.width), h = min(side, img.height);
    int x = min(max(center.x - w / 2, 0), img.width - w);
    int y = min(max(center.y - h / 2, 0), img.height - h);
    return Rect(x, y, w, h);
}

int main()
{
    // (1)
    Mat src = imread("lenna.bmp", IMREAD_COLOR);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }
    namedWindow("src");
    setMouseCallback("src", onMouse);
    gCursor = Point(src.cols / 2, src.rows / 2);

    int scale = 4;
    int interp = INTER_LINEAR;
    const char* interpName = "linear";
    Mat zoom;

    while (true) {
        // (2)(4) 확대할 영역 -> resize.
        Rect r = zoomRect(gCursor, 80, src.size());
        resize(src(r), zoom, Size(), scale, scale, interp);

        // (3) 사각형은 매번 원본의 복사본에 그린다 = 잔상 없음.
        Mat view = src.clone();
        rectangle(view, r, Scalar(0, 255, 0), 2);
        imshow("src", view);

        Mat zview = zoom.clone();
        putText(zview, cv::format("x%d %s", scale, interpName), Point(10, 30),
            FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 0, 255), 2);
        imshow("zoom", zview);

        int key = waitKey(30);
        if (key == 27) break;   // ESC
        // (5) 보간법.
        if (key == '1') { interp = INTER_NEAREST; interpName = "nearest"; }
        else if (key == '2') { interp = INTER_LINEAR; interpName = "linear"; }
        else if (key == '3') { interp = INTER_CUBIC; interpName = "cubic"; }
        // (5) 배율 2 ~ 8.
        else if (key == '+' || key == '=') scale = min(scale + 1, 8);
        else if (key == '-' || key == '_') scale = max(scale - 1, 2);
        // (5) 저장 (글자 없는 확대 영상).
        else if (key == 's' || key == 'S') {
            if (imwrite("zoom.png", zoom)) cout << "Saved zoom.png" << endl;
            else cerr << "Save failed!" << endl;
        }
    }
    destroyAllWindows();
    return 0;
}
