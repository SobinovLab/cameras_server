#pragma once

#include <atomic>
#include <string>
#include <thread>

#include "Logger.h"
#include "SharedQueue.h"
#include "Frame.h"



/* Deprecated
#include "SpinGenApi/SpinnakerGenApi.h"
#include "SpinVideo.h"

#ifdef _DEBUG
#pragma comment(lib, "Spinnakerd_v140.lib")
#pragma comment(lib, "SpinVideod_v140.lib")
#else
#pragma comment(lib, "Spinnaker_v140.lib")
#pragma comment(lib, "SpinVideo_v140.lib")
#endif
*/

class FrameSavingBuffer
{
public:
	// dn has to end with separator '/'
	FrameSavingBuffer(
		const std::string cn, const std::string dn,
		const float fr,
		const int iw, const int ih);
	~FrameSavingBuffer();

	void add(const Frame& frame);

	std::atomic<bool> terminate = false;
	std::atomic<bool> stop_request = false;

	void stop_wait();  // will lock if none terminates or requests stop
	void stop_terminate();
private:
	SharedQueue<Frame> q;
	std::thread* looping_thread = nullptr;

	const std::string camera_name;
	const std::string dirname;
	const float framerate;
	const int image_width;
	const int image_heigth;
	
	void start();  // runs at creation

	// internal loops
	void saving_loop_images();
	void saving_loop_videos();
	void saving_loop_videos_fill_in();

	// deprecated
	//void saving_loop_videos_spinnaker();

	// clear internal image buffer
	void release_clear_queue();

};

