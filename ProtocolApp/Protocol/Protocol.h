/*********************************************************************
*
* Description:
*    This class manages a Protocol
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

class Protocol
{
	public:
		ProtocolParameters params;
		Protocol();
		virtual ~Protocol();

		//-------- camera buttons interface
		// init-release
		int initCameras();
		int releaseCameras();
		std::atomic<bool> capturing = false;

		//-------- GUI
		std::vector<std::string> getCameraNames();
		void setRecordingControls(std::vector<CWnd*>* start, std::vector<CWnd*>* stop);
		void enableStartRecordingButtons(bool enable);  // TODO these will be called from protocol functions when recording starts and stops
		void enableStopRecordingButtons(bool enable);

		// reference camera
		int setReferenceCameraIndex(const int ind);
		int setReferenceCamera(const int serial);
		int getReferenceCameraIndex();

		// working directory - storage location TODO remanage
		std::vector<std::string> processWorkingDirectory();

		int setCameraParameters();

		// recording control
		int launchCaptureSingleFrame();
		void captureSingleFrame();
		// attempts to run a trial in a separate process and checks if one is already running
		int launchTrial(const int trialNum);
		void runTrial(const int trialNum);

		int launchCaptureSingleCamera(const int camnum);
		void captureSingleCamera(const int camnum);

		void breakTrial();

		//-------- Server
		void setServerGui(CEdit* statusCtrl, CEdit* logCtrl);
		void startServer();
		void stopServer();
	private:
		std::string timecodedDirname;

		//-------- GUI
		std::vector<CWnd*>* _startRecordingControls;
		std::vector<CWnd*>* _stopRecordingControls;

		//-------- cameras API
		FlirCameras _cameras;
		std::thread* capturingThread;  // used for running a continuous capture

		//-------- server
		std::thread* cameraServerThread;
		std::thread* cameraServerMonitorThread;
		std::atomic<bool> stopCsm;
		void cameraServerMonitor(CameraServerUpdates* csu);
		CameraServer m_cameraServer;
		bool isCameraServerRunning();
};