/*********************************************************************
*
* Description:
*    This class manages FLIR cameras through Spinnaker
*
*********************************************************************/
#pragma once

#include <windows.h>
#include <limits.h>
#include <atomic>
#include <stdio.h>
#include <conio.h>
#include <stdlib.h>
#include <chrono>
#include <string>
#include <fstream>

#include <opencv2/opencv.hpp>

#include "Spinnaker.h"
#include "SpinGenApi/SpinnakerGenApi.h"
#include "SpinVideo.h"

#include "Times.h"
#include "Logger.h"
#include "Directories.h"
#include "SharedQueue.h"

#ifdef _DEBUG
#pragma comment(lib, "Spinnakerd_v140.lib")
#pragma comment(lib, "SpinVideod_v140.lib")
#else
#pragma comment(lib, "Spinnaker_v140.lib")
#pragma comment(lib, "SpinVideo_v140.lib")
#endif


class FlirFrame
{
public:
	FlirFrame(Spinnaker::ImagePtr im, const UINT64 gts);
	FlirFrame(const FlirFrame& ff);
	~FlirFrame();

	// image filename
	std::string image_filename(const std::string camera_name, const UINT64 time_start, const std::string ext=".jpeg");

	// image time stamp
	UINT64 get_time_stamp();
	UINT64 get_time_stamp_from(const UINT64 time_stamp);
	UINT64 get_global_time_stamp();
	UINT64 get_frame_id();

	// save to file
	// full filename
	void save_image_spinnaker(const std::string filename);
	void save_image_cv2(const std::string filename);
	void save_image(const std::string filename);

	// get for video
	Spinnaker::ImagePtr get_image();

	// call when done using
	void release();

private:
	FlirFrame() = delete;

	Spinnaker::ImagePtr image;
	const UINT64 global_time_stamp;
};


class FlirCamerasSavingBuffer
{
public:
	// dn has to end with separator '/'
	FlirCamerasSavingBuffer(const std::string cn, const std::string dn, const float framerate);
	~FlirCamerasSavingBuffer();

	void add(const FlirFrame& flirFrame);

	std::atomic<bool> terminate = false;
	std::atomic<bool> stop_request = false;

	void stop_wait();  // will lock if none terminates or requests stop
	void stop_terminate();
private:
	SharedQueue<FlirFrame> q;
	std::thread* looping_thread = nullptr;

	const std::string camera_name;
	const std::string dirname;
	const float framerate;
	
	void start();  // runs at creation

	// internal loops
	void saving_loop_images();
	void saving_loop_videos();

	// clear internal image buffer
	void release_clear_queue();

};



class FlirCameras
{
	public:
		// settings variables
		std::string base_directory = "./";
		long int next_image_grab_timeout = 500;  // ms

		// data
		std::vector<std::string> camera_names;

		// init deinit
		FlirCameras();
		~FlirCameras();

		int init();
		void release();
		bool isInitialized();
		bool areImagesDoneSaving();
		// locks the thread until the images are done saving or timeout
		void waitUntilImagesFinishSaving(const long maxPeriodSecs=1);

		// reference camera API
		int set_reference_camera(const std::string serial);
		int set_reference_camera(const char* serial);
		int set_reference_camera(const int serial);
		int set_reference_camera();
		int set_reference_camera_by_index(const int ind);

		int get_reference_camera_index();
		std::string get_reference_camera();

		// accessing private structures
		unsigned int get_number_of_cameras();

		//-------- capture - ALL need cameras initialized
		void capture_image(const unsigned int camnum);
		void capture_image(const unsigned int camnum, const std::string filename, std::vector<std::string> nested_dirnames);

		// captures into base directory
		void capture_images();
		// evokes the vector overload with one element vector
		void capture_images(std::string dirname);
		void capture_images(std::vector<std::string> nested_dirnames);

		// capture from all cameras using trial-based filenaming and directory structure, see _save_image overloads
		// all of these need set_synced_capture_settings run beforehand to run
		// capture and save in the same thread
		void synced_capture(const unsigned long long numimages, const double framerate, 
			const std::string trial_name="");
		// save images in separate threads
		void synced_capture_async(const unsigned long long numimages, const double framerate, 
			const std::string trial_name = "", const bool make_csv=false);
		// save images in separate threads
		void synced_capture_async(const double framerate, const std::string trial_name="", 
			const bool make_csv=false);

		// buffered queue capture
		void synced_capture_bq(const unsigned long long numimages, const double framerate,
			const std::string trial_name = "", const bool make_csv = false);
		// overload without limit of images
		void synced_capture_bq(const double framerate, const std::string trial_name = "",
			const bool make_csv = false);

		void capture_one_camera(const unsigned int camnum, const unsigned int numimages, const double framerate, 
			const std::string trial_name, const bool make_csv = false);
		void capture_one_camera(const unsigned int camnum, const unsigned int numimages, const double framerate, const bool make_csv = false);


		//-------- run and stop cameras 
		// need the cameras to be initialized before running
		void stop_continuous_capture();

		// settings -- sets
		void set_default_settings();
		int set_synced_capture_settings(const double framerate);
		int set_capture_one_camera_settings(const unsigned int camnum, const double framerate);

		//-------- settings -- individual
		// framerate
		std::vector<int> set_framerate(const double fr);

		void set_exposure_auto_continuous();
		void set_exposure_time(const double time);
		int set_exposure(const std::string exposure);

		void set_gain_auto();
		void set_gain(const double gain);
		int set_gain(const std::string gain);

		void set_trigger_mode_on();
		void set_trigger_mode_off();

		void set_acquisition_mode_continuous();
		void set_acquisition_mode_singleframe();
		void set_acquisition_mode_multiframe(const int numimages);

		void set_pixelformat_rg8();
	private:
		std::atomic<bool> _bIsInitialized = false;
		// control variables set through functions
		std::atomic<bool> _stop_continuous_capture = false;
		std::atomic<bool> _imagesDoneSaving = true;

		// Spinnaker controls
		Spinnaker::SystemPtr spkr_system;
		Spinnaker::CameraList spkr_camera_list;

		// reference camera
		int reference_cam_ind = -1;
		std::string reference_cam_serial = "";

		// dump of timestamps to one file
		static void _save_timestamps_to_csv(const std::string filename, 
			const std::vector<UINT64> frame_ids, const std::vector<UINT64 > time_stamps, 
			const UINT64 time_start, const std::vector<UINT64> time_stamps_global);
		// dump of timestamp series from all cameras
		void _save_timestamps_to_csv_all_cameras(const std::string trial_name,
			const std::vector<std::vector<UINT64>> frame_ids, const std::vector<std::vector<UINT64>> time_stamps, 
			const std::vector<UINT64> time_start, const std::vector<std::vector<UINT64>> time_stamps_global);
		// dump of timestamp series from one camera
		void _save_timestamps_to_csv_one_camera(
			const std::vector<std::string> nested_dirnames, const std::string camera_name,
			const std::vector<UINT64> frame_ids, const std::vector<UINT64> time_stamps, 
			const UINT64 time_start, const std::vector<UINT64> time_stamps_global);

		//-------- images handling
		// saves to a file-directory structure for trials. Thread-safe
		static void _save_image_trial(const UINT64 time_start, const std::string base_directory, 
			const std::string camera_name, const std::string trial_name, Spinnaker::ImagePtr image);
		// Saves an image in the desired folder with provided filename and handles exceptions. Thread safe
		static void _save_image(const std::string filename, Spinnaker::ImagePtr image, 
			const std::vector<std::string> nested_dirnames = {});

		// assorted functions
		void _set_camera_names();

		void _init_all_cameras();

		// settings
		void _start_acquisition_all_cameras();
		void _stop_acquisition_all_cameras();

		//-------- STATIC
		static std::vector<std::string> _trialCameraDirectoryOrder(const std::string base_directory,
			const std::string camera_name, const std::string trial_name);
		static std::string _imageFilename(const std::string camera_name, const double time, const uint64_t id,
			const std::string ext = ".jpeg");
		// default image filename from structures and class instances
		static std::string _imageFilename(const std::string camera_name, const Spinnaker::ImagePtr image,
			const UINT64 time_start);

		// calculate the next image grab timeout based on framerate and next_image_grab_timeout
		UINT64 estimate_best_next_image_grab_timeout(const double framerate=0);
};
