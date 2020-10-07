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
		void setWorkingDirectory();

		void setCurrentTrial(int currentTrial);

		int setCameraParameters();

		void captureSingleFrame();
		void runTrial();
		virtual void breakTrial();
		void captureSingleCamera(const int camnum);
	private:
		experimental::filesystem::path workingDirectory;
		CString timecodedDir;

		FlirCameras _cameras;
		std::thread* flir_cameras_thread;
};