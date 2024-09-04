#include "Protocol.h"

using namespace std;

constexpr auto DATA_FOLDER = "./data";


Protocol::Protocol()
{
	// Set the timecodedDirname based on the current time
	int currentTime = static_cast<int>(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
	setTimecodedDirname(currentTime);

}


Protocol::~Protocol()
{

}


bool Protocol::shouldAutoStart() {
	return params.autostart;
}



void Protocol::setTimecodedDirname(int timestamp)
{
	// Convert double timestamp to std::time_t
	std::time_t ts = static_cast<std::time_t>(timestamp);

	// Create a folder name based on the timestamp
	std::tm* tm_info = std::localtime(&ts);
	std::stringstream datetime_ss;
	datetime_ss << std::put_time(tm_info, "%Y_%m_%d_%H_%M_%S");
	std::string experiment_datetime = datetime_ss.str();

	// Append the timecoded experimental folder to the vector
	timecodedDirname = "experiment_" + experiment_datetime;
}


int Protocol::initCameras()
{
	if (_cameras.isInitialized()) {  // should not be happening
		releaseCameras();
	}

	// init cameras
	if (_cameras.init(params.camera_configs_dir) < 0)
		return -1;

	if (_cameras.get_number_of_cameras() < 1) {
		logInfo("No cameras detected.");
		_cameras.release();

		return -2;
	}

	enableStartRecordingButtons(true);

	return 0;
}


int Protocol::releaseCameras()
{
	breakTrial();

	_cameras.waitUntilImagesFinishSaving();

	_cameras.release();

	enableStartRecordingButtons(false);

	return 0;
}


void Protocol::powercycleCameras()
{
	_cameras.init_reset_cameras();
}


vector<string> Protocol::getCameraNames()
{
	vector<string> serials = {
		"19340298", "19340300", "19335177", "19194009",
		"19340396", "19194008", "19194005", "20050811",
		"20050771"
	};
	vector<string> notes = {
		"PC2 white", "PC2 orange-blue", "PC2 red-green", "PC3 green",
		"PC3 red", "PC2 blue", "PC3 orange", "PC3 none",
		"test"
	};

	vector<string> cameraNames(_cameras.camera_names);
	for (int i = 0; i < cameraNames.size(); i++)
	{
		for (size_t j = 0; j < serials.size(); j++)
		{
			if (cameraNames[i].find(serials[j]) != string::npos) {
				cameraNames[i] += " (" + notes[j] + ")";
				break;
			}
		}
	}
	return cameraNames;
}


void Protocol::setRecordingControls(vector<CWnd*>* start, vector<CWnd*>* stop, std::vector<CEdit*>* parameters)
{
	_startRecordingControls = start;
	_stopRecordingControls = stop;
	_parameterControls = parameters;
}


void Protocol::enableStartRecordingButtons(bool enable)
{
	for (auto e : (*_startRecordingControls)) {
		e->EnableWindow(enable);
	}
}


void Protocol::enableStopRecordingButtons(bool enable)
{
	for (auto e : (*_stopRecordingControls)) {
		e->EnableWindow(enable);
	}
}


void Protocol::enableParameterButtons(bool enable)
{
	// TODO sometimes does not work?
	// cannot disable these fields while their edits are present? Try removing the Ddxtext?
	if (enable) {
		for (auto e : (*_parameterControls)) {
			e->SetReadOnly(FALSE);
		}
	}
	else {
		for (auto e : (*_parameterControls)) {
			e->SetReadOnly(TRUE);
		}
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


void Protocol::fillCameraList(std::vector<std::string> cameraNames)
{
	cameraLstCtrl->ResetContent();
	for (int i = 0; i < cameraNames.size(); i++)
		cameraLstCtrl->AddString(cameraNames[i].c_str());
}


void Protocol::setReferenceCameraText(int ind)
{
	vector<string> cameraNames = getCameraNames();
	if (ind >= 0)
		cameraNames[ind] += " <-- ref";
	fillCameraList(cameraNames);
}


std::vector<std::string> Protocol::processWorkingDirectory()
{
	std::vector<std::string> nested_dirnames;
	for (auto e : experimental::filesystem::path(string(params.outputFolder))) {
		if (e.string().size() > 1 || !(e.string().front() == '\\' || e.string().front() == '.'))
			nested_dirnames.push_back(e.string());
	}

	// timecoded experimental folder
	nested_dirnames.push_back(timecodedDirname);

	return nested_dirnames;
}


int Protocol::setCameraParameters()
{
	if (!_cameras.isInitialized())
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


vector<int> Protocol::checkUsb3()
{
	// stereognosis 1 cameras went up to 200
	// new generation (2023+) are 120
	// for the future, using a threshold >30
	vector<int> answ = _cameras.set_framerate(50);  
	_cameras.set_framerate(params.cs_framerate);

	return answ;
}


int Protocol::launchCaptureSingleFrame()
{
	if (_cameras.isInitialized()) {
		if (capturing.load()) {
			logError("Cannot capture single frame. Capturing already in progress.");
			return -1;
		}

		capturingThread = new thread(&Protocol::captureSingleFrame, this);
	}
	else {
		logError("Cannot capture single frame. Cameras not initialized.");
		return -2;
	}

	return 0;
}

// assumes cameras are initialized
void Protocol::captureSingleFrame()
{

	capturing = true;
	enableStartRecordingButtons(false);
	enableParameterButtons(false);
	// make and set the base storage directory
	vector<string> nested_dirnames = processWorkingDirectory();
	Directories::createDirectory(nested_dirnames);
	_cameras.base_directory = Directories::nestedDirnamesToString(nested_dirnames);

	string trialName = string("single_frame_capture_") + Times::getFormattedDateTime();
	nested_dirnames.push_back(trialName);

	//enableStopRecordingButtons(true);  // -- cannot really be interrupted anyway
	_cameras.capture_images(nested_dirnames);

	capturing = false;
	//enableStopRecordingButtons(false);
	enableStartRecordingButtons(true);
	enableParameterButtons(true);
}


int Protocol::launchTrial()
{
	if (_cameras.isInitialized()) {
		if (capturing.load()) {
			logError("Cannot run trial. Capturing already in progress.");
			return -1;
		}

		int trialNum = params.trialNum;
		capturingThread = new thread(&Protocol::runTrial, this, trialNum);
		params.trialNum++;
	}
	else {
		logError("Could not run trial. Cameras not initialized.");
		return -2;
	}

	return 0;
}

// Assumes cameras are initialized - for parallel threading
void Protocol::runTrial(const int trialNum)
{
	// time it
	auto time_start = Times::getCurrentTime();

	setTimecodedDirname(params.timestamp);
	logInfo("Running trial and setting timestamp");

	// lock
	capturing = true;
	enableStartRecordingButtons(false);
	enableParameterButtons(true);

	// make and set the base storage directory
	vector<string> nested_dirnames = processWorkingDirectory();
	Directories::createDirectory(nested_dirnames);
	_cameras.base_directory = Directories::nestedDirnamesToString(nested_dirnames);

	// calculate how many frames need to be captured
	int numframes = (int)(params.cs_recordingPeriod * params.cs_framerate);
	if (numframes < 1)
		numframes = 1;

	// TODO should be run on PREPARE instead? to synchronize better
	// Although it is extremely fast
	_cameras.set_synced_capture_settings(params.cs_framerate);

	string trial_name = "trial" + to_string(trialNum);

	log_trialNum = trialNum;
	log_startedRecording = Times::getCurrentTimeInMilliSecs();

	enableStopRecordingButtons(true);
	//_cameras.synced_capture_async(numframes, params.cs_framerate, trial_name, true);
	//_cameras.synced_capture_bq(numframes, params.cs_framerate, trial_name, true);
	_cameras.synced_capture_bq_cp(params.cs_recordingPeriod, params.cs_framerate, trial_name);

	// log
	log_finishedRecording = Times::getCurrentTimeInMilliSecs();
	addLineToCsvLog();

	// unlock
	enableStopRecordingButtons(false);
	enableStartRecordingButtons(true);
	enableParameterButtons(true);
	updateParamsOnGui();  // updating trial #
	capturing = false;

	auto time_elapsed = Times::getElapsedMilliSecsSince(time_start);
	char buf_c[2000];
	sprintf(buf_c, "Recording and saving %.3f seconds took %.3f seconds.\n",
		params.cs_recordingPeriod, (double) time_elapsed / 1e3);
	OutputDebugString(buf_c);
	logInfo(buf_c);
}


void Protocol::breakTrial()
{
	_cameras.stop_continuous_capture();
}


int Protocol::launchCaptureSingleCamera(const int camnum)
{
	if (_cameras.isInitialized()) {
		if (capturing.load()) {
			logError("Cannot capture from a single camera. Capturing already in progress.");
			return -1;
		}
		log_syncTrialStartTime = 0;
		log_syncTrialEndTime = 0;
		log_finishedRecording = 0;

		capturingThread = new thread(&Protocol::captureSingleCamera, this, camnum);
	}
	else {
		logError("Could not capture single camera. Cameras not initialized.");
		return -2;
	}

	return 0;
}

// Assumes that cameras are init
void Protocol::captureSingleCamera(const int camnum)
{
	// lock
	capturing = true;
	enableStartRecordingButtons(false);
	enableParameterButtons(false);

	// make and set the base storage directory
	vector<string> nested_dirnames = processWorkingDirectory();
	Directories::createDirectory(nested_dirnames);
	_cameras.base_directory = Directories::nestedDirnamesToString(nested_dirnames);

	// calculate how many frames need to be captured
	int numframes = (int)(params.cs_recordingPeriod * params.cs_framerate);
	if (numframes < 1)
		numframes = 1;

	// does not need to run on prepare - only on GUI commands
	_cameras.set_capture_one_camera_settings(camnum, params.cs_framerate);

	enableStopRecordingButtons(true);
	_cameras.capture_one_camera(camnum, numframes, params.cs_framerate, true);

	// unlock
	enableStopRecordingButtons(false);
	enableStartRecordingButtons(true);
	enableParameterButtons(true);
	capturing = false;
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


void Protocol::updateParamsOnGui()
{
	if (mainWindow)
		mainWindow->UpdateData(FALSE);
}


void Protocol::addLineToCsvLog()
{
	// default log filename
	vector<string> nested_dirnames = processWorkingDirectory();
	Directories::createDirectory(nested_dirnames);
	_cameras.base_directory = Directories::nestedDirnamesToString(nested_dirnames);

	//string filename = Directories::nestedDirnamesToString(nested_dirnames) + "/trial_log.csv";
	// BETTER filename from multiple PCs
	string filename = Directories::nestedDirnamesToString(nested_dirnames) + "/trial_log";
	for (string& cs : _cameras.camera_serials)
		filename += "_" + cs;
	filename += ".csv";

	std::ofstream trialLogCsv;
	if (experimental::filesystem::exists(filename)) {
		trialLogCsv.open(filename, ofstream::app);
	}
	else {
		trialLogCsv.open(filename, ofstream::out);
		trialLogCsv << "trial_num,";
		trialLogCsv << "startedRecording(ms),";
		trialLogCsv << "syncTrialStartTime(ms),";
		trialLogCsv << "syncTrialEndTime(ms),";
		trialLogCsv << "finishedRecording(ms),";
		trialLogCsv << endl;
	}

	trialLogCsv << log_trialNum << ",";          // "trial_num,";
	trialLogCsv << log_startedRecording << ",";		// "startedRecording(ms),";
	trialLogCsv << log_syncTrialStartTime << ",";   // "syncTrialStartTime(ms),";
	trialLogCsv << log_syncTrialEndTime << ",";     // "syncTrialEndTime(ms),";
	trialLogCsv << log_finishedRecording << ",";	// "finishedRecording(ms),";
	trialLogCsv << endl;

	trialLogCsv.close();
}

/// <summary>
/// Runs in a thread monitoring the updates of variables by the server.
/// Opened and closed together with the server.
/// </summary>
/// <param name="csu">Holds atomic variables updated by the server</param>
void Protocol::cameraServerMonitor(CameraServerUpdates* csu)
{
	while (!this->stopCsm.load())
	{
		if (csu->framerateUpdate.load()) {
			csu->framerateUpdate.store(false);
			if (!capturing) {
				params.cs_framerate = csu->framerate.load();
				_cameras.set_framerate(params.cs_framerate);
				// update GUI
				updateParamsOnGui();
			}
		}

		if (csu->timestampUpdate.load()) {
			csu->timestampUpdate.store(false);
			if (!capturing) {
				// params.timestamp = csu->timestamp.load();
				setTimecodedDirname(csu->timestamp.load());
				// Nothing to update on gui
			}
		}


		if (csu->recordingPeriodUpdate.load()) {
			csu->recordingPeriodUpdate.store(false);
			params.cs_recordingPeriod = csu->recordingPeriod.load();
			// update GUI
			updateParamsOnGui();
		}

		if (csu->referenceCameraUpdate.load()) {
			csu->referenceCameraUpdate.store(false);
			if (!capturing) {
				// if cameras are initialized
				if (!setReferenceCamera(csu->referenceCamera.load())) {
					// update GUI marking
					setReferenceCameraText(_cameras.get_reference_camera_index());
				}
			}
		}

		if (csu->outputDirectoryUpdate.load()) {
			csu->outputDirectoryUpdate.store(false);
			// NOT IMPLEMENTED
			//m_protocol.setWorkingDirectory(std::string(csu->outputDirectory.load()));
		}

		if (csu->gainUpdate.load()) {
			csu->gainUpdate.store(false);
			if (!capturing) {
				// Doesn't matter, but
				if (csu->gainType.load() == 1)
					params.gain = "auto";
				else {
					CString buf;
					buf.Format("%f", csu->gain.load());
					params.gain = buf;
				}
				_cameras.set_gain(string(params.gain));
				// update GUI
				updateParamsOnGui();
			}
		}

		if (csu->exposureUpdate.load()) {
			csu->exposureUpdate.store(false);
			if (!capturing) {
				if (csu->exposureType.load() == 1)
					params.exposure = "auto";
				else {
					CString buf;
					buf.Format("%f", csu->exposure.load());
					params.exposure = buf;
				}
				_cameras.set_exposure(string(params.exposure));
				// update GUI
				updateParamsOnGui();
			}
		}

		if (csu->prepareRecording.load()) {
			csu->prepareRecording.store(false);
		}

		if (csu->startRecording.load()) {
			csu->startRecording.store(false);
			params.trialNum = csu->trialNumber;
			params.timestamp = csu->timestamp;
			// Tell the master if the launch was successfull. trial runs in a separate thread
			int answ = launchTrial();
			csu->success = answ;
			csu->successUpdate = true;
			// update GUI
			updateParamsOnGui();
		}

		if (csu->captureSingleImage.load()) {
			csu->captureSingleImage.store(false);
			int answ = launchCaptureSingleFrame();
			csu->success = answ;
			csu->successUpdate = true;
		}

		if (csu->breakRecording.load()) {
			csu->breakRecording.store(false);
			breakTrial();
		}

		if (csu->doneSavingRequest.load()) {
			csu->doneSavingRequest = false;
			if (capturing)
				csu->success = 0;
			else
				csu->success = 1;
			csu->successUpdate = true;
		}

		if (csu->syncTrialStart) {
			csu->syncTrialStart = false;
			log_syncTrialStartTime = Times::getCurrentTimeInMilliSecs();
		}

		if (csu->syncTrialEnd) {
			csu->syncTrialEnd = false;
			log_syncTrialEndTime = Times::getCurrentTimeInMilliSecs();
		}

	}
}


bool Protocol::isCameraServerRunning()
{
	return cameraServerMonitorThread && cameraServerThread;
}