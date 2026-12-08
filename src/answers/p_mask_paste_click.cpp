/* 예상 문제: 클릭한 위치에 비행기를 마스크로 합성하기 (6장 마스크 copyTo + 마우스)
   (1) field.bmp(배경), airplane.bmp(비행기), mask_plane.bmp(비행기 모양 흰색 마스크)를 불러온다.
   (2) 마스크의 흰 부분을 감싸는 사각형만큼 비행기와 마스크를 잘라 둔다.
   (3) 배경 창을 왼쪽 클릭하면 그 점이 비행기 중심이 되게 마스크 모양만 배경에 붙인다 (여러 번 가능).
   (4) 비행기가 영상 밖으로 나가면 나가는 부분만 잘라 내고 붙인다 (프로그램이 죽으면 안 된다).
   (5) 'r' 키: 처음 배경으로 되돌린다. 's' 키: composite.png 로 저장. ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

Mat gField, gCanvas, gPlane, gPlaneMask;   // 콜백에서 쓰려고 전역.

// (3)(4) center 가 obj 의 중심이 되게 mask 부분만 dst 에 복사. 밖으로 나간 부분은 잘라 낸다.
void pasteObject(Mat& dst, const Mat& obj, const Mat& mask, Point center)
{
    Rect target(center.x - obj.cols / 2, center.y - obj.rows / 2, obj.cols, obj.rows);
    Rect inside = target & Rect(0, 0, dst.cols, dst.rows);   // 영상 안에 들어오는 부분만.
    if (inside.empty()) return;
    Rect from = inside - target.tl();                        // obj 기준 좌표로 옮긴 같은 영역.
    obj(from).copyTo(dst(inside), mask(from));               // mask 가 0 아닌 픽셀만 복사.
}

void onMouse(int event, int x, int y, int, void*)
{
    if (event == EVENT_LBUTTONDOWN) {
        pasteObject(gCanvas, gPlane, gPlaneMask, Point(x, y));
        imshow("composite", gCanvas);
    }
}

int main()
{
    // (1) 세 영상 읽기 (마스크는 1채널로 읽어야 copyTo 의 mask 로 쓸 수 있다).
    gField = imread("field.bmp", IMREAD_COLOR);
    Mat plane = imread("airplane.bmp", IMREAD_COLOR);
    Mat mask = imread("mask_plane.bmp", IMREAD_GRAYSCALE);
    if (gField.empty() || plane.empty() || mask.empty()) {
        cerr << "Image load failed!" << endl;
        return -1;
    }

    // (2) 마스크의 흰 부분을 감싸는 사각형으로 자르기 (흰색 = 128 보다 큰 픽셀).
    Rect box = boundingRect(mask > 128);
    gPlane = plane(box).clone();
    gPlaneMask = mask(box).clone();

    gCanvas = gField.clone();
    namedWindow("composite");
    setMouseCallback("composite", onMouse);
    imshow("composite", gCanvas);

    while (true) {
        int key = waitKey(0);
        if (key == 27) break;   // ESC
        if (key == 'r' || key == 'R') {          // (5) 리셋.
            gCanvas = gField.clone();
            imshow("composite", gCanvas);
        }
        else if (key == 's' || key == 'S') {     // (5) 저장.
            if (imwrite("composite.png", gCanvas)) cout << "Saved composite.png" << endl;
            else cerr << "Save failed!" << endl;
        }
    }
    destroyAllWindows();
    return 0;
}
