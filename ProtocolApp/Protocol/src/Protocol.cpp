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
	capturing = false;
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
	if (capturing.load()) {
		// TODO: stop _any_ capturing or wait until the capturing stops
		breakTrial();
	}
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

void Protocol::setRecordingControls(vector<CWnd*>* start, vector<CWnd*>* stop)
{
	_startRecordingControls = start;
	_stopRecordingControls = stop;
}

void Protocol::enableStartRecordingButtons(bool enable)
{
	for (size_t i = 0; i < _startRecordingControls->size(); i++)
	{
		(*_startRecordingControls)[i]->EnableWindow(enable);
	}
}

void Protocol::enableStopRecordingButtons(bool enable)
{
	for (size_t i = 0; i < _stopRecordingControls->size(); i++)
	{
		(*_stopRecordingControls)[i]->EnableWindow(enable);
	}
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

int Protocol::captureSingleFrame()
{
	if (isCamerasInit()) {
		if (capturing.load()) {
			logError("Cannot capture single frame. Capturing already in progress.");
			return -1;
		}

		capturing = true;
		enableStartRecordingButtons(false);

		// make storage directory
		experimental::filesystem::path d = workingDirectory / std::string(timecodedDir);
		_cameras.set_base_directory(d.string().c_str());

		CString buf;
		buf.Format("single_frame_capture_%s", Logger::currentDateTime(DATE_TIME_FORMAT).c_str());
		d /= std::string(buf);
		CreateDirectory(d.string().c_str(), NULL);

		enableStopRecordingButtons(true);
		_cameras.capture_images(d.string().c_str());
		enableStopRecordingButtons(false);
		enableStartRecordingButtons(true);
	}
	else {
		logError("Could not capture single frame. Cameras not initialized.");
		return -2;
	}

	capturing = false;

	return 0;
}

int Protocol::runTrial()
{
	if (isCamerasInit()) {
		if (capturing.load()) {
			logError("Cannot run trial. Capturing already in progress.");
			return -1;
		}

		capturing = true;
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
		return -2;
	}

	capturing = false;

	return 0;
}

void Protocol::breakTrial()
{
	if (isCamerasInit())
		_cameras.stop_continuous_capture();
}

int Protocol::captureSingleCamera(const int camnum)
{
	// TODO currently breaks
	return -5;

	if (isCamerasInit()) {
		if (capturing.load()) {
			logError("Cannot capture from a single camera. Capturing already in progress.");
			return -1;
		}

		// make storage directory
		experimental::filesystem::path d = workingDirectory / std::string(timecodedDir);
		_cameras.set_base_directory(d.string().c_str());

		int numframes = (int)(params.cs_recordingPeriod * params.cs_framerate);

		_cameras.capture_sequence_one_camera(camnum, numframes, (int)params.cs_framerate);
	}
	else {
		logError("Could not capture single camera. Cameras not initialized.");
		return -2;
	}
	return 0;
}

void Protocol::setServerGui(CEdit* statusCtrl, CEdit* logCtrl)
{
	m_cameraServer.serverStatusGuiEdt = statusCtrl;
	m_cameraServer.serverLogGuiEdt = logCtrl;
}

void Protocol::startServer()
{
	m_cameraServer.ip = params.cs_serverIp;
	m_cameraServer.port = params.cs_port;

	this->stopCsm.store(false);

	cameraServerMonitorThread = new thread(&Protocol::cameraServerMonitor, this, &m_cameraServer.csu);

	cameraServerThread = new thread(&CameraServer::run, &m_cameraServer);
}

void Protocol::stopServer()
{
	if (cameraServerThread) {
		m_cameraServer.stop();
		cameraServerThread->join();
		delete cameraServerThread; cameraServerThread = nullptr;
	}

	if (cameraServerMonitorThread) {
		stopCsm.store(true);
		cameraServerMonitorThread->join();
		delete cameraServerMonitorThread; cameraServerMonitorThread = nullptr;
	}
}


/// <summary>
/// Runs in a thread monitoring the updates of variables by the server.
/// Opened and closed together with the server.
/// 
/// TODO: make a monitor thread that updates GUI based on a varibale from the server
/// </summary>
/// <param name="csu">Holds atomic variables updated by the server</param>
void Protocol::cameraServerMonitor(CameraServerUpdates* csu)
{
	while (!this->stopCsm.load())
	{
		if (csu->framerateUpdate.load()) {
			params.cs_framerate = csu->framerate.load();
			csu->framerateUpdate.store(false);
		}

		if (csu->recordingPeriodUpdate.load()) {
			params.cs_recordingPeriod = csu->recordingPeriod.load();
			csu->recordingPeriodUpdate.store(false);
		}

		if (csu->referenceCameraUpdate.load()) {
			setReferenceCamera(csu->referenceCamera.load());
			//this->setReferenceCameraText(m_protocol.getReferenceCameraIndex()); // TODO update GUI
			csu->referenceCameraUpdate.store(false);
		}

		if (csu->outputDirectoryUpdate.load()) {
			// NOT IMPLEMENTED
			//m_protocol.setWorkingDirectory(std::string(csu->outputDirectory.load()));
			csu->outputDirectoryUpdate.store(false);
		}

		if (csu->gainUpdate.load()) {
			if (csu->gainType.load() == 1)
				params.gain = "auto";
			else {
				CString buf;
				buf.Format("%f", csu->gain.load());
				params.gain = buf;
			}
			csu->gainUpdate.store(false);
		}

		if (csu->exposureUpdate.load()) {
			if (csu->exposureType.load() == 1)
				params.exposure = "auto";
			else {
				CString buf;
				buf.Format("%f", csu->exposure.load());
				params.exposure = buf;
			}
			csu->exposureUpdate.store(false);
		}

		if (csu->prepareRecording.load()) {
			csu->prepareRecording.store(false);
			// TODO Init system if not initialized?
		}

		if (csu->startRecording.load()) {
			csu->startRecording.store(false);
			// get the sent trial number and set it here
			setCurrentTrial(csu->trialNumber.load());
			// TODO: separate thread
			// TODO: move the test for capturing and init here to return a response.
			runTrial();
		}

		if (csu->captureSingleImage.load()) {
			csu->captureSingleImage.store(false);
			captureSingleFrame();
		}

		if (csu->breakRecording.load()) {
			csu->breakRecording.store(false);
			breakTrial();
		}

	}
}

bool Protocol::isCameraServerRunning()
{
	return !cameraServerMonitorThread || !cameraServerThread;
}