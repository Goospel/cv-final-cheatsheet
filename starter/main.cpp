// Setup check: press F5. A green window with the OpenCV version means the project is ready.
// It also shows the folder to put image/video files in (F5 runs the program there).
// Then delete everything here and paste a skeleton from the site.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
#include <direct.h>   // _getcwd
using namespace cv;
using namespace std;

int main()
{
    char dir[1024] = "?";
    _getcwd(dir, sizeof(dir));
    cout << "OpenCV " << CV_VERSION << " OK" << endl;
    cout << "Put image/video files in: " << dir << endl;
    Mat img(220, 900, CV_8UC3, Scalar(40, 120, 40));
    putText(img, "OpenCV " CV_VERSION " OK", Point(20, 70), FONT_HERSHEY_SIMPLEX, 1.4, Scalar(255, 255, 255), 2);
    putText(img, "Put image/video files in this folder:", Point(20, 130), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(255, 255, 255), 1);
    putText(img, dir, Point(20, 170), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 255, 255), 1);   // non-ASCII letters show as '?'
    imshow("setup check", img);
    waitKey(5000);   // closes after 5 seconds (or any key)
    return 0;
}
