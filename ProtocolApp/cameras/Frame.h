#pragma once

#include <stdio.h>
#include <string>
#include <opencv2/opencv.hpp>

class Frame
{
public:
	Frame(cv::Mat im, const UINT64 gts, const UINT64 ts, const UINT64 fi);
	Frame(const Frame& ff);
	~Frame();

	// image filename
	std::string image_filename(const std::string camera_name, const UINT64 time_start, const std::string ext = ".jpeg");

	// image time stamp
	UINT64 get_time_stamp();
	UINT64 get_time_stamp_from(const UINT64 time_stamp);
	UINT64 get_global_time_stamp();
	UINT64 get_frame_id();

	// save to file
	// full filename
	void save_image_cv2(const std::string filename);
	void save_image(const std::string filename);
	//void save_image_with_quality(const std::string filename, int quality = 95);
	
	// deprecated
	//void save_image_spinnaker(const std::string filename);

	// get for video
	cv::Mat get_image();

	// call when done using
	void release();

private:
	Frame() = delete;

	cv::Mat image;
	const UINT64 global_time_stamp;
	const UINT64 time_stamp;
	const UINT64 frame_id;
};

