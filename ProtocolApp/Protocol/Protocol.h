/*********************************************************************
*
* Description:
*    This class manages a Protocol:
*        by generating a sequence of trials 
*        by managing the data from/to GUI
*        by managing the electronic devices involved in the protocol
*
*********************************************************************/
//#pragma once

#define _SILENCE_EXPERIMENTAL_FILESYSTEM_DEPRECATION_WARNING

#include <windows.h>
#include <chrono>
#include <atomic>
#include <experimental/filesystem>
#include "Logger.h"
#include "ProtocolParameters.h"
#include "FlirCameras.h"

using namespace std;
using namespace chrono;

class Protocol
{
	public:
		ProtocolParameters params;
		Protocol();
		virtual ~Protocol();

		int initCameras();
		int releaseCameras();

		bool isCamerasInit();

		// camera interface
		vector<string> getCameraNames();
		int setReferenceCameraIndex(const int ind);
		int setReferenceCamera(const int serial);
		int getReferenceCameraIndex();

		string getWorkingDirectory();
		void setWorkingDirectory(const experimental::filesystem::path dirname);
		void setWorkingDirectory(const string dirname);

		int setCameraParameters(const string gain, const string exposure);

		void captureSingleFrame();
		void runTrial();
		virtual void breakTrial();
		void captureSingleCamera(const int camnum);
	private:
		bool bCamerasInit;
		experimental::filesystem::path workingDirectory;
		CString timecodedDir;

		void playStartTrialTone();
		void playErrorTone();
		void playEndTrialTone();

		long getElapsedMicroSecsBetween(time_point<std::chrono::steady_clock> & startTime, time_point<std::chrono::steady_clock> & endTime);
		long getElapsedMilliSecsSince(time_point<std::chrono::steady_clock> & startTime);
		long microToMillisecs(const long & microsecs);
		long milliToMicrosecs(const long & millisecs);

		FlirCameras _cameras;
		std::thread* flir_cameras_thread;
};