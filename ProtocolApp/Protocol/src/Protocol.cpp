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

int Protocol::initCameras()
{
	if (bCamerasInit) {
		releaseCameras();
	}

	int answ = 0;

	// set directory for cameras to work in with timecode
	timecodedDir.Format("experiment_%s", Logger::currentDateTime(DATE_TIME_FORMAT).c_str());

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
	this->workingDirectory = dirname;
	this->params.outputFolder = dirname.c_str();

	CreateDirectory(dirname.string().c_str(), NULL);
}

void Protocol::setWorkingDirectory(const string dirname)
{
	this->setWorkingDirectory(experimental::filesystem::path(dirname));
}

void Protocol::setWorkingDirectory()
{
	this->setWorkingDirectory(std::string(params.outputFolder));
}

int Protocol::setCameraParameters()
{
	if (!bCamerasInit)
	{
		logInfo("Could not set camera parameters. Cameras not init.");
		return -1;
	}

	if (_cameras.set_gain(std::string(params.gain)) < 0)
		return -1;  // problems setting gain

	if (_cameras.set_exposure(std::string(params.exposure)) < 0)
		return -2;  // problems setting exposure

	return 0;
}

void Protocol::captureSingleFrame()
{
	// make storage directory
	experimental::filesystem::path d = workingDirectory / std::string(timecodedDir);
	_cameras.set_base_directory(d.string().c_str());

	CString buf;
	buf.Format("single_frame_capture_%s", Logger::currentDateTime(DATE_TIME_FORMAT).c_str());
	d /= std::string(buf);
	CreateDirectory(d.string().c_str(), NULL);

	_cameras.capture_images(d.string().c_str());
}

void Protocol::runTrial()
{
	if (isCamerasInit()) {
		// make storage directory
		experimental::filesystem::path d = workingDirectory / std::string(timecodedDir);
		_cameras.set_base_directory(d.string().c_str());

		int numframes = (int)(params.cs_recordingPeriod * params.cs_framerate);
		if (numframes < 1)
			numframes = 1;

		_cameras.run_trial(numframes, params.cs_framerate);
	}
}

void Protocol::breakTrial()
{
	if (isCamerasInit())
		_cameras.stop_continuous_capture();
}

void Protocol::captureSingleCamera(const int camnum)
{
	if (isCamerasInit()) {
		// make storage directory
		experimental::filesystem::path d = workingDirectory / std::string(timecodedDir);
		_cameras.set_base_directory(d.string().c_str());

		int numframes = (int)(params.cs_recordingPeriod * params.cs_framerate);

		_cameras.capture_sequence_one_camera(camnum, numframes, (int)params.cs_framerate);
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
