#include "FrameSavingBuffer.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

#include <string>
#include <iostream>
#include <fstream>
#include <queue>
#include <opencv2/opencv.hpp>


#ifndef MY_CHARBUF_SIZE
#define MY_CHARBUF_SIZE 2000
#endif // !MY_CHARBUF_SIZE

using namespace std;


FrameSavingBuffer::FrameSavingBuffer(
	const std::string cn, const std::string dn,
	const float fr,
	const int iw, const int ih) :
	camera_name(cn), dirname(dn), framerate(fr), image_width(iw), image_heigth(ih)
{
	start();
}

FrameSavingBuffer::~FrameSavingBuffer()
{
	stop_terminate();
}

void FrameSavingBuffer::add(const Frame& flirFrame)
{
	q.enqueue(flirFrame);
}

void FrameSavingBuffer::start()
{
	if (looping_thread) {
		logError("Cannot start camera saving buffer. Terminate first.");
		return;
	}

	// IMAGES
	//looping_thread = new thread(&FrameSavingBuffer::saving_loop_images, this);

	// VIDEOS
	//looping_thread = new thread(&FrameSavingBuffer::saving_loop_videos, this);
	// VIDEOS - fil in empty
	looping_thread = new thread(&FrameSavingBuffer::saving_loop_videos_fill_in, this);
}

void FrameSavingBuffer::stop_wait()
{
	if (!looping_thread)
		return;

	looping_thread->join();
	looping_thread = nullptr;
}

void FrameSavingBuffer::stop_terminate()
{
	if (!looping_thread)
		return;

	terminate = true;
	looping_thread->join();
	looping_thread = nullptr;
}

void FrameSavingBuffer::saving_loop_images()
{
	// timestamps file
	string timestamps_filename = dirname + camera_name + ".csv";
	ofstream fo(timestamps_filename);
	fo << "Frame #, Time stamp (msec), Global Time Stamp (msec)\n";

	// buffers
	string filename;
	UINT64 time_start;
	char buf_c[MY_CHARBUF_SIZE];
	bool first_frame = true;
	while (!terminate) {
		if (!q.empty()) {
			Frame ff(q.dequeue());

			if (first_frame) {
				first_frame = false;
				time_start = ff.get_time_stamp();
			}

			// SAVE
			filename = dirname + ff.image_filename(camera_name, time_start);

			ff.save_image(filename);

			// write to log
			fo << ff.get_frame_id();
			sprintf(buf_c, "%.3f", ff.get_time_stamp() / 1.E6);  // can get nanoseconds, but why?
			fo << ", " << buf_c;
			fo << ", " << ff.get_global_time_stamp();
			fo << "\n";

			// release data
			ff.release();
		}
		else if (stop_request)
			break;
	}

	// clear up residual
	release_clear_queue();
}


// Another option:
// https://stackoverflow.com/questions/61260182/how-to-output-x265-compressed-video-with-cv2-videowriter
void FrameSavingBuffer::saving_loop_videos()
{

	// timestamps file
	string timestamps_filename = dirname + camera_name + ".csv";
	ofstream fo(timestamps_filename);
	fo << "Frame #, Time stamp (msec), Global Time Stamp (msec)\n";

	// video
	string video_filename = dirname + camera_name + ".mp4";
	cv::VideoWriter video;
	//int fourcc = cv::VideoWriter::fourcc('m', 'p', '4', 'v');     // Get Codec Type- Int form
	int fourcc = cv::VideoWriter::fourcc('h', '2', '6', '4');     // Get Codec Type- Int form
	// int fourcc = cv::VideoWriter::fourcc('h', '2', '6', '5');     // Get Codec Type- Int form -- not supported

	// cv::Size S(2048, 1536);
	cv::Size S(image_width, image_heigth);

	video.open(video_filename, fourcc, framerate, S, true);
	if (!video.isOpened()) {
		logError("Video opening error.");
		return;
	}

	// Change compression quality
	//video.set(cv::VIDEOWRITER_PROP_QUALITY, 95);

	// buffers
	UINT64 time_start;
	char buf_c[MY_CHARBUF_SIZE];
	bool first_frame = true;
	while (!terminate) {
		if (!q.empty()) {
			Frame ff(q.dequeue());

			if (first_frame) {
				first_frame = false;
				time_start = ff.get_time_stamp();
			}

			// add to video
			video << ff.get_image();

			// write to log
			fo << ff.get_frame_id();
			sprintf(buf_c, "%.3f", ff.get_time_stamp() / 1.E6);  // can get nanoseconds, but why?
			fo << ", " << buf_c;
			fo << ", " << ff.get_global_time_stamp();
			fo << "\n";

			// release data
			ff.release();
		}
		else if (stop_request)
			break;
	}

	// clear up residual
	release_clear_queue();
}


void FrameSavingBuffer::saving_loop_videos_fill_in()
{
	// timestamps file
	string timestamps_filename = dirname + camera_name + ".csv";
	ofstream fo(timestamps_filename);
	fo << "Frame #, Time stamp (msec), Global Time Stamp (msec)\n";

	// video
	string video_filename = dirname + camera_name + ".mp4";
	cv::VideoWriter video;
	//int fourcc = cv::VideoWriter::fourcc('m', 'p', '4', 'v');     // Get Codec Type- Int form
	//int fourcc = cv::VideoWriter::fourcc('h', '2', '6', '4');     // Get Codec Type- Int form
	//int fourcc = cv::VideoWriter::fourcc('h', '2', '6', '5');     // Get Codec Type- Int form -- not supported
	int fourcc = cv::VideoWriter::fourcc('F', 'M', 'P', '4');     

	// cv::Size S(2048, 1536);
	cv::Size S(image_width, image_heigth);

	int quality = 5;
	video.set(cv::VIDEOWRITER_PROP_QUALITY, quality);

	video.open(video_filename, fourcc, framerate, S, true);
	if (!video.isOpened()) {
		logError("Video opening error.");
		return;
	}



	// buffers
	UINT64 time_start;
	UINT64 prev_frame_id;
	char buf_c[MY_CHARBUF_SIZE];
	bool first_frame = true;
	while (!terminate) {
		if (!q.empty()) {
			Frame ff(q.dequeue());

			if (first_frame) {
				first_frame = false;
				time_start = ff.get_time_stamp();
				prev_frame_id = ff.get_frame_id() - 1;  // overflow, but followed by ++ anyway
			}

			while (++prev_frame_id < ff.get_frame_id())
				video << ff.get_image();

			// add to video
			video << ff.get_image();

			// write to log
			fo << ff.get_frame_id();
			sprintf(buf_c, "%.3f", ff.get_time_stamp() / 1.E6);  // can get nanoseconds, but why?
			fo << ", " << buf_c;
			fo << ", " << ff.get_global_time_stamp();
			fo << "\n";

			// release data
			ff.release();
		}
		else if (stop_request)
			break;
	}

	// clear up residual
	release_clear_queue();
}


//
//void FrameSavingBuffer::saving_loop_videos_spinnaker()
//{
//	// timestamps file
//	string timestamps_filename = dirname + camera_name + ".csv";
//	ofstream fo(timestamps_filename);
//	fo << "Frame #, Time stamp (msec), Global Time Stamp (msec)\n";
//
//	// video
//	string video_filename = dirname + camera_name;
//	Spinnaker::Video::SpinVideo video;
//	video.SetMaximumFileSize(0);
//
//	//// Uncompressed AVI
//	//Spinnaker::Video::AVIOption option;
//
//	// MPEG
//	Spinnaker::Video::MJPGOption option;
//	option.quality = 75;
//
//	//// H264
//	//Spinnaker::Video::H264Option option;
//	//option.bitrate = 50 * 1000 * 1000; 
//	//option.height = 1536;  // hardcoded
//	//option.width = 2048;
//
//	// common options
//	option.frameRate = framerate;
//
//	try {
//		video.Open(video_filename.c_str(), option);
//	}
//	catch (const Spinnaker::Exception& me) {
//		string buf = string("Video opening error: ") + me.what();
//		logError(buf.c_str());
//	}
//
//	// buffers
//	UINT64 time_start;
//	char buf_c[MY_CHARBUF_SIZE];
//	bool first_frame = true;
//	while (!terminate) {
//		if (!q.empty()) {
//			Frame ff(q.dequeue());
//
//			if (first_frame) {
//				first_frame = false;
//				time_start = ff.get_time_stamp();
//			}
//
//			// add to video
//			//video.Append(ff.get_image());
//
//			// write to log
//			fo << ff.get_frame_id();
//			sprintf(buf_c, "%.3f", ff.get_time_stamp() / 1.E6);  // can get nanoseconds, but why?
//			fo << ", " << buf_c;
//			fo << ", " << ff.get_global_time_stamp();
//			fo << "\n";
//
//			// release data
//			ff.release();
//		}
//		else if (stop_request)
//			break;
//	}
//
//	video.Close();
//
//	// clear up residual
//	release_clear_queue();
//}

void FrameSavingBuffer::release_clear_queue()
{
	while (!q.empty()) {
		q.dequeue().release();
	}
}
