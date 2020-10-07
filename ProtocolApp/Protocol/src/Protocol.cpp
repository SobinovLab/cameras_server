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
#define DATE_FORMAT "%Y_%m_%d"

Protocol::Protocol()
{
	this->setWorkingDirectory(string(DATA_FOLDER));
}

Protocol::~Protocol()
{
}

int Protocol::initCameras()
{
	if (isCamerasInit()) {  // should not be happening
		releaseCameras();
	}

	int answ = 0;

	// TODO change directory to be smarter and different gui-integration
	// set directory for cameras to work in with timecode
	timecodedDir.Format("experiment_%s", Logger::currentDateTime(DATE_TIME_FORMAT).c_str());

	// init cameras
	_cameras.init();  // sets no reference camera

	if (_cameras.get_number_of_cameras() < 1) {
		logInfo("No cameras detected.");
		_cameras.release();

		answ = -1;
	}

	return answ;
}

int Protocol::releaseCameras()
{
	_cameras.release();
	return 0;
}

bool Protocol::isCamerasInit()
{
	return _cameras.isInitialized();
}

vector<string> Protocol::getCameraNames()
{
	return vector<string>(_cameras.camera_names);
}

int Protocol::setReferenceCameraIndex(const int ind)
{
	return _cameras.set_reference_camera_by_index(ind);
}

int Protocol::setReferenceCamera(const int serial)
{
	return _cameras.set_reference_camera(serial);
}

int Protocol::getReferenceCameraIndex()
{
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

void Protocol::setCurrentTrial(int currentTrial)
{
	_cameras.trial_num.store(currentTrial);
}

int Protocol::setCameraParameters()
{
	if (!isCamerasInit())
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
	if (isCamerasInit()) {
		// make storage directory
		experimental::filesystem::path d = workingDirectory / std::string(timecodedDir);
		_cameras.set_base_directory(d.string().c_str());

		CString buf;
		buf.Format("single_frame_capture_%s", Logger::currentDateTime(DATE_TIME_FORMAT).c_str());
		d /= std::string(buf);
		CreateDirectory(d.string().c_str(), NULL);

		_cameras.capture_images(d.string().c_str());
	}
	else {
		logError("Could not capture single frame. Cameras not initialized.");
	}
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
	else {
		logError("Could not run trial. Cameras not initialized.");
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
	else {
		logError("Could not capture single camera. Cameras not initialized.");
	}
}
