#include "Protocol.h"

constexpr auto DATA_FOLDER = "./data";
constexpr auto TRIAL_NUM_STR = "Trial n.";
constexpr auto FONT_TYPE = "Courier New";
constexpr auto PRECISION = "%03d";

constexpr auto FREQUENCY_START_TRIAL_TONE = 500;
constexpr auto FREQUENCY_END_TRIAL_TONE = 400;
constexpr auto FREQUENCY_ERROR_TONE = 250;
constexpr auto DURATION_TONE = 500; //msecs

#define DATE_TIME_FORMAT "%Y_%m_%d_%H_%M_%S"

Protocol::Protocol()
{
}

Protocol::~Protocol()
{
}

void Protocol::run(atomic<bool> * stopProtocol, atomic<bool>* startTrial, atomic<bool>* stopTrial, atomic<bool>* trialTimout, atomic<int>* trialNumber, CEdit * currentTrialGUICtrl)
{
	CreateDirectory(DATA_FOLDER, NULL);
	int nNextTrialNumber = 0;
	trialNumber->store(-1);
	setFontGuiTrialsCounter(currentTrialGUICtrl);

	char storage_dir[1000];
	sprintf_s(storage_dir, "%s/experiment_%s", DATA_FOLDER, Logger::currentDateTime(DATE_TIME_FORMAT).c_str());
	CreateDirectory(storage_dir, NULL);

	// init cameras
	FlirCameras flir_cameras;
	flir_cameras.init();
	bool cameras_work = true;
	std::thread* flir_cameras_thread = nullptr;
	if (flir_cameras.get_number_of_cameras() < 1) {
		logInfo("No cameras detected.");
		cameras_work = false;
		flir_cameras.release();
		AfxMessageBox("No cameras detected!");
	}
	else {
		flir_cameras.set_reference_camera();
		flir_cameras.set_base_directory(storage_dir);

		flir_cameras_thread = new std::thread(&FlirCameras::run, &flir_cameras, params.framerate, params.gain, params.exposure);
	}

	// init force sensor
	// TODO(AS)

	while (!stopProtocol->load())
	{
		startTrial->store(false);
		stopTrial->store(false);
		updateCurrentTrialOnTheGUI(nNextTrialNumber, currentTrialGUICtrl);

		// prepare for capture
		if (cameras_work)
			flir_cameras.trial_num.store(nNextTrialNumber);

		while (!startTrial->load() && !stopProtocol->load()) {
			Sleep(10);	// wait for the signal to start
		}
		if (stopProtocol->load()) {
			trialTimout->store(true);
			trialDoneSaving.store(true);
			break;
		}

		if (!stopTrial->load())
			playStartTrialTone();
		auto toneStartTime = chrono::steady_clock::now();

		// start recording
		if (cameras_work)
			flir_cameras.start_continuous_trial();
		// TODO(AS): force sensor

		while (!stopProtocol->load() && !stopTrial->load() && !isTimeout(toneStartTime)) {
			Sleep(10);	// record
		}

		if (cameras_work)
			flir_cameras.stop_continuous_capture();

		playEndTrialTone();

		trialNumber->store(nNextTrialNumber);
		++nNextTrialNumber;
		trialTimout->store(true);

		// make sure data is done storing
		if (cameras_work)
			while (!flir_cameras.imagesDoneSaving.load()) {}

		trialDoneSaving.store(true);
	}

	// release cameras
	if (cameras_work) {
		flir_cameras.stop();
		flir_cameras_thread->join();
		flir_cameras.release();
	}

	// release force sensor
	// TODO(AS)
	//forceSensor.stop();
	//forceSensorThread.join();
}

void Protocol::setFontGuiTrialsCounter(CEdit * currentTrialGUICtrl)
{
	CFont* cEditControlFont = new CFont();
	cEditControlFont->CreateFont(30, 0, 0, 0, FW_HEAVY, true, false, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, _T(FONT_TYPE));
	currentTrialGUICtrl->SetFont(cEditControlFont);
}

void Protocol::updateCurrentTrialOnTheGUI(const long & nNextTrialNumber, CEdit * currentTrialGUICtrl)
{
	CStringA nTrialsConverted;
	nTrialsConverted.Format(_T(PRECISION), nNextTrialNumber);
	currentTrialGUICtrl->SetWindowText(nTrialsConverted);
}

void Protocol::playStartTrialTone()
{
	Beep(FREQUENCY_START_TRIAL_TONE, DURATION_TONE);
}

void Protocol::playErrorTone()
{
	Beep(FREQUENCY_ERROR_TONE, DURATION_TONE);
}

void Protocol::playEndTrialTone()
{
	Beep(FREQUENCY_END_TRIAL_TONE, DURATION_TONE);
}

bool Protocol::isTimeout(time_point<std::chrono::steady_clock>& startToneTime)
{
	long timeElapsedFromStartTaskTone = getElapsedMicroSecsBetween(startToneTime, chrono::steady_clock::now());
	if (timeElapsedFromStartTaskTone > milliToMicrosecs(params.maxWaitTime)) return true;
	return false;
}

void Protocol::storeStartTime(time_point<std::chrono::steady_clock>& time)
{
	time = chrono::steady_clock::now();
}

long Protocol::microToMillisecs(const long & microsecs)
{
	return (long) (microsecs / 1000);
}

long Protocol::milliToMicrosecs(const long & millisecs)
{
	return millisecs * 1000;
}

long Protocol::getElapsedMilliSecsSince(time_point<std::chrono::steady_clock> & startTime)
{
	auto elapsed = duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - startTime);
	return (long)elapsed.count();
}

long Protocol::getElapsedMicroSecsBetween(time_point<std::chrono::steady_clock> & startTime, time_point<std::chrono::steady_clock> & endTime)
{
	auto elapsed = duration_cast<chrono::microseconds>(endTime - startTime);
	return (long)elapsed.count();
}
