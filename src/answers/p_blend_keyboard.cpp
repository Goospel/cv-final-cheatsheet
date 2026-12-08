/* 예상 문제: 두 영상 블렌딩을 키보드로 조절하기 (6장 addWeighted)
   (1) field.bmp, airplane.bmp 두 컬러 영상을 불러와 크기를 맞춘다.
   (2) dst = alpha * src1 + (1 - alpha) * src2 로 합성해 창에 보이고, 현재 alpha 값을 화면에 글자로 표시한다.
   (3) '+' 키: alpha 0.1 증가, '-' 키: alpha 0.1 감소 (0.0 ~ 1.0 범위를 넘지 않게).
   (4) 'r' 키: alpha 를 처음 값 0.5 로 되돌린다.
   (5) 's' 키: 현재 합성 영상을 blend.png 로 저장한다. ESC 키: 종료.
*/
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <algorithm>
using namespace cv;
using namespace std;

int main()
{
    // (1) 두 영상 읽기 + 크기 맞추기 (크기가 다르면 addWeighted 가 예외로 종료).
    Mat src1 = imread("field.bmp", IMREAD_COLOR);
    Mat src2 = imread("airplane.bmp", IMREAD_COLOR);
    if (src1.empty() || src2.empty()) {
        cerr << "Image load failed!" << endl;
        return -1;
    }
    resize(src2, src2, src1.size());

    int step = 5;   // alpha = step / 10.0 (0.1을 계속 더하면 소수 오차가 쌓여서 정수로 센다)
    Mat dst;

    while (true) {
        // (2) 합성 + alpha 값 표시 (글자는 보기용 복사본에만 그린다).
        double alpha = step / 10.0;
        addWeighted(src1, alpha, src2, 1.0 - alpha, 0, dst);

        Mat view = dst.clone();
        putText(view, cv::format("alpha = %.1f", alpha), Point(10, 30),
            FONT_HERSHEY_SIMPLEX, 1.0, Scalar(0, 0, 255), 2);
        imshow("blend", view);

        int key = waitKey(0);
        if (key == 27) break;   // ESC

        // (3) alpha 증가/감소, 0~10 단계로 제한 (= 0.0 ~ 1.0).
        if (key == '+' || key == '=') step = min(step + 1, 10);
        else if (key == '-' || key == '_') step = max(step - 1, 0);

        // (4) 리셋.
        else if (key == 'r' || key == 'R') step = 5;

        // (5) 저장 (글자 없는 합성 영상).
        else if (key == 's' || key == 'S') {
            if (imwrite("blend.png", dst)) cout << "Saved blend.png (alpha = " << alpha << ")" << endl;
            else cerr << "Save failed!" << endl;
        }
    }

    destroyAllWindows();
    return 0;
}
