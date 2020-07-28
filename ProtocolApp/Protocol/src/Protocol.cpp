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
	bCamerasInit = false;
	this->setWorkingDirectory(string(DATA_FOLDER));
}

Protocol::~Protocol()
{
}

void Protocol::run(atomic<bool> * stopProtocol, atomic<bool>* startTrial, atomic<bool>* stopTrial, atomic<bool>* trialTimout, atomic<int>* trialNumber, CEdit * currentTrialGUICtrl)
{
	// NOT USED AS OF RIGHT NOW
	CreateDirectory(DATA_FOLDER, NULL);
	int nNextTrialNumber = 0;
	trialNumber->store(-1);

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

		//flir_cameras_thread = new std::thread(&FlirCameras::run, &flir_cameras, params.framerate, params.gain, params.exposure);
	}

	while (!stopProtocol->load())
	{
		startTrial->store(false);
		stopTrial->store(false);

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

int Protocol::initCameras()
{
	if (bCamerasInit) {
		releaseCameras();
	}

	int answ = 0;

	////////////////////////////// CHANGE THIS PAR
	CreateDirectory(DATA_FOLDER, NULL);
	char storage_dir[1000];
	sprintf_s(storage_dir, "%s/experiment_%s", DATA_FOLDER, Logger::currentDateTime(DATE_TIME_FORMAT).c_str());
	CreateDirectory(storage_dir, NULL);

	// init cameras
	_cameras;
	_cameras.init();
	//std::thread* flir_cameras_thread = nullptr;
	if (_cameras.get_number_of_cameras() < 1) {
		logInfo("No cameras detected.");
		_cameras.release();

		answ = -1;
	}
	else {
		_cameras.set_reference_camera();
		_cameras.set_base_directory(storage_dir);
	}

	bCamerasInit = true;

	return answ;
}

int Protocol::releaseCameras()
{
	_cameras.release();
	bCamerasInit = false;
	return 0;
}

bool Protocol::isCamerasInit()
{
	return bCamerasInit;
}

vector<string> Protocol::getCameraNames()
{
	return vector<string>(_cameras.camera_names);
}

int Protocol::setReferenceCameraIndex(const int ind)
{
	if (!bCamerasInit)
	{
		logInfo("Cannot set reference camera. Cameras not initialized.");
		return -1;
	}

	_cameras.set_reference_camera_by_index(ind);

	return 0;
}

int Protocol::setReferenceCamera(const int serial)
{
	if (!bCamerasInit)
	{
		logInfo("Cannot set reference camera. Cameras not initialized.");
		return -1;
	}

	_cameras.set_reference_camera(serial);

	return 0;
}

int Protocol::getReferenceCameraIndex()
{
	if (!bCamerasInit)
	{
		logInfo("Cannot return reference camera. Cameras not initialized.");
		return -1;
	}
	return _cameras.get_reference_camera_index();
}

string Protocol::getWorkingDirectory()
{
	return this->workingDirectory.string();
}

void Protocol::setWorkingDirectory(const experimental::filesystem::path dirname)
{
	auto answ = CreateDirectory(dirname.string().c_str(), NULL);
	//char buf[MY_CHARBUF_SIZE];
	//if (answ) {
	//	sprintf(buf, "Made base directory %s.", dirname.string().c_str());
	//}
	//else {
	//	if (GetLastError() == ERROR_ALREADY_EXISTS)
	//		sprintf(buf, "Base directory %s already exists.", dirname.string().c_str());
	//	else
	//		sprintf(buf, "Encountered error %ld when making base directory %s.", GetLastError(), dirname.string().c_str());
	//}
	//logInfo(dirname.string().c_str());
	//logInfo(buf);
	//this->workingDirectory = experimental::filesystem::absolute(dirname);
	this->workingDirectory = dirname;
	this->params.outputFolder = dirname.c_str();
}

void Protocol::setWorkingDirectory(const string dirname)
{
	this->setWorkingDirectory(experimental::filesystem::path(dirname));
}

int Protocol::setCameraParameters(const string gain, const string exposure)
{
	if (!bCamerasInit)
	{
		logInfo("Could not set camera parameters. Cameras not init.");
		return -1;
	}

	if (_cameras.set_gain(gain) < 0)
		return -1;  // problems setting gain

	if (_cameras.set_exposure(exposure) < 0)
		return -2;  // problems setting exposure

	return 0;
}

void Protocol::captureSingleFrame()
{
	char buf[MY_CHARBUF_SIZE];
	sprintf_s(buf, "%s\\single_frame_capture_%s", this->workingDirectory.string().c_str(), Logger::currentDateTime(DATE_TIME_FORMAT).c_str());
	//logInfo(buf);
	auto answ = CreateDirectory(buf, NULL);
	_cameras.capture_images(buf);
}

void Protocol::runTrial()
{
	if (isCamerasInit()) {
		int numframes = (int)(params.cs_recordingPeriod * params.cs_framerate);
		_cameras.run_trial(numframes, (int)params.cs_framerate, std::string(params.gain));
	}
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
