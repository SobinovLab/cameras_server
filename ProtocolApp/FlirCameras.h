/*********************************************************************
*
* Description:
*    This class manages FLIR cameras through Spinnaker
*
*********************************************************************/
#pragma once

#include <windows.h>
#include <atomic>
#include <stdio.h>
#include <conio.h>
#include <stdlib.h>
#include <chrono>
#include <string>
#include <fstream>

#include "Spinnaker.h"

#include "Times.h"
#include "Logger.h"

#ifdef _DEBUG
#pragma comment(lib, "Spinnakerd_v140.lib")
#else
#pragma comment(lib, "Spinnaker_v140.lib")
#endif

#ifndef MY_DEBUG_VERBOSITY
#define MY_DEBUG_VERBOSITY 0
#endif  // MY_DEBUG_VERBOSITY

#define MY_CHARBUF_SIZE 1000
#define SPINNAKER_NEXT_IMAGE_WAIT 500


class FlirCameras
{
	public:
		// access variables
		atomic<bool> imagesDoneSaving;

		// init deinit
		FlirCameras();
		~FlirCameras();

		void init();
		void release();
		bool isInitialized();

		int set_reference_camera(const std::string serial);
		int set_reference_camera(const char* serial);
		int set_reference_camera(const int serial);
		int set_reference_camera();
		int set_reference_camera_by_index(const int ind);

		int get_reference_camera_index();
		std::string get_reference_camera();

		// accessing internal structures
		unsigned int get_number_of_cameras();

		// capture
		CString get_camera_trial_dirname(const char* camera_name);

		void capture_image(const unsigned int camnum);
		void capture_image(const unsigned int camnum, const char* filename);

		void capture_images();
		void capture_images(std::string dirname);

		void synced_capture_sequence(const long int numimages);
		void synced_capture_sequence_async(const long int numimages, const double framerate, const bool make_csv=false);
		void synced_capture_sequence_async();
		void capture_sequence_one_camera(const unsigned int camnum, const unsigned int numimages, const double framerate);

		// settings -- individual
		void set_framerate(const double fr);

		void set_exposure_auto_continuous();
		void set_exposure_time(const double time);
		int set_exposure(const string exposure);

		void set_gain_auto();
		void set_gain(const double gain);
		int set_gain(const string gain);

		void set_trigger_mode_on();
		void set_trigger_mode_off();

		void set_acquisition_mode_continuous();
		void set_acquisition_mode_singleframe();
		void set_acquisition_mode_multiframe(const int numimages);

		void set_pixelformat_rg8();

		// settings -- sets
		void set_default_settings();
		int set_sync_settings(const double framerate);

		// runstop -- need the cameras to be initialized before running
		virtual void run(double framerate, double gain, double exposure_time);
		virtual void stop();
		virtual void stop_continuous_capture();
		virtual void start_continuous_trial();

		// data
		std::vector<std::string> camera_names;
		atomic<unsigned int> trial_num;

		// directory and storage management
		void set_base_directory(const std::string s);

		// run a trial
		virtual void run_trial(const int numframes, const double framerate);

	private:
		atomic<bool> _bIsInitialized;

		// Spinnaker controls
		Spinnaker::SystemPtr spkr_system;
		Spinnaker::CameraList spkr_camera_list;

		// reference
		int reference_cam_ind;
		std::string reference_cam_serial;

		// directory and storage
		std::string base_directory;

		std::string _get_trial_name();
		void _make_trial_dir();
		void _make_camera_dirs();

		void _prepare_dirs_for_capture();

		void _save_timestamps_to_csv(const unsigned int camera_list_size, const std::vector<std::vector<UINT64>> frame_ids, const std::vector<std::vector<UINT64>> time_stamps, const UINT64* time_start, const std::vector<std::vector<UINT64>> time_stamps_global);
		void _save_timestamps_to_csv(const unsigned int camnum, const char* dirname, const std::vector<UINT64> frame_ids, const std::vector<UINT64> time_stamps, const UINT64 time_start);

		// images handling
		virtual void _save_image(const UINT64 time_start, const unsigned int camera_i, Spinnaker::ImagePtr image);
		virtual void _save_image_d(const UINT64 time_start, const unsigned int camera_i, Spinnaker::ImagePtr image, const char* dirname);

		// assorted functions
		void _set_camera_names();

		void _init_all_cameras();

		void _start_acquisition_all_cameras();
		void _stop_acquisition_all_cameras();

		// control variables set through functions
		atomic<bool> m_stop;
		atomic<bool> _stop_continuous_capture;
		atomic<bool> _start_continuous_capture;
};
