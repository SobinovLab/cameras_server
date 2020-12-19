#include "FlirCameras.h"

using namespace std;

#define DATE_TIME_FORMAT "%Y_%m_%d_%H_%M_%S"

FlirCameras::FlirCameras()
{
	_bIsInitialized.store(false);
	m_stop.store(false);
	reference_cam_ind = -1;
	reference_cam_serial = "";
	trial_num.store(0);
	base_directory = "";

	_start_continuous_capture.store(false);
	_stop_continuous_capture.store(false);
}

FlirCameras::~FlirCameras()
{
	stop_continuous_capture();
	stop();
	release();
}

void FlirCameras::run(double framerate, double gain, double exposure_time)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot run.");
		return;
	}

	while (!m_stop.load()) {
		_start_continuous_capture.store(false);
		// prepare for the trial
		if (MY_DEBUG_VERBOSITY)
			logInfo("Setting sync settings");
		this->set_sync_settings(framerate);

		if (MY_DEBUG_VERBOSITY)
			logInfo("Setting gain");
		this->set_gain(gain);

		if (MY_DEBUG_VERBOSITY)
			logInfo("Setting exposure time");
		this->set_exposure_time(exposure_time);

		// wait for start signal
		while (!m_stop.load() && !_start_continuous_capture.load()) {
		}
		if (m_stop.load())
			break;
		imagesDoneSaving.store(false);

		if (MY_DEBUG_VERBOSITY)
			logInfo("Preparing dirs for capture");
		this->_prepare_dirs_for_capture();

		this->synced_capture_sequence_async();

		trial_num++;
	}
}

void FlirCameras::stop()
{
	m_stop.store(true);
}

void FlirCameras::stop_continuous_capture()
{
	_stop_continuous_capture.store(true);
}

void FlirCameras::start_continuous_trial()
{
	_start_continuous_capture.store(true);
}

void FlirCameras::set_base_directory(const std::string s)
{
	char buf[MY_CHARBUF_SIZE];
	base_directory = s;

	auto answ = CreateDirectory(base_directory.c_str(), NULL);
	if (answ) {
		sprintf(buf, "Made base directory %s.", base_directory.c_str());
	}
	else {
		if (GetLastError() == ERROR_ALREADY_EXISTS)
			sprintf(buf, "Base directory %s already exists.", base_directory.c_str());
		else
			sprintf(buf, "Encountered error %ld when making base directory %s.", GetLastError(), base_directory.c_str());
	}
	logInfo(buf);
}

std::string FlirCameras::_get_trial_name()
{
	char buf[MY_CHARBUF_SIZE];
	sprintf_s(buf, "trial%d", trial_num.load());
	return std::string(buf);
}

void FlirCameras::_make_trial_dir()
{
	// DEPRECATED folder structure
	char buf[MY_CHARBUF_SIZE];
	char dirname[MY_CHARBUF_SIZE];

	sprintf_s(dirname, "%s/%s", base_directory.c_str(), this->_get_trial_name().c_str());

	auto answ = CreateDirectory(dirname, NULL);
	if (answ) {
		sprintf(buf, "Made trial directory %s.", dirname);
	}
	else {
		if (GetLastError() == ERROR_ALREADY_EXISTS)
			sprintf(buf, "Trial directory %s already exists.", dirname);
		else
			sprintf(buf, "Encountered error %ld when making trial directory %s.", GetLastError(), dirname);
	}
	logInfo(buf);
}

void FlirCameras::_make_camera_dirs()
{
	char dirname[MY_CHARBUF_SIZE];
	char buf[MY_CHARBUF_SIZE];

	if (MY_DEBUG_VERBOSITY)
		logInfo("Making camera directories.");

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		// make CAMERA dir
		sprintf_s(dirname, "%s/%s", base_directory.c_str(), camera_names[i].c_str());

		auto answ = CreateDirectory(dirname, NULL);

		if (answ) {
			sprintf(buf, "Made camera directory %s.", dirname);
		}
		else {
			if (GetLastError() == ERROR_ALREADY_EXISTS)
				sprintf(buf, "Camera directory %s already exists.", dirname);
			else
				sprintf(buf, "Encountered error %ld when making camera directory %s.", GetLastError(), dirname);
		}
		logInfo(buf);

		// make TRIAL dir
		sprintf_s(dirname, "%s/%s/%s", base_directory.c_str(), camera_names[i].c_str(), this->_get_trial_name().c_str());

		answ = CreateDirectory(dirname, NULL);

		if (answ) {
			sprintf(buf, "Made trial directory %s.", dirname);
		}
		else {
			if (GetLastError() == ERROR_ALREADY_EXISTS)
				sprintf(buf, "Trial directory %s already exists.", dirname);
			else
				sprintf(buf, "Encountered error %ld when making trial directory %s.", GetLastError(), dirname);
		}
		logInfo(buf);
	}
}

void FlirCameras::_prepare_dirs_for_capture()
{
	//this->_make_trial_dir();
	this->_make_camera_dirs();
}

void FlirCameras::_save_timestamps_to_csv(const unsigned int camera_list_size, const std::vector<std::vector<UINT64>> frame_ids, const std::vector<std::vector<UINT64>> time_stamps, const UINT64* time_start, const std::vector<std::vector<UINT64>> time_stamps_global)
{
	double time_from_start;
	char tfs_c[MY_CHARBUF_SIZE];
	for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++)
	{
		CString buf;
		buf.Format("%s/%s.csv",
			get_camera_trial_dirname(camera_names[camera_i].c_str()), camera_names[camera_i].c_str());

		std::ofstream fo(buf);
		fo << "Frame #, Time stamp (msec), Global Time Stamp (msec)\n";

		// sometimes the first image has strange values and not saved
		int frame_start = 0;
		if (time_stamps[camera_i].size() > 1 && frame_ids[camera_i][0] == frame_ids[camera_i][1])
			frame_start = 1;

		for (unsigned int frame_i = frame_start; frame_i < time_stamps[camera_i].size(); frame_i++) {
			if (time_stamps[camera_i][frame_i] >= time_start[camera_i])
				time_from_start = (time_stamps[camera_i][frame_i] - time_start[camera_i]) / 1.E6;
			else
				time_from_start = -1;
			sprintf(tfs_c, "%.4f", time_from_start);
			fo << frame_ids[camera_i][frame_i];
			fo << ", " << tfs_c;
			fo << ", " << time_stamps_global[camera_i][frame_i];
			fo << "\n";
		}
		fo.close();
	}
}

void FlirCameras::_save_timestamps_to_csv(const unsigned int camnum, const char* dirname, const std::vector<UINT64> frame_ids, const std::vector<UINT64> time_stamps, const UINT64 time_start)
{
	CString buf;
	buf.Format("%s/%s/%s.csv",
		base_directory.c_str(), dirname, camera_names[camnum].c_str());

	std::ofstream fo(buf);
	fo << "Frame #, Time stamp (msec)\n";

	// sometimes the first image has strange values and not saved
	int frame_start = 0;
	if (time_stamps.size() > 1 && frame_ids[0] == frame_ids[1])
		frame_start = 1;

	double time_from_start;
	char tfs_c[MY_CHARBUF_SIZE];
	for (unsigned int frame_i = frame_start; frame_i < time_stamps.size(); frame_i++) {
		if (time_stamps[frame_i] >= time_start)
			time_from_start = (time_stamps[frame_i] - time_start) / 1.E6;
		else
			time_from_start = -1;
		sprintf(tfs_c, "%.4f", time_from_start);
		fo << frame_ids[frame_i] << ", " << tfs_c << "\n";
	}
	fo.close();
}

void FlirCameras::run_trial(const int numframes, const double framerate)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot run trial.");
		return;
	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Setting sync settings");
	this->set_sync_settings(framerate);

	CString buf;
	if (MY_DEBUG_VERBOSITY) {
		buf.Format("Preparing dirs for capture of %d frames.", numframes);
		logInfo(buf);
	}
	this->_prepare_dirs_for_capture();

	this->synced_capture_sequence_async(numframes, framerate, true);
	//trial_num++;
}

void FlirCameras::_save_image(const UINT64 time_start, const unsigned int camera_i, Spinnaker::ImagePtr image)
{
	char buf[MY_CHARBUF_SIZE];
	sprintf(buf, "%s/%s", camera_names[camera_i].c_str(), this->_get_trial_name().c_str());
	_save_image_d(time_start, camera_i, image, buf);
}

void FlirCameras::_save_image_d(const UINT64 time_start, const unsigned int camera_i, Spinnaker::ImagePtr image, const char* dirname)
{
	char buf[MY_CHARBUF_SIZE];
	sprintf_s(buf, "%s/%s/%s_%.4f_image%I64d.jpeg",
		base_directory.c_str(), dirname,
		camera_names[camera_i].c_str(), (image->GetTimeStamp() - time_start) / 1.E6, image->GetFrameID());

	try
	{
		//bool iiu = image->IsInUse();
		//const char* gisd = Spinnaker::Image::GetImageStatusDescription(image->GetImageStatus());
		image->Save(buf);
		image->Release();
	}
	catch (const Spinnaker::Exception& me)
	{
		sprintf(buf, "Camera serial %s image error. %s", camera_names[camera_i].c_str(), me.what());
		logInfo(me.what());
	}
}

void FlirCameras::_init_all_cameras()
{
	char buf[MY_CHARBUF_SIZE];
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		if (!spkr_camera_list[i]->IsInitialized()) {
			spkr_camera_list[i]->Init();
			sprintf_s(buf, "Camera %s initialized.", spkr_camera_list[i]->GetUniqueID().c_str()); // TODO(AS) change
			logInfo(buf);
		}
	}
}

void FlirCameras::_start_acquisition_all_cameras()
{
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		if (!spkr_camera_list[i]->IsStreaming())
			spkr_camera_list[i]->BeginAcquisition();
	}
}

void FlirCameras::_stop_acquisition_all_cameras()
{
	char buf[MY_CHARBUF_SIZE];
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		if (spkr_camera_list[i]->IsStreaming()) {
			try
			{
				spkr_camera_list[i]->EndAcquisition();
				sprintf_s(buf, "Camera %s stopped acquisition.", spkr_camera_list[i]->GetUniqueID().c_str());
				logInfo(buf);
			}
			catch (const Spinnaker::Exception& me)
			{
				logInfo(me.what());
			}
		}
	}
}

void FlirCameras::init()
{
	spkr_system = Spinnaker::System::GetInstance();
	spkr_camera_list = spkr_system->GetCameras();

	this->_init_all_cameras();
	_bIsInitialized.store(true);

	this->_set_camera_names();
	this->set_reference_camera();

	this->set_default_settings();

}

void FlirCameras::release()
{
	spkr_camera_list.Clear();
	if (spkr_system)
		spkr_system->ReleaseInstance();
	reference_cam_ind = -1;
	reference_cam_serial = "";
	_bIsInitialized.store(false);
}

bool FlirCameras::isInitialized()
{
	return _bIsInitialized.load();
}

int FlirCameras::set_reference_camera(const std::string serial)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set reference camera.");
		return -1;
	}

	Spinnaker::CameraPtr c;
	c = spkr_camera_list.GetBySerial(serial);

	if (!c.IsValid()) {
		logInfo("Reference camera set to None.");
		reference_cam_ind = -1;
		reference_cam_serial = "";
	}
	else {
		reference_cam_serial = serial;

		for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
		{
			if (serial == spkr_camera_list[i]->GetUniqueID().c_str())
			{
				reference_cam_ind = i;
				break;
			}
		}

		logInfo("Reference camera set.");
	}

	return 0;
}

int FlirCameras::set_reference_camera(const char * serial)
{
	return set_reference_camera(std::string(serial));
}

int FlirCameras::set_reference_camera(const int serial)
{
	return set_reference_camera(std::to_string(serial));;
}

int FlirCameras::set_reference_camera()
{
	return set_reference_camera(std::string("none"));
}

int FlirCameras::set_reference_camera_by_index(const int ind)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set reference camera.");
		return -1;
	}

	if (ind < 0 || (unsigned int)ind >= spkr_camera_list.GetSize()) {
		logInfo("Reference camera set to None.");
		reference_cam_ind = -1;
		reference_cam_serial = "";
	}
	else {
		reference_cam_serial = string(spkr_camera_list[ind]->GetUniqueID().c_str());
		reference_cam_ind = ind;
	}

	return 0;
}

int FlirCameras::get_reference_camera_index()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot return reference camera index.");
		return -1;
	}
	return reference_cam_ind;
}

std::string FlirCameras::get_reference_camera()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot return reference camera serial.");
		return "None";
	}
	return reference_cam_serial;
}

unsigned int FlirCameras::get_number_of_cameras()
{
	return spkr_camera_list.GetSize();
}

void FlirCameras::_set_camera_names()
{
	camera_names.clear();
	char buf[MY_CHARBUF_SIZE];

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		sprintf_s(buf, "cam%s", spkr_camera_list[i]->GetUniqueID().c_str());
		camera_names.push_back(buf);
	}
}

CString FlirCameras::get_camera_trial_dirname(const char* camera_name)
{
	CString buf;
	buf.Format("%s/%s/%s",
		base_directory.c_str(), camera_name, this->_get_trial_name().c_str());

	return buf;
}

void FlirCameras::capture_image(const unsigned int camnum)
{
	this->capture_image(camnum, "./data/image.png");
}

void FlirCameras::capture_image(const unsigned int camnum, const char* filename)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture an image.");
		return;
	}

	Spinnaker::CameraPtr camera = spkr_camera_list[camnum];

	if (camera->IsStreaming())
		camera->EndAcquisition();

	camera->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_SingleFrame);

	camera->BeginAcquisition();

	Spinnaker::ImagePtr image;
	image = camera->GetNextImage(SPINNAKER_NEXT_IMAGE_WAIT);

	image->Save(filename);
	image->Release();

	camera->EndAcquisition();
}

void FlirCameras::capture_images()
{
	this->capture_images(".\\data");
}

void FlirCameras::capture_images(std::string dirname)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture images.");
		return;
	}

	char buf[MY_CHARBUF_SIZE];
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		sprintf_s(buf, "%s\\image_%s.jpeg", dirname.c_str(), camera_names[i].c_str());
		capture_image(i, buf);
	}
}

void FlirCameras::synced_capture_sequence(const long int numimages)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture synchronized sequence.");
		return;
	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Starting synced capture sequence");

	char buf[MY_CHARBUF_SIZE];
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	UINT64* time_start = new UINT64[camera_list_size];
	Spinnaker::ImagePtr image;

	logInfo("Starting acquisition.");

	if (reference_cam_ind >= 0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	for (long int i = 0; i < numimages; i++)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %d", i);
			logInfo(buf);
		}
		for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++)
		{
			image = spkr_camera_list[camera_i]->GetNextImage(SPINNAKER_NEXT_IMAGE_WAIT);
			if (i == 0)
				time_start[camera_i] = image->GetTimeStamp();

			this->_save_image(time_start[camera_i], camera_i, image);
		}
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Image %d captured", i);
			logInfo(buf);
		}
	}
	this->_stop_acquisition_all_cameras();
}

/// <summary>
/// Captures 'numimages' images or until stopped by _stop_continuous_capture. 
/// </summary>
/// <param name="numimages">Number of images to capture</param>
/// <param name="framerate">Framerate</param>
/// <param name="make_csv">If true, make a CSV for each camera with framenumbers and global and local timestamps</param>
void FlirCameras::synced_capture_sequence_async(const long int numimages, const double framerate, const bool make_csv)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture sequence.");
		return;
	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Starting continuous synced capture sequence");
	_stop_continuous_capture.store(false);
	imagesDoneSaving.store(false);

	char buf[MY_CHARBUF_SIZE];
	unsigned long int frame_num = 0;
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	UINT64* time_start = new UINT64[camera_list_size];
	//Spinnaker::ImagePtr image;
	UINT64 spinnaker_next_image_wait = (UINT64)(2 * 1000 / framerate);
	if (spinnaker_next_image_wait <= SPINNAKER_NEXT_IMAGE_WAIT)
		spinnaker_next_image_wait = SPINNAKER_NEXT_IMAGE_WAIT;

	sprintf_s(buf, "Cameras starting continuous recording trial %d", trial_num.load());
	logInfo(buf);
	std::vector<std::thread*> saving_threads;
	std::vector<std::vector<UINT64>> time_stamps(camera_list_size);
	std::vector<std::vector<UINT64>> frame_ids(camera_list_size);
	std::vector<std::vector<UINT64>> time_stamps_global(camera_list_size);

	if (reference_cam_ind >= 0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	for (size_t i = 0; i < numimages; i++)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %d", frame_num);
			logInfo(buf);
		}
		for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++)
		{
			Spinnaker::ImagePtr image;
			try
			{
				image = spkr_camera_list[camera_i]->GetNextImage(spinnaker_next_image_wait);
			}
			catch (const Spinnaker::Exception& me)
			{
				logInfo(me.what());
				continue;
			}

			if (image.IsValid() && !image->IsIncomplete()) {
				if (frame_num == 0)
					time_start[camera_i] = image->GetTimeStamp();

				if (make_csv) {
					time_stamps[camera_i].push_back(image->GetTimeStamp());
					frame_ids[camera_i].push_back(image->GetFrameID());
					time_stamps_global[camera_i].push_back(Logger::currentTimeInMilliseconds());
				}

				saving_threads.push_back(new std::thread(&FlirCameras::_save_image, this, 
					time_start[camera_i], camera_i, image));

				if (MY_DEBUG_VERBOSITY > 1) {
					sprintf_s(buf, "Image %ld captured", frame_num);
					logInfo(buf);
				}
				frame_num++;
			}
			else
				image->Release();
		}

		if (_stop_continuous_capture.load())
			break;
	}

	// export CSVs with time and frame numbers
	if (make_csv)
		_save_timestamps_to_csv(camera_list_size, frame_ids, time_stamps, time_start, time_stamps_global);

	// close saving threads
	for (size_t i = saving_threads.size(); i > 0; i--)
	{
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Closing %zu thread", i-1);
			logInfo(buf);
		}
		saving_threads[i-1]->join();
		delete saving_threads[i-1];
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Closed %zu thread", i-1);
			logInfo(buf);
		}
	}

	this->_stop_acquisition_all_cameras();

	imagesDoneSaving.store(true);
}

/// <summary>
/// Captures until interrupted by _stop_continuous_capture or m_stop. 
///	Same as synced_capture_sequence(const long int numimages), but saves images in threads.
/// </summary>
void FlirCameras::synced_capture_sequence_async()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture sequence.");
		return;
	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Starting continuous synced capture sequence");
	_stop_continuous_capture.store(false);

	char buf[MY_CHARBUF_SIZE];
	unsigned long int frame_num = 0;
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	UINT64* time_start = new UINT64[camera_list_size];
	Spinnaker::ImagePtr image;

	sprintf_s(buf, "Cameras starting continuous recording trial %d", trial_num.load());
	logInfo(buf);
	std::vector<std::thread*> saving_threads;

	if (reference_cam_ind>=0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	while (!_stop_continuous_capture.load() && !m_stop.load())
	{
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Capturing image %d", frame_num);
			logInfo(buf);
		}
		for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++)
		{
			image = spkr_camera_list[camera_i]->GetNextImage(SPINNAKER_NEXT_IMAGE_WAIT);
			if (frame_num == 0)
				time_start[camera_i] = image->GetTimeStamp();

			if (!image->IsIncomplete()) {
				saving_threads.push_back(new std::thread(&FlirCameras::_save_image, this, 
					time_start[camera_i], camera_i, image));
			}
			else
				image->Release();
		}
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Image %ld captured", frame_num);
			logInfo(buf);
		}
		frame_num++;
	}

	this->_stop_acquisition_all_cameras();

	for (size_t i = saving_threads.size(); i > 0; i--)
	{
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Closing %zu thread", i-1);
			logInfo(buf);
		}
		saving_threads[i-1]->join();
		delete saving_threads[i-1];
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Closed %zu thread", i-1);
			logInfo(buf);
		}
	}

	imagesDoneSaving.store(true);

}

void FlirCameras::capture_sequence_one_camera(const unsigned int camnum, const unsigned int numimages, const double framerate)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture sequence from one camera.");
		return;
	}

	// breakers
	_stop_continuous_capture.store(false);
	imagesDoneSaving.store(false);

	// make dirs
	char dirname[MY_CHARBUF_SIZE];
	sprintf(dirname, "oc_%s_%s", camera_names[camnum].c_str(), Logger::currentDateTime(DATE_TIME_FORMAT).c_str());

	char buf[MY_CHARBUF_SIZE];
	char dirname_long[MY_CHARBUF_SIZE];

	sprintf_s(dirname_long, "%s/%s", base_directory.c_str(), dirname);

	auto answ = CreateDirectory(dirname_long, NULL);
	if (answ) {
		sprintf(buf, "Made trial directory %s.", dirname_long);
	}
	else {
		if (GetLastError() == ERROR_ALREADY_EXISTS)
			sprintf(buf, "Trial directory %s already exists.", dirname_long);
		else
			sprintf(buf, "Encountered error %ld when making trial directory %s.", GetLastError(), dirname_long);
	}
	logInfo(buf);

	// init
	UINT64 spinnaker_next_image_wait;
	if (framerate <= 0)
		spinnaker_next_image_wait = SPINNAKER_NEXT_IMAGE_WAIT;
	else
		spinnaker_next_image_wait = (UINT64)(2 * 1000 / framerate);
	this->_stop_acquisition_all_cameras();
	this->set_trigger_mode_off();

	Spinnaker::CameraPtr camera = spkr_camera_list[camnum];

	Spinnaker::GenApi::CEnumerationPtr ptrNode = camera->GetTLStreamNodeMap().GetNode("StreamBufferHandlingMode");
	ptrNode->SetIntValue(Spinnaker::StreamBufferHandlingMode_OldestFirst);

	camera->AcquisitionFrameRateEnable.SetValue(true);
	camera->AcquisitionFrameRate.SetValue(framerate);

	camera->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_Continuous);

	// counters and buffers
	unsigned int frame_num = 0;

	UINT64 time_start;
	Spinnaker::ImagePtr image;

	sprintf_s(buf, "Camera starting continuous recording");
	logInfo(buf);
	std::vector<std::thread*> saving_threads;
	std::vector<UINT64> time_stamps;
	std::vector<UINT64> frame_ids;

	camera->BeginAcquisition();
	for (size_t i = 0; i < numimages; i++)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %d", frame_num);
			logInfo(buf);
		}

		image = camera->GetNextImage(spinnaker_next_image_wait);
		if (frame_num == 0)
			time_start = image->GetTimeStamp();

		if (!image->IsIncomplete()) {
			time_stamps.push_back(image->GetTimeStamp());
			frame_ids.push_back(image->GetFrameID());

			saving_threads.push_back(new std::thread(&FlirCameras::_save_image_d, this, time_start, camnum, image, dirname));
		}
		else
			image->Release();

		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Image %ld captured", frame_num);
			logInfo(buf);
		}
		frame_num++;

		if (_stop_continuous_capture.load())
			break;
	}

	camera->EndAcquisition();

	_save_timestamps_to_csv(camnum, dirname, frame_ids, time_stamps, time_start);

	// close saving threads
	for (size_t i = saving_threads.size(); i > 0; i--)
	{
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Closing %zu thread", i - 1);
			logInfo(buf);
		}
		saving_threads[i - 1]->join();
		delete saving_threads[i - 1];
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(buf, "Closed %zu thread", i - 1);
			logInfo(buf);
		}
	}

	imagesDoneSaving.store(true);
}

void FlirCameras::set_framerate(const double fr)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set framerate.");
		return;
	}

	double buf;
	char bufs[MY_CHARBUF_SIZE];
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		buf = spkr_camera_list[i]->AcquisitionFrameRate.GetMax();
		if (fr <= buf) {
			buf = fr;
		}
		spkr_camera_list[i]->AcquisitionFrameRateEnable.SetValue(true);
		spkr_camera_list[i]->AcquisitionFrameRate.SetValue(buf);
		sprintf_s(bufs, "Camera framerate set to %f", buf);
		logInfo(bufs);
	}
}

void FlirCameras::set_exposure_auto_continuous()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set exposure.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->ExposureAuto.SetValue(Spinnaker::ExposureAuto_Continuous);
	}
	logInfo("Exposure set to auto");
}

void FlirCameras::set_exposure_time(const double time)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set exposure.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->ExposureAuto.SetValue(Spinnaker::ExposureAuto_Off);
		spkr_camera_list[i]->ExposureTime.SetValue(time);
	}
	char buf[MY_CHARBUF_SIZE];
	sprintf(buf, "Exposure set to %f", time);
	logInfo(buf);
}

int FlirCameras::set_exposure(const string exposure)
{
	if (exposure == "auto") {
		this->set_exposure_auto_continuous();
	}
	else {
		double dexposure = atof(exposure.c_str());
		if (dexposure <= 0) {
			return -1; // either 0 exposure or not a number
		}
		else {
			this->set_exposure_time(dexposure);
		}
	}
	return 0;
}

void FlirCameras::set_gain_auto()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set gain.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->GainAuto.SetValue(Spinnaker::GainAuto_Continuous);
	}
	logInfo("Gain set to auto");
}

void FlirCameras::set_gain(const double gain)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set gain.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->GainAuto.SetValue(Spinnaker::GainAuto_Off);
		spkr_camera_list[i]->Gain.SetValue(gain);
	}
	char buf[MY_CHARBUF_SIZE];
	sprintf(buf, "Gain set to %f", gain);
	logInfo(buf);
}

int FlirCameras::set_gain(const string gain)
{
	if (gain == "auto") {
		this->set_gain_auto();
	}
	else {
		double dgain = atof(gain.c_str());
		if (dgain <= 0) {
			return -1; // either 0 gain or not a number
		}
		else {
			this->set_gain(dgain);
		}
	}
	return 0;
}

void FlirCameras::set_trigger_mode_on()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set trigger mode.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->TriggerMode.SetValue(Spinnaker::TriggerMode_On);
	}
}

void FlirCameras::set_trigger_mode_off()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set trigger mode.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	}
}

void FlirCameras::set_acquisition_mode_continuous()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set acquisition mode.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_Continuous);
	}
}

void FlirCameras::set_acquisition_mode_singleframe()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set acquisition mode.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_SingleFrame);
	}
}

void FlirCameras::set_acquisition_mode_multiframe(const int numimages)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set acquisition mode.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_MultiFrame);
		spkr_camera_list[i]->AcquisitionFrameCount.SetValue(numimages);
	}
}

void FlirCameras::set_pixelformat_rg8()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set pixel format.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->PixelFormat.SetValue(Spinnaker::PixelFormat_BayerRG8);
	}
}

void FlirCameras::set_default_settings()
{
	this->set_framerate(30.0);
	this->set_exposure_time(2500.0);
	this->set_gain(10.0);
	this->set_trigger_mode_off();
	this->set_acquisition_mode_continuous();
	//this->set_pixelformat_rg8();
}

int FlirCameras::set_sync_settings(const double framerate)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set settings for synchronisation.");
		return -1;
	}

    // The framerate has to be set only for the reference camera, and unset for other.

	this->_stop_acquisition_all_cameras();

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		Spinnaker::GenApi::CEnumerationPtr ptrNode = spkr_camera_list[i]->GetTLStreamNodeMap().GetNode("StreamBufferHandlingMode");
		ptrNode->SetIntValue(Spinnaker::StreamBufferHandlingMode_OldestFirst);
		if (i == reference_cam_ind) {
			spkr_camera_list[i]->LineSelector.SetValue(Spinnaker::LineSelector_Line2);
			spkr_camera_list[i]->LineMode.SetValue(Spinnaker::LineMode_Output);
			spkr_camera_list[i]->TriggerSource.SetValue(Spinnaker::TriggerSource_Software);
			spkr_camera_list[i]->AcquisitionFrameRateEnable.SetValue(true);
			spkr_camera_list[i]->AcquisitionFrameRate.SetValue(framerate);
			if (MY_DEBUG_VERBOSITY) {
				char buf[MY_CHARBUF_SIZE];
				sprintf_s(buf, "Reference camera framerate set to %f", framerate);
				logInfo(buf);
			}
		}
		else {
			spkr_camera_list[i]->TriggerSource.SetValue(Spinnaker::TriggerSource_Line3);
			spkr_camera_list[i]->TriggerOverlap.SetValue(Spinnaker::TriggerOverlap_ReadOut);
			spkr_camera_list[i]->AcquisitionFrameRateEnable.SetValue(false);
		}
	}
	this->set_trigger_mode_on();

	this->set_acquisition_mode_continuous();

	this->_start_acquisition_all_cameras();

	if (MY_DEBUG_VERBOSITY)
		logInfo("Synchronization settings set.");

	return 0;
}
