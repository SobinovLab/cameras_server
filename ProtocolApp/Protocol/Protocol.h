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
		CWnd* mainWindow;
		CListBox* cameraLstCtrl;
		Protocol();
		virtual ~Protocol();

		void setTimecodedDirname(int timestamp);

		void setTimecodedDirname(const std::string& newName);

		//-------- camera buttons interface
		// init-release
		int initCameras();
		int releaseCameras();
		std::atomic<bool> capturing = false;

		void powercycleCameras();

		//-------- GUI
		std::vector<std::string> getCameraNames();
		void setRecordingControls(std::vector<CWnd*>* start, std::vector<CWnd*>* stop, std::vector<CEdit*>* parameters);
		void enableStartRecordingButtons(bool enable);  // these are called from protocol functions when recording starts and stops
		void enableStopRecordingButtons(bool enable);
		void enableParameterButtons(bool enable);

		// reference camera
		int setReferenceCameraIndex(const int ind);
		int setReferenceCamera(const int serial);
		int getReferenceCameraIndex();

		void setReferenceCameraText(int ind);
		void fillCameraList(std::vector<std::string> cameraNames);

		// working directory - storage location + datetime stamp
		std::vector<std::string> processWorkingDirectory();

		int setCameraParameters();
		std::vector<int> checkUsb3();

		// recording control
		int launchCaptureSingleFrame();
		void captureSingleFrame();
		// attempts to run a trial in a separate process and checks if one is already running
		int launchTrial();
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
		std::vector<CEdit*>* _parameterControls;

		void updateParamsOnGui();

		//-------- timestamps log
		void addLineToCsvLog();
		int log_trialNum;
		long long log_startedRecording;
		std::atomic<long long> log_syncTrialStartTime;
		std::atomic<long long> log_syncTrialEndTime;
		long long log_finishedRecording;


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