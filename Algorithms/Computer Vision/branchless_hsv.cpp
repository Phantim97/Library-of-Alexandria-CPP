//Note requires opencv
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

#include "hsv_pixel.h"

cv::Mat rgb_to_hsv(const cv::Mat& img)
{
	CV_Assert(img.type() == CV_8UC3); //BGR, 8 bits per channel
	cv::Mat res = img.clone();

	for (int i = 0; i < res.rows; i++)
	{
		for (int j = 0; j < res.cols; j++)
		{
			bgr_to_hsv_pixel(img.at<cv::Vec3b>(i, j).val, res.at<cv::Vec3b>(i, j).val);
		}
	}

	return res;
}
