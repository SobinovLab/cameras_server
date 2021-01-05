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
#include "CameraServer.h"

using namespace std;
using namespace chrono;

class Protocol
{
	public:
		ProtocolParameters params;
		Protocol();
		virtual ~Protocol();

		//-------- camera interface
		// init-release
		int initCameras();
		int releaseCameras();
		bool isCamerasInit();
		atomic<bool> capturing;

		//-------- GUI
		vector<string> getCameraNames();
		void setRecordingControls(vector<CWnd*>* start, vector<CWnd*>* stop);
		void enableStartRecordingButtons(bool enable);  // TODO these will be called from protocol functions when recording starts and stops
		void enableStopRecordingButtons(bool enable);

		// reference camera
		int setReferenceCameraIndex(const int ind);
		int setReferenceCamera(const int serial);
		int getReferenceCameraIndex();

		// working directory - storage location TODO remanage
		string getWorkingDirectory();
		void setWorkingDirectory(const experimental::filesystem::path dirname);
		void setWorkingDirectory(const string dirname);
		void setWorkingDirectory();

		// TODO trim?
		void setCurrentTrial(int currentTrial);

		int setCameraParameters();

		// recording control
		int captureSingleFrame();
		int runTrial();
		virtual void breakTrial();
		int captureSingleCamera(const int camnum);

		//-------- Server
		void setServerGui(CEdit* statusCtrl, CEdit* logCtrl);
		void startServer();
		void stopServer();
	private:
		// directories
		experimental::filesystem::path workingDirectory;
		CString timecodedDir;

		//-------- GUI
		vector<CWnd*>* _startRecordingControls;
		vector<CWnd*>* _stopRecordingControls;

		//-------- cameras API
		FlirCameras _cameras;
		std::thread* flir_cameras_thread;

		//-------- server
		std::thread* cameraServerThread;
		std::thread* cameraServerMonitorThread;
		atomic<bool> stopCsm;
		virtual void cameraServerMonitor(CameraServerUpdates* csu);
		CameraServer m_cameraServer;
		bool isCameraServerRunning();
};