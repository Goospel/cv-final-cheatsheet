// 6장 부품: 산술 연산(add/subtract/addWeighted/absdiff), 비트 연산, 마스크 copyTo/setTo. 검사는 assert (GUI 없음).
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <cassert>
using namespace cv;
using namespace std;

// [snip:ch06-fit-size] 두 영상 크기·채널 맞추기: add/addWeighted/absdiff 전에 (다르면 실행 중 예외로 종료)
Mat fitTo(const Mat& img, const Mat& ref)
{
    Mat dst;
    resize(img, dst, ref.size());   // 크기를 ref와 같게 (resize)
    if (dst.channels() != ref.channels())
        cvtColor(dst, dst, ref.channels() == 1 ? COLOR_BGR2GRAY : COLOR_GRAY2BGR);   // 채널 수도 같게 (1 <-> 3)
    return dst;
}
// 사용: Mat src2fit = fitTo(src2, src1); addWeighted(src1, 0.5, src2fit, 0.5, 0, dst);
// [/snip]

int main()
{
    // [snip:ch06-arith] 덧셈·뺄셈·평균·차영상 (교수 예제 6-1, 두 영상은 크기·타입이 같아야 함)
    Mat src1 = imread("lenna256.bmp", IMREAD_GRAYSCALE);
    Mat src2 = imread("square.bmp", IMREAD_GRAYSCALE);
    if (src1.empty() || src2.empty()) { cerr << "Image load failed!" << endl; return -1; }

    Mat dst1, dst2, dst3, dst4;
    add(src1, src2, dst1);                        // src1 + src2, 255 넘으면 255
    subtract(src1, src2, dst2);                   // src1 - src2, 0 미만이면 0
    addWeighted(src1, 0.5, src2, 0.5, 0, dst3);   // 0.5*src1 + 0.5*src2 + 0 (평균, 블렌딩)
    absdiff(src1, src2, dst4);                    // |src1 - src2| (차영상: 달라진 곳만 밝게)
    // [/snip]

    // ---- 검사: 산술 (픽셀마다 직접 계산한 값과 비교) ----
    assert(dst1.size() == src1.size() && dst1.type() == CV_8UC1);
    int sat = 0;
    for (int y = 0; y < src1.rows; y++)
        for (int x = 0; x < src1.cols; x++) {
            int a = src1.at<uchar>(y, x), b = src2.at<uchar>(y, x);
            assert(dst1.at<uchar>(y, x) == saturate_cast<uchar>(a + b));
            assert(dst2.at<uchar>(y, x) == saturate_cast<uchar>(a - b));
            assert(abs(dst3.at<uchar>(y, x) - (a + b) / 2.0) <= 0.5);
            assert(dst4.at<uchar>(y, x) == abs(a - b));
            if (a + b > 255) sat++;
        }
    assert(sat > 0);   // 포화가 실제로 일어나는 픽셀이 있어야 검사가 의미 있음 (positive control)

    // ---- 검사: 크기·채널 맞추기 (그레이 256x256 <-> 컬러 640x480) ----
    Mat big = imread("cat.bmp", IMREAD_COLOR);
    assert(!big.empty() && big.size() != src1.size());
    Mat fitted = fitTo(src1, big);
    assert(fitted.size() == big.size() && fitted.type() == big.type());
    Mat back = fitTo(big, src1);
    assert(back.size() == src1.size() && back.type() == src1.type());
    Mat blendTest;
    addWeighted(big, 0.5, fitted, 0.5, 0, blendTest);   // 맞춘 뒤에는 예외 없이 동작 (OK)
    assert(blendTest.size() == big.size());

    // [snip:ch06-bitwise] 비트 연산 AND/OR/XOR/NOT (교수 예제 6-2, 마스크로 영역 자르기에도 씀)
    Mat band, bor, bxor, bnot;
    bitwise_and(src1, src2, band);   // 둘 다 1인 비트만 1 (src2가 흰 곳만 src1 남김)
    bitwise_or(src1, src2, bor);     // 하나라도 1이면 1
    bitwise_xor(src1, src2, bxor);   // 서로 다르면 1
    bitwise_not(src1, bnot);         // 반전 (255 - 값)
    // [/snip]

    // ---- 검사: 비트 연산 ----
    for (int y = 0; y < src1.rows; y++)
        for (int x = 0; x < src1.cols; x++) {
            uchar a = src1.at<uchar>(y, x), b = src2.at<uchar>(y, x);
            assert(band.at<uchar>(y, x) == (a & b) && bor.at<uchar>(y, x) == (a | b));
            assert(bxor.at<uchar>(y, x) == (a ^ b) && bnot.at<uchar>(y, x) == (uchar)~a);
        }

    // [snip:ch06-mask-copyto] 마스크 합성: 마스크 흰 곳만 다른 영상에 붙이기 (copyTo, 세 영상 크기 같아야 함)
    Mat plane = imread("airplane.bmp", IMREAD_COLOR);
    Mat mask = imread("mask_plane.bmp", IMREAD_GRAYSCALE);   // 마스크는 꼭 GRAYSCALE(CV_8UC1)로 읽기 (컬러면 오류).
    Mat field = imread("field.bmp", IMREAD_COLOR);
    if (plane.empty() || mask.empty() || field.empty()) { cerr << "Image load failed!" << endl; return -1; }

    plane.copyTo(field, mask);   // mask != 0 인 픽셀만 plane -> field 로 복사 (copy)
    // [/snip]

    // ---- 검사: 마스크 copyTo (마스크 흰 곳 = 비행기, 검은 곳 = 들판 그대로) ----
    Mat fieldOrig = imread("field.bmp", IMREAD_COLOR);
    assert(mask.type() == CV_8UC1);
    int in = countNonZero(mask);
    assert(in > 0 && in < (int)mask.total());
    for (int y = 0; y < mask.rows; y++)
        for (int x = 0; x < mask.cols; x++) {
            Vec3b expect = mask.at<uchar>(y, x) ? plane.at<Vec3b>(y, x) : fieldOrig.at<Vec3b>(y, x);
            assert(field.at<Vec3b>(y, x) == expect);
        }

    // [snip:ch06-mask-setto] 마스크 칠하기: 마스크 흰 곳만 한 색으로 (setTo, 크기 같아야 함)
    Mat lenna = imread("lenna.bmp", IMREAD_COLOR);
    Mat smile = imread("mask_smile.bmp", IMREAD_GRAYSCALE);
    if (lenna.empty() || smile.empty()) { cerr << "Image load failed!" << endl; return -1; }

    lenna.setTo(Scalar(0, 255, 255), smile);   // BGR (0,255,255) = 노란색 (yellow)
    // [/snip]

    // ---- 검사: setTo + 마스크 (마스크 흰 곳만 노란색) ----
    Mat lennaOrig = imread("lenna.bmp", IMREAD_COLOR);
    assert(countNonZero(smile) > 0);
    for (int y = 0; y < smile.rows; y++)
        for (int x = 0; x < smile.cols; x++) {
            Vec3b expect = smile.at<uchar>(y, x) ? Vec3b(0, 255, 255) : lennaOrig.at<Vec3b>(y, x);
            assert(lenna.at<Vec3b>(y, x) == expect);
        }

    cout << "ch06 all checks passed" << endl;
    return 0;
}
