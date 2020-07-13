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

#include <windows.h>
#include <chrono>
#include <atomic>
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
		virtual void run( atomic<bool>* stopProtocol, atomic<bool>* startTrial, atomic<bool>* stopTrial, atomic<bool>* trialTimout, atomic<int>* trialNumber, CEdit* currentTrialGUICtrl);

		atomic<bool> trialDoneSaving;
	private:
		void setFontGuiTrialsCounter(CEdit * currentTrialGUICtrl);
		void updateCurrentTrialOnTheGUI(const long & nTotTrialsPlayedUntilNow, CEdit * currentTrialGUICtrl);

		void playStartTrialTone();
		void playErrorTone();
		void playEndTrialTone();

		bool isTimeout(time_point<std::chrono::steady_clock>& startToneTime);
		void storeStartTime(time_point<std::chrono::steady_clock>& time);

		long getElapsedMicroSecsBetween(time_point<std::chrono::steady_clock> & startTime, time_point<std::chrono::steady_clock> & endTime);
		long getElapsedMilliSecsSince(time_point<std::chrono::steady_clock> & startTime);
		long microToMillisecs(const long & microsecs);
		long milliToMicrosecs(const long & millisecs);
};