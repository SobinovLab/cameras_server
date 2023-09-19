#include "Frame.h"

#ifndef MY_CHARBUF_SIZE
#define MY_CHARBUF_SIZE 2000
#endif // !MY_CHARBUF_SIZE

using namespace std;

/*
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

*/

// CTOR
Frame::Frame(cv::Mat im, const UINT64 gts, const UINT64 ts, const UINT64 fi) :
	image(im),
	global_time_stamp(gts),
	time_stamp(ts),
	frame_id(fi)
{

}

// Creating a frame from another frame CTOR
Frame::Frame(const Frame& ff) :
	image(ff.image),
	global_time_stamp(ff.global_time_stamp),
	time_stamp(ff.time_stamp),
	frame_id(ff.frame_id)
{
}

// Empty CTOR (is this like a null ctor)
Frame::~Frame()
{

}

// Creates an image given the input args
std::string Frame::image_filename(const std::string camera_name, const UINT64 time_start, const std::string ext)
{
	char buf[MY_CHARBUF_SIZE];
	sprintf(buf, "%s_%.4f_image%llu%s",
		camera_name.c_str(),
		(time_stamp - time_start) / 1.E6,
		frame_id,
		ext.c_str());
	return buf;
}

// Getter
UINT64 Frame::get_time_stamp()
{
	return time_stamp;
}

// Time diff
UINT64 Frame::get_time_stamp_from(const UINT64 time_stamp)
{
	return time_stamp - time_stamp;
}

// Getter
UINT64 Frame::get_global_time_stamp()
{
	return global_time_stamp;
}

// Getter
UINT64 Frame::get_frame_id()
{
	return frame_id;
}

//void Frame::save_image_spinnaker(const std::string filename)
//{
//	// DEPRECATED
//	//Spinnaker::JPEGOption jpegoption;
//	//// Could not see the difference between 100% JPEG and the default 75% in the optput images
//	////jpegoption.quality = 100;
//
//	//try
//	//{
//	//	image->Save(filename.c_str(), jpegoption);
//	//}
//	//catch (const Spinnaker::Exception& me)
//	//{
//	//	string buf = "Image saving error. Image " + buf + " Error: " + me.what();
//	//	logError(buf.c_str());
//	//}
//
//}

// Saves image using opencv package -> start here to look at downgrading quality

void Frame::save_image_cv2(const std::string filename)
{
	//cv::Mat cvmat(image->GetHeight() + image->GetYPadding(), image->GetWidth() + image->GetXPadding(), CV_8UC3);

	//Spinnaker::ImageProcessor ip;

	//Spinnaker::ImagePtr imageconv = ip.Convert(image, Spinnaker::PixelFormat_BGR8);

	//cvmat.data = (uchar*)imageconv->GetData();
	cv::imwrite(filename, image);
}


/*
// CR added to save with lower quality and file size
void Frame::save_image_cv2(const std::string filename, int quality)
{
	std::vector<int> compression_params;
	compression_params.push_back(cv::IMWRITE_JPEG_QUALITY);
	compression_params.push_back(quality);
	cv::imwrite(filename, image, compression_params);
}*/


// Same as above
void Frame::save_image(const std::string filename)
{
	save_image_cv2(filename);
	// save_image_spinnaker(filename);
}

// Getter
cv::Mat Frame::get_image()
{
	return image;
}

void Frame::release()
{
	//// if the camera was reset, the image buffer is wiped
	//try
	//{
	//	image->Release();
	//}
	//catch (const Spinnaker::Exception& me)
	//{
	//	string buf = "Image releasing error. Image " + buf + " Error: " + me.what();
	//	logError(buf.c_str());
	//}
	image.release();
}
