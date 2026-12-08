// 뼈대 1: 영상 읽기 -> 그레이 변환 -> 표시 -> 저장.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform 등.
#endif
#include <iostream>
using namespace cv;
using namespace std;

int main()
{
    // 영상 읽기 (실행 파일 기준 작업 폴더 = 프로젝트 폴더에 lenna.bmp를 둔다)
    Mat src = imread("lenna.bmp", IMREAD_COLOR);
    if (src.empty()) { cerr << "Image load failed!" << endl; return -1; }

    // 그레이스케일 변환 (처음부터 그레이로 읽으려면 imread(..., IMREAD_GRAYSCALE))
    Mat gray;
    cvtColor(src, gray, COLOR_BGR2GRAY);

    // 여기서 처리 ----------------------------------
    Mat dst = gray.clone();
    // ----------------------------------------------

    imshow("src", src);
    imshow("dst", dst);

    // 결과 저장 (확장자로 형식이 정해진다)
    if (!imwrite("result.bmp", dst)) cerr << "imwrite failed!" << endl;

    waitKey(0);   // 키를 누를 때까지 창 유지.
    return 0;
}
