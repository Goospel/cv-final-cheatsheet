// Setup check: press F5. A green window with the OpenCV version means the project is ready.
// Then delete everything here and paste a skeleton from the site.
#include "opencv2/opencv.hpp"
#if __has_include(<opencv2/geometry.hpp>)
#include <opencv2/geometry.hpp>   // OpenCV 5.0: getPerspectiveTransform etc.
#endif
#include <iostream>
using namespace cv;
using namespace std;

int main()
{
    cout << "OpenCV " << CV_VERSION << " OK" << endl;
    Mat img(160, 560, CV_8UC3, Scalar(40, 120, 40));
    putText(img, "OpenCV " CV_VERSION " OK", Point(20, 95), FONT_HERSHEY_SIMPLEX, 1.4, Scalar(255, 255, 255), 2);
    imshow("setup check", img);
    waitKey(3000);   // closes after 3 seconds (or any key)
    return 0;
}
