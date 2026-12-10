#include "FlirCameras.h"

// debugging log
#define MY_DEBUG_VERBOSITY 0
// Used only for floating-point number conversions and small messages
#define MY_CHARBUF_SIZE 1000

using namespace std;
using namespace Spinnaker; 
using namespace Spinnaker::GenApi; 
using namespace Spinnaker::GenICam;
using json = nlohmann::json;
namespace fs = experimental::filesystem;


FlirCameras::FlirCameras()
{
}

FlirCameras::~FlirCameras()
{
	stop_continuous_capture();
	waitUntilImagesFinishSaving();
	release();
}

void FlirCameras::stop_continuous_capture()
{
	_stop_continuous_capture.store(true);
}

void FlirCameras::_save_timestamps_to_csv(const std::string filename, const std::vector<UINT64> frame_ids, 
	const std::vector<UINT64> time_stamps, const UINT64 time_start, const std::vector<UINT64> time_stamps_global)
{
	double time_from_start;
	char tfs_c[MY_CHARBUF_SIZE];

	// open file
	std::ofstream fo(filename);
	fo << "Frame #, Time stamp (msec), Global Time Stamp (msec)\n";

	// FIX sometimes the first image has strange values and not saved
	unsigned int frame_start = 0;
	if (time_stamps.size() > 1 && frame_ids[0] == frame_ids[1])
		frame_start = 1;

	for (unsigned int frame_i = frame_start; frame_i < time_stamps.size(); frame_i++) {
		// For some reason images in the buffer have later timestamp than the first image
		if (time_stamps[frame_i] >= time_start)
			time_from_start = (time_stamps[frame_i] - time_start) / 1.E6;
		else
			time_from_start = -1;

		sprintf(tfs_c, "%.4f", time_from_start);
		fo << frame_ids[frame_i];
		fo << ", " << tfs_c;
		fo << ", " << time_stamps_global[frame_i];
		fo << "\n";
	}

	fo.close();
}

void FlirCameras::_save_timestamps_to_csv_all_cameras(const string trial_name,
	const std::vector<std::vector<UINT64>> frame_ids, const std::vector<std::vector<UINT64>> time_stamps, 
	const std::vector<UINT64> time_start, const std::vector<std::vector<UINT64>> time_stamps_global)
{
	for (unsigned int camera_i = 0; camera_i < frame_ids.size(); camera_i++)
	{
		// where to save
		vector<string> nested_dirnames = _trialCameraDirectoryOrder(base_directory, camera_names[camera_i], trial_name);
		string buf = Directories::nestedDirnamesToString(nested_dirnames);

		_save_timestamps_to_csv_one_camera(nested_dirnames, camera_names[camera_i], frame_ids[camera_i], 
			time_stamps[camera_i], time_start[camera_i], time_stamps_global[camera_i]);
	}
}

void FlirCameras::_save_timestamps_to_csv_one_camera(const std::vector<std::string> nested_dirnames, 
	const std::string camera_name,
	const std::vector<UINT64> frame_ids, const std::vector<UINT64> time_stamps,
	const UINT64 time_start, const std::vector<UINT64> time_stamps_global)
{
	string buf = Directories::nestedDirnamesToString(nested_dirnames);
	int res = 0;

	// check if the tree is empty
	if (buf.size() == 0) {
		buf = "./";
	}
	else {
		// make the directory
		res = Directories::createDirectory(nested_dirnames, false);
	}

	if (res < 0) {
		// could not make the directory
		string reply = "Could not make directory " + buf + ". Aborting saving csv for the camera.";
		logError(reply.c_str());
	}
	else {
		// filename
		buf += camera_name + ".csv";

		_save_timestamps_to_csv(buf, frame_ids, time_stamps, time_start, time_stamps_global);
	}
}

/// <summary>
/// Evokes the main _save_image function with trial-based filename and directory structure.
/// Function is static to avoid touching class shared resourses.
/// </summary>
/// <param name="time_start"></param>
/// <param name="base_directory"></param>
/// <param name="camera_name"></param>
/// <param name="trial_name"></param>
/// <param name="image"></param>
void FlirCameras::_save_image_trial(const UINT64 time_start, const string base_directory, const string camera_name, 
	const string trial_name, Spinnaker::ImagePtr image)
{
	// default directories
	vector<string> nested_dirnames = _trialCameraDirectoryOrder(base_directory, camera_name, trial_name);

	// default filename
	string filename = _imageFilename(camera_name, image, time_start);

	_save_image(filename, image, nested_dirnames);
}

/// <summary>
/// Saves an image in the desired folder with provided filename and handles exceptions. Thread safe
/// </summary>
/// <param name="filename"></param>
/// <param name="image"></param>
/// <param name="nested_dirnames">If empty, saves to current directory. Optional argument, defaults to empty.</param>
void FlirCameras::_save_image(const string filename, Spinnaker::ImagePtr image, const vector<string> nested_dirnames)
{
	// make a string representation of directory
	string buf = Directories::nestedDirnamesToString(nested_dirnames);

	// check if nested_dirnames is empty
	int res = 0;
	if (buf.size() == 0) {
		buf = "./";
	}
	else {
		// TODO make an optional flag to create directories, have it disabled in trials
		// make directories and handle errors
		res = Directories::createDirectory(nested_dirnames, false);
		if (res < 0) {
			// could not make the directory
			string reply = "Could not make directory " + buf + ". Releasing image.";
			logError(reply.c_str());
		}
	}

	buf += filename;

	Spinnaker::JPEGOption jpegoption;
	// Could not see the difference between 100% JPEG and the default 75% in the optput images
	//jpegoption.quality = 100;

	// Save
	if (res >= 0) {
		try
		{
			image->Save(buf.c_str(), jpegoption);
		}
		catch (const Spinnaker::Exception& me)
		{
			buf = "Image saving error. Image " + buf + " Error: " + me.what();
			logError(buf.c_str());
		}
	}

	// Release
	try  // if the camera was reset, the image buffer is wiped
	{
		image->Release();
	}
	catch (const Spinnaker::Exception& me)
	{
		buf = "Image releasing error. Image " + buf + " Error: " + me.what();
		logError(buf.c_str());
	}
}

void FlirCameras::_init_all_cameras()
{
	string buf;
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		if (!spkr_camera_list[i]->IsInitialized()) {
			spkr_camera_list[i]->Init();
			buf = "Camera " + spkr_camera_list[i]->DeviceSerialNumber.GetValue() + " initialized.";
			logInfo(buf.c_str());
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
	string buf;
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		if (spkr_camera_list[i]->IsInitialized() && spkr_camera_list[i]->IsStreaming()) {
			try
			{
				spkr_camera_list[i]->EndAcquisition();
				buf = "Camera " + spkr_camera_list[i]->DeviceSerialNumber.GetValue() + " stopped acquisition.";
				logInfo(buf.c_str());
			}
			catch (const Spinnaker::Exception& me)
			{
				logError(me.what());
			}
		}
	}
}



vector<string> FlirCameras::_trialCameraDirectoryOrder(const string base_directory, const string camera_name, const string trial_name)
{
	vector<string> path_parts = { base_directory, camera_name, trial_name };

	// Join path parts
	fs::path trial_directory = fs::path(path_parts[0]) / path_parts[1] / path_parts[2];

	// Check if the directory already exists
	int trial_number = 1; // This is the suffix to be added (trial_name_trial_number)
	while (fs::exists(trial_directory) && trial_number <= 9)
	{
		// Append (trial_number) to trial_name
		path_parts[2] = trial_name + "_" + to_string(trial_number);
		trial_directory = fs::path(path_parts[0]) / path_parts[1] / path_parts[2];
		trial_number++;
	}

	// If trial_number is greater than 9, throw an error
	if (trial_number > 99 && fs::exists(trial_directory))
	{
		throw runtime_error("Error: Unable to create a unique trial directory.");
	}

	return path_parts;
}


string FlirCameras::_imageFilename(const string camera_name, const double time, const uint64_t id, const string ext)
{
	char time_buf[MY_CHARBUF_SIZE];
	sprintf(time_buf, "%.4f", time);
	return camera_name + "_" + time_buf + "_image" + to_string(id) + ext;
}

std::string FlirCameras::_imageFilename(const std::string camera_name, const Spinnaker::ImagePtr image, const UINT64 time_start)
{
	return _imageFilename(camera_name, (image->GetTimeStamp() - time_start) / 1.E6, image->GetFrameID());
}

UINT64 FlirCameras::estimate_best_next_image_grab_timeout(const double framerate)
{
	UINT64 bnigt = 0;
	if (framerate > 0)
		bnigt = (UINT64)((UINT64)2 * (UINT64)1000 / framerate);

	// at minimum, wait the predefined period
	if (bnigt <= next_image_grab_timeout)
		bnigt = next_image_grab_timeout;
	return bnigt;
}

int FlirCameras::init(string config_dir)
{
	spkr_system = Spinnaker::System::GetInstance();
	spkr_camera_list = spkr_system->GetCameras();

	this->_init_all_cameras();
	_bIsInitialized.store(true);

	this->_set_camera_names();
	this->set_reference_camera();

	// has to be done before setting default settings
	_camera_exposure_configured.clear();
	_camera_exposure_configured.resize(spkr_camera_list.GetSize(), false);
	_camera_gain_configured.clear();
	_camera_gain_configured.resize(spkr_camera_list.GetSize(), false);
	// FIX hard to replicate:
	// Sometimes it breaks randomly on setting the RGB parameters after wrong release last time, only powercycle helps
	// bool try_reset = false;
	try
	{
		this->set_default_settings();
	}
	catch (const Spinnaker::Exception& me) {
		logError(me.what());

		// try_reset = true;

		logError(me.what());

		release();

		return -1;
	}

	//if (try_reset) {
	//	try
	//	{
	//		this->reset_cameras();
	//		Sleep(5000);  // TODO: MAKE POWERCYCLE BUTTON
	//		this->set_default_settings();
	//	}
	//	catch (const Spinnaker::Exception& me) {
	//		logError(me.what());

	//		release();

	//		return -1;
	//	}
	//}

	readConfigDir(config_dir);

	return 0;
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

bool FlirCameras::areImagesDoneSaving()
{
	return _imagesDoneSaving.load();
}

void FlirCameras::waitUntilImagesFinishSaving(const long maxPeriodSecs)
{
	auto start = Times::getCurrentTime();
	while (!_imagesDoneSaving && !Times::isTimeout(start, maxPeriodSecs)) {}
}

void FlirCameras::readConfigDir(std::string config_dir)
{
	for (size_t i_cam = 0; i_cam < spkr_camera_list.GetSize(); i_cam++) {
		string filename = config_dir + camera_names[i_cam] + ".json";
		if (!experimental::filesystem::exists(filename))
			continue;
		// TODO mark configured cameras

		ifstream ifs(filename);
		try {
			json camera_json = json::parse(ifs);

			// gain
			if (camera_json.find("gain") != camera_json.end()) {
				set_gain_single_camera(camera_json.at("gain"), i_cam);
				_camera_gain_configured[i_cam] = true;
			}
			// exposure
			if (camera_json.find("exposure") != camera_json.end()) {
				set_exposure_single_camera(camera_json.at("exposure"), i_cam);
				_camera_exposure_configured[i_cam] = true;
			}
		}
		catch (const json::exception& e)
		{
			string buf = "Could not read camera config file " + filename + ". Error: " + string(e.what());
			logError(buf.c_str());
		}
	}
}

int FlirCameras::set_reference_camera(const std::string serial)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set reference camera.");
		return -1;
	}

	reference_cam_ind = -1;
	reference_cam_serial = "";

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		if (serial == spkr_camera_list[i]->DeviceSerialNumber.GetValue().c_str()) {
			reference_cam_serial = serial;
			reference_cam_ind = i;
			break;
		}
	}

	if (reference_cam_ind < 0) {
		logInfo("Reference camera set to None.");
	}
	else {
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
		reference_cam_serial = string(spkr_camera_list[ind]->DeviceSerialNumber.GetValue().c_str());
		reference_cam_ind = ind;
	}

	return 0;
}

int FlirCameras::get_reference_camera_index()
{
	if (!isInitialized()) {
		logWarning("Cameras not initialized, cannot return reference camera index.");
		return -1;
	}
	return reference_cam_ind;
}

std::string FlirCameras::get_reference_camera()
{
	if (!isInitialized()) {
		logWarning("Cameras not initialized, cannot return reference camera serial.");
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
	camera_serials.clear();
	string buf;

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		buf = "cam" + spkr_camera_list[i]->DeviceSerialNumber.GetValue();
		camera_names.push_back(buf);
		camera_serials.push_back(string(spkr_camera_list[i]->DeviceSerialNumber.GetValue()));
	}
}

/// <summary>
/// Captures an image from the specified camera with a default camera-based filename into base_directory.
/// </summary>
/// <param name="camnum"></param>
void FlirCameras::capture_image(const unsigned int camnum)
{
	vector<string> nested_dirnames = { base_directory };
	string filename = camera_names[camnum] + ".jpeg";
	capture_image(camnum, filename, nested_dirnames);
}

void FlirCameras::capture_image(const unsigned int camnum, const string filename, vector<string> nested_dirnames)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture an image.");
		return;
	}

	// get a hold of camera
	Spinnaker::CameraPtr camera = spkr_camera_list[camnum];

	// runs in a capturing thread, an uncaught exception terminates the program
	try
	{
		// change the acquisition mode
		if (camera->IsStreaming())
			camera->EndAcquisition();
		// synced capture leaves the cameras waiting for the hardware trigger, the image would never arrive
		camera->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
		camera->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_SingleFrame);

		// capture image
		camera->BeginAcquisition();
		Spinnaker::ImagePtr image = camera->GetNextImage(estimate_best_next_image_grab_timeout());

		// save image
		_save_image(filename, image, nested_dirnames);

		camera->EndAcquisition();
	}
	catch (const Spinnaker::Exception& me)
	{
		// a camera left streaming is stopped by the next capture
		string buf = "Could not capture an image from " + camera_names[camnum] + ". Error: " + me.what();
		logError(buf.c_str());
	}
}

void FlirCameras::capture_images()
{
	capture_images(base_directory);
}

void FlirCameras::capture_images(string dirname)
{
	vector<string> nested_dirnames = { dirname };
	capture_images(nested_dirnames);
}

void FlirCameras::capture_images(std::vector<std::string> nested_dirnames)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture images.");
		return;
	}

	string filename;
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		filename = camera_names[i] + ".jpeg";
		capture_image(i, filename, nested_dirnames);
	}
}

void FlirCameras::synced_capture(const unsigned long long numimages, const double framerate, const string trial_name)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture synchronized sequence.");
		return;
	}

	logInfo("Starting synced capture");

	// atomic state variables
	_imagesDoneSaving = false;
	_stop_continuous_capture = false;

	// variables for running
	char buf[MY_CHARBUF_SIZE];
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	vector<bool> first_image_captured(camera_list_size);  // used to capture the first image timepoint
	for (size_t camera_i = 0; camera_i < camera_list_size; camera_i++)
		first_image_captured[camera_i] = false;
	vector<UINT64> time_start(camera_list_size);  // time of the first image
	Spinnaker::ImagePtr image;
	UINT64 bnigt = estimate_best_next_image_grab_timeout(framerate);

	logInfo("Starting acquisition.");

	if (reference_cam_ind >= 0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	for (unsigned long long frame_num = 0; frame_num < numimages; frame_num++) {
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %llu", frame_num);
			logInfo(buf);
		}
		for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++) {
			try {
				image = spkr_camera_list[camera_i]->GetNextImage(bnigt);
			}
			catch (const Spinnaker::Exception& me) {
				logError(me.what());
				continue;
			}

			if (image.IsValid() && !image->IsIncomplete()) {
				if (!first_image_captured[camera_i]) {
					time_start[camera_i] = image->GetTimeStamp();
					first_image_captured[camera_i] = true;
				}

				_save_image_trial(time_start[camera_i], this->base_directory, camera_names[camera_i], trial_name, image);

				if (MY_DEBUG_VERBOSITY > 1) {
					sprintf_s(buf, "Image %llu captured", frame_num);
					logInfo(buf);
				}
			}
		}
		if (_stop_continuous_capture.load())
			break;
	}
	_stop_acquisition_all_cameras();
	_imagesDoneSaving = true;
}

/// <summary>
/// Attempts to capture 'numimages' images or until stopped by _stop_continuous_capture. Saves images in threads.
/// </summary>
/// <param name="numimages">Number of images to capture</param>
/// <param name="framerate">Framerate</param>
/// <param name="make_csv">If true, make a CSV for each camera with framenumbers and global and local timestamps</param>
void FlirCameras::synced_capture_async(const unsigned long long numimages, const double framerate, const string trial_name, const bool make_csv)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture sequence.");
		return;
	}

	logInfo("Starting continuous synced capture");
	
	// atomic state variables
	_stop_continuous_capture.store(false);
	_imagesDoneSaving.store(false);

	// local variables
	char buf[MY_CHARBUF_SIZE];
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	vector<bool> first_image_captured(camera_list_size);  // used to capture the first image timepoint
	for (size_t camera_i = 0; camera_i < camera_list_size; camera_i++)
		first_image_captured[camera_i] = false;
	vector<UINT64> time_start(camera_list_size);  // time of the first image
	Spinnaker::ImagePtr image;
	UINT64 bnigt = estimate_best_next_image_grab_timeout(framerate);

	std::vector<std::thread*> saving_threads;  // threads that keep images
	// local variables for CSV saving 
	std::vector<std::vector<UINT64>> time_stamps(camera_list_size);
	std::vector<std::vector<UINT64>> frame_ids(camera_list_size);
	std::vector<std::vector<UINT64>> time_stamps_global(camera_list_size);

	sprintf_s(buf, "Cameras starting continuous recording trial %s", trial_name.c_str());
	logInfo(buf);

	// trigger
	if (reference_cam_ind >= 0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	for (unsigned long long frame_num = 0; frame_num < numimages; frame_num++)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %llu", frame_num);
			logInfo(buf);
		}
		for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++)
		{
			try
			{
				image = spkr_camera_list[camera_i]->GetNextImage(bnigt);
			}
			catch (const Spinnaker::Exception& me)
			{
				logError(me.what());
				continue;
			}

			if (image.IsValid() && !image->IsIncomplete()) {
				if (!first_image_captured[camera_i]) {
					time_start[camera_i] = image->GetTimeStamp();
					first_image_captured[camera_i] = true;
				}

				if (make_csv) {
					time_stamps[camera_i].push_back(image->GetTimeStamp());
					frame_ids[camera_i].push_back(image->GetFrameID());
					time_stamps_global[camera_i].push_back(Times::getCurrentTimeInMilliSecs());
				}

				//// OVERLOADED function example
				//// requesting a specific overload of _save_image
				//const auto& threadfunc = static_cast<void(*)(const UINT64, const string, const string, const string, Spinnaker::ImagePtr)>(
				//	FlirCameras::_save_image_trial);

				//// starting a saving thread
				//saving_threads.push_back(new std::thread(threadfunc, 
				//	time_start[camera_i], this->base_directory, camera_names[camera_i], trial_name, image));

				// NO OVERLOAD variant:
				// starting a saving thread
				saving_threads.push_back(new thread(&FlirCameras::_save_image_trial,
					(time_start[camera_i]), base_directory, (camera_names[camera_i]), trial_name, image));

			}
			else 
				image->Release();
		}

		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Image %llu capture attempt finished", frame_num);
			logInfo(buf);
		}

		if (_stop_continuous_capture)
			break;

	}

	// export CSVs with time and frame numbers
	if (make_csv)
		_save_timestamps_to_csv_all_cameras(trial_name, frame_ids, time_stamps, time_start, time_stamps_global);

	// close saving threads
	for (size_t i = saving_threads.size(); i > 0; i--)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Closing %zu thread", i-1);
			logInfo(buf);
		}
		saving_threads[i-1]->join();
		delete saving_threads[i-1];
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Closed %zu thread", i-1);
			logInfo(buf);
		}
	}

	// has to be afterwards because otherwise releases the buffer
	_stop_acquisition_all_cameras();

	_imagesDoneSaving.store(true);
}

/// <summary>
/// Attempts to capture images until stopped by _stop_continuous_capture. Saves images in threads.
/// </summary>
/// <param name="framerate">Framerate</param>
/// <param name="make_csv">If true, make a CSV for each camera with framenumbers and global and local timestamps</param>
void FlirCameras::synced_capture_async(const double framerate, const std::string trial_name, const bool make_csv)
{
	synced_capture_async(ULLONG_MAX, framerate, trial_name, make_csv);
}

void FlirCameras::synced_capture_bq(const unsigned long long numimages, const double framerate, const std::string trial_name, const bool make_csv)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture sequence.");
		return;
	}

	logInfo("Starting continuous synced capture using buffered capture queue.");

	// atomic state variables
	_stop_continuous_capture.store(false);
	_imagesDoneSaving.store(false);

	// local variables
	char buf[MY_CHARBUF_SIZE];
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	Spinnaker::ImagePtr image;
	UINT64 bnigt = estimate_best_next_image_grab_timeout(framerate);

	// make dirs for output
	vector<string> output_dirnames;
	for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++) {
		vector<string> nested_dirnames = _trialCameraDirectoryOrder(base_directory, camera_names[camera_i], trial_name);
		string dirname = Directories::nestedDirnamesToString(nested_dirnames);
		if (Directories::createDirectory(nested_dirnames, false) < 0) {
			// could not make the directory
			string reply = "Could not make directory " + dirname + ". Aborting capture.";
			logError(reply.c_str());
			return;
		}
		output_dirnames.push_back(dirname);
	}

	vector< shared_ptr<FrameSavingBuffer>> saving_buffers;
	for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++) {
		saving_buffers.push_back(
			make_shared<FrameSavingBuffer>(
				camera_names[camera_i], output_dirnames[camera_i], static_cast<float> (framerate),
				spkr_camera_list[camera_i]->Width.GetValue(),
				spkr_camera_list[camera_i]->Height.GetValue()
				));
	}

	sprintf_s(buf, "Cameras starting continuous recording trial %s", trial_name.c_str());
	logInfo(buf);

	// image transfer buffer
	cv::Mat cvmat;
	bool bFirstImage = true;
	Spinnaker::ImageProcessor ip;
	Spinnaker::ImagePtr conv_image;

	bool image_acquired;
	// trigger
	if (reference_cam_ind >= 0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	for (unsigned long long frame_num = 0; frame_num < numimages; frame_num++)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %llu", frame_num);
			logInfo(buf);
		}
		for (unsigned int camera_i = 0; camera_i < camera_list_size; camera_i++)
		{
			image_acquired = false;
			try
			{
				image = spkr_camera_list[camera_i]->GetNextImage(bnigt);
				image_acquired = true;
			}
			catch (const Spinnaker::Exception& me)
			{
				logError(me.what());
				continue;
			}

			if (image_acquired && image.IsValid() && !image->IsIncomplete()) {
				if (bFirstImage) {
					bFirstImage = false;
					cvmat = cv::Mat(
						image->GetHeight() + image->GetYPadding(), 
						image->GetWidth() + image->GetXPadding(), CV_8UC3);
				}

				// convert
				conv_image = ip.Convert(image, Spinnaker::PixelFormat_BGR8);
				cvmat.data = (uchar*)conv_image->GetData();

				// export
				saving_buffers[camera_i]->add(
					Frame(
						cvmat.clone(), 
						Times::getCurrentTimeInMilliSecs(), 
						image->GetTimeStamp(), 
						image->GetFrameID()));
				image->Release();
			}
			else
				image->Release();
		}

		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Image %llu capture attempt finished", frame_num);
			logInfo(buf);
		}

		if (_stop_continuous_capture)
			break;

	}

	// request closing of the image buffer
	for (auto& sb : saving_buffers)
		sb->stop_request = true;

	// wait for all saving bufs
	for (auto& sb : saving_buffers)
		sb->stop_wait();

	// has to be afterwards because otherwise releases the buffer
	_stop_acquisition_all_cameras();

	_imagesDoneSaving.store(true);
}

void FlirCameras::synced_capture_bq(const double framerate, const std::string trial_name, const bool make_csv)
{
	synced_capture_bq(ULLONG_MAX, framerate, trial_name, make_csv);
}

void FlirCameras::synced_capture_bq_cp_thread(
	Spinnaker::CameraPtr pCam, const std::string camera_name, const std::string output_dirname,
	const double framerate, const UINT64 bnigt)
{
	Spinnaker::ImagePtr image;
	FrameSavingBuffer fsb(
		camera_name, output_dirname, static_cast<float> (framerate),
		pCam->Width.GetValue(),
		pCam->Height.GetValue()
	);

	// image transfer buffer
	cv::Mat cvmat;
	bool bFirstImage = true;
	Spinnaker::ImageProcessor ip;
	Spinnaker::ImagePtr conv_image;

	while (!_stop_continuous_capture)
	{

		try
		{
			image = pCam->GetNextImage(bnigt);
		}
		catch (const Spinnaker::Exception& me)
		{
			logError(me.what());
			continue;
		}

		if (image.IsValid() && !image->IsIncomplete()) {
			if (bFirstImage) {
				bFirstImage = false;
				cvmat = cv::Mat(
					image->GetHeight() + image->GetYPadding(),
					image->GetWidth() + image->GetXPadding(), CV_8UC3);
			}

			// convert
			conv_image = ip.Convert(image, Spinnaker::PixelFormat_BGR8);
			cvmat.data = (uchar*)conv_image->GetData();

			// export
			fsb.add(Frame(
				cvmat.clone(),
				Times::getCurrentTimeInMilliSecs(),
				image->GetTimeStamp(),
				image->GetFrameID()));
		}

		// release
		image->Release();
	}
	fsb.stop_request = true;
	fsb.stop_wait();
}

void FlirCameras::synced_capture_bq_cp(const double period, const double framerate, const std::string trial_name)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture.");
		return;
	}

	logInfo("Starting continuous synced capture using buffered capture queue for each camera.");

	// atomic state variables
	_stop_continuous_capture.store(false);
	_imagesDoneSaving.store(false);

	// local variables
	char buf[MY_CHARBUF_SIZE];
	unsigned int camera_list_size = spkr_camera_list.GetSize();
	UINT64 bnigt = estimate_best_next_image_grab_timeout(framerate);

	// make dirs for output
	vector<string> output_dirnames;
	for (size_t camera_i = 0; camera_i < camera_list_size; camera_i++) {
		vector<string> nested_dirnames = _trialCameraDirectoryOrder(base_directory, camera_names[camera_i], trial_name);
		string dirname = Directories::nestedDirnamesToString(nested_dirnames);

		int res = Directories::createDirectory(nested_dirnames, false);

		if (res < 0) {
			// could not make the directory
			string reply = "Could not make directory " + dirname + ". Aborting capture.";
			logError(reply.c_str());
			return;
		}
		output_dirnames.push_back(dirname);
	}

	// start threads
	vector<thread*> camera_threads;
	for (size_t camera_i = 0; camera_i < camera_list_size; camera_i++) {
		camera_threads.push_back(new thread(
			&FlirCameras::synced_capture_bq_cp_thread,
			this,
			spkr_camera_list[camera_i],
			camera_names[camera_i],
			output_dirnames[camera_i],
			framerate, bnigt
		));
	}

	auto startTime = Times::getCurrentTime();
	// trigger
	if (reference_cam_ind >= 0)
		spkr_camera_list[reference_cam_ind]->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);
	while (!Times::isTimeout(startTime, period))
	{
		if (_stop_continuous_capture)
			break;
		Sleep(5);
	}
	_stop_continuous_capture = true;
	for (auto ct : camera_threads) {
		ct->join();
		delete ct;
	}

	// has to be afterwards because otherwise releases the buffer
	_stop_acquisition_all_cameras();

	_imagesDoneSaving.store(true);
}

void FlirCameras::capture_one_camera(const unsigned int camnum, const unsigned int numimages, const double framerate,
	const std::string trial_name, const bool make_csv)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot capture sequence from one camera.");
		return;
	}

	// breakers
	_stop_continuous_capture.store(false);
	_imagesDoneSaving.store(false);

	// where to save
	vector<string> nested_dirnames = { base_directory, trial_name };

	// local variables
	char buf[MY_CHARBUF_SIZE];
	unsigned int frame_num = 0;
	UINT64 bnigt = estimate_best_next_image_grab_timeout(framerate);
	Spinnaker::CameraPtr camera = spkr_camera_list[camnum];
	bool first_image_captured = false;  // used to capture the first image timepoint
	UINT64 time_start = 0;
	Spinnaker::ImagePtr image;
	std::vector<std::thread*> saving_threads;  // threads that keep images

	// local variables for CSV saving
	std::vector<UINT64> time_stamps;
	std::vector<UINT64> frame_ids;
	std::vector<UINT64> time_stamps_global;

	sprintf_s(buf, "Camera starting continuous recording from one camera");
	logInfo(buf);

	camera->BeginAcquisition();
	for (unsigned long long frame_num = 0; frame_num < numimages; frame_num++)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Capturing image %llu", frame_num);
			logInfo(buf);
		}
		try
		{
			image = camera->GetNextImage(bnigt);
		}
		catch (const Spinnaker::Exception& me)
		{
			logError(me.what());
			continue;
		}

		if (image.IsValid() && !image->IsIncomplete()) {
			if (!first_image_captured) {
				time_start = image->GetTimeStamp();
				first_image_captured = true;
			}

			if (make_csv) {
				time_stamps.push_back(image->GetTimeStamp());
				frame_ids.push_back(image->GetFrameID());
				time_stamps_global.push_back(Times::getCurrentTimeInMilliSecs());
			}

			string filename = _imageFilename(camera_names[camnum], image, time_start);

			// starting a saving thread
			saving_threads.push_back(new std::thread(&FlirCameras::_save_image,
				filename, image, nested_dirnames));

		}
		else
			image->Release();

		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Image %llu capture attempt finished", frame_num);
			logInfo(buf);
		}

		if (_stop_continuous_capture)
			break;

	}

	if (make_csv)
		_save_timestamps_to_csv_one_camera(nested_dirnames, camera_names[camnum], frame_ids, time_stamps,
			time_start, time_stamps_global);

	// close saving threads
	for (size_t i = saving_threads.size(); i > 0; i--)
	{
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Closing %zu thread", i - 1);
			logInfo(buf);
		}
		saving_threads[i - 1]->join();
		delete saving_threads[i - 1];
		if (MY_DEBUG_VERBOSITY > 1) {
			sprintf_s(buf, "Closed %zu thread", i - 1);
			logInfo(buf);
		}
	}

	// has to be afterwards because otherwise releases the buffer
	camera->EndAcquisition();

	_imagesDoneSaving.store(true);
}

void FlirCameras::capture_one_camera(const unsigned int camnum, const unsigned int numimages, const double framerate, 
	const bool make_csv)
{
	string trial_name = "oc_" + camera_names[camnum] + "_" + Times::getFormattedDateTime();
	capture_one_camera(camnum, numimages, framerate, trial_name, make_csv);
}

/// <summary>
/// Sets framerate to each camera.
/// Individualized return because can fail at setting a single camera
/// </summary>
/// <param name="fr"></param>
/// <returns>Returns a list of cameras that could not set the framerate. If returned first element is negative, not initialized.</returns>
vector<int> FlirCameras::set_framerate(const double fr)
{
	vector<int> answ;
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set framerate.");
		answ.push_back(-1);
		return answ;
	}

	double buf;
	char bufs[MY_CHARBUF_SIZE];
	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++) {
		// called from the server monitor thread, an uncaught exception terminates the program
		try
		{
			// check against the max
			buf = spkr_camera_list[i]->AcquisitionFrameRate.GetMax();
			if (fr > buf) {
				answ.push_back(i);
			}
			else {
				buf = fr;
			}

			// set
			spkr_camera_list[i]->AcquisitionFrameRateEnable.SetValue(true);
			spkr_camera_list[i]->AcquisitionFrameRate.SetValue(buf);
		}
		catch (const Spinnaker::Exception& me)
		{
			logError(me.what());
			continue;
		}

		// log
		if (MY_DEBUG_VERBOSITY) {
			sprintf_s(bufs, "Camera framerate set to %f", buf);
			logInfo(bufs);
		}
	}
	return answ;
}

void FlirCameras::set_exposure_auto_continuous()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set exposure.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		if (!_camera_exposure_configured[i])
			spkr_camera_list[i]->ExposureAuto.SetValue(Spinnaker::ExposureAuto_Continuous);
	}

	if (MY_DEBUG_VERBOSITY) 
		logInfo("Exposure set to auto.");
}

void FlirCameras::set_exposure_time(const double time)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set exposure.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		if (!_camera_exposure_configured[i]) {
			spkr_camera_list[i]->ExposureAuto.SetValue(Spinnaker::ExposureAuto_Off);
			spkr_camera_list[i]->ExposureTime.SetValue(time);
		}
	}

	if (MY_DEBUG_VERBOSITY) {
		char buf[MY_CHARBUF_SIZE];
		sprintf(buf, "Exposure set to %f microseconds.", time);
		logInfo(buf);
	}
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
			// out of range throws, e.g. exposure longer than the frame period
			try
			{
				this->set_exposure_time(dexposure);
			}
			catch (const Spinnaker::Exception& me)
			{
				logError(me.what());
				return -1;
			}
		}
	}
	return 0;
}

int FlirCameras::set_exposure_single_camera(const std::string exposure, size_t i_cam)
{
	if (exposure == "auto") {
		spkr_camera_list[i_cam]->ExposureAuto.SetValue(Spinnaker::ExposureAuto_Continuous);
	}
	else {
		double dexposure = atof(exposure.c_str());
		if (dexposure <= 0) {
			return -1; // either 0 exposure or not a number
		}
		else {
			spkr_camera_list[i_cam]->ExposureAuto.SetValue(Spinnaker::ExposureAuto_Off);
			spkr_camera_list[i_cam]->ExposureTime.SetValue(dexposure);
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
		if (!_camera_gain_configured[i])
			spkr_camera_list[i]->GainAuto.SetValue(Spinnaker::GainAuto_Continuous);
	}

	if (MY_DEBUG_VERBOSITY) 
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
		if (!_camera_gain_configured[i]) {
			spkr_camera_list[i]->GainAuto.SetValue(Spinnaker::GainAuto_Off);
			spkr_camera_list[i]->Gain.SetValue(gain);
		}
	}

	if (MY_DEBUG_VERBOSITY) {
		char buf[MY_CHARBUF_SIZE];
		sprintf(buf, "Gain set to %f.", gain);
		logInfo(buf);
	}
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
			// out of range throws
			try
			{
				this->set_gain(dgain);
			}
			catch (const Spinnaker::Exception& me)
			{
				logError(me.what());
				return -1;
			}
		}
	}
	return 0;
}

int FlirCameras::set_gain_single_camera(const std::string gain, size_t i_cam)
{
	if (gain == "auto") {
		spkr_camera_list[i_cam]->GainAuto.SetValue(Spinnaker::GainAuto_Continuous);
	}
	else {
		double dgain = atof(gain.c_str());
		if (dgain <= 0) {
			return -1; // either 0 gain or not a number
		}
		else {
			spkr_camera_list[i_cam]->GainAuto.SetValue(Spinnaker::GainAuto_Off);
			spkr_camera_list[i_cam]->Gain.SetValue(dgain);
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

	if (MY_DEBUG_VERBOSITY)
		logInfo("Trigger mode set to ON.");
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

	if (MY_DEBUG_VERBOSITY)
		logInfo("Trigger mode set to OFF.");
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

	if (MY_DEBUG_VERBOSITY)
		logInfo("Continuous acquisition mode set.");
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

	if (MY_DEBUG_VERBOSITY)
		logInfo("Single frame acquisition mode set.");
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

	if (MY_DEBUG_VERBOSITY)
		logInfo("Multiframe acquisition mode set.");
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

		 // opencv conversion
		 // spkr_camera_list[i]->PixelFormat.SetValue(Spinnaker::PixelFormat_BGR8);
	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Pixel format set.");
}

void FlirCameras::set_performance_parameters()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set performance parameters.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		Spinnaker::CameraPtr pCam = spkr_camera_list[i];

		// Device Link Throughput Limit setting
		CIntegerPtr ptrDeviceLinkThroughputLimit = pCam->GetNodeMap().GetNode("DeviceLinkThroughputLimit");
		if (IsWritable(ptrDeviceLinkThroughputLimit))
		{
			// Set throughput close to the maximum limit 125000000  <- outdated example
			const int64_t deviceLinkThroughputLimit = 499000000;  // check on PC
			ptrDeviceLinkThroughputLimit->SetValue(deviceLinkThroughputLimit);
		}

		// Packet size, Packet delay setting
		CIntegerPtr ptrPacketSize = pCam->GetNodeMap().GetNode("GevSCPSPacketSize");
		if (IsWritable(ptrPacketSize))
		{
			// Set packet size to maximum value
			const int64_t packetSize = 9000;
			ptrPacketSize->SetValue(packetSize);
		}

		//CIntegerPtr ptrPacketDelay = pCam->GetNodeMap().GetNode("GevSCPD");
		//if (!IsWritable(ptrPacketDelay))
		//{
		//	// Set packet delay 9000 by using formula packet delay x 8
		//	// for BFS only, there is 8 bit internal tick
		//	// for Gen 2 cameras , just use packet delay 9000
		//	const int64_t packetDelay = 9000;
		//	ptrPacketDelay->SetValue(packetDelay);
		//}

	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Performance parameters set.");
}

void FlirCameras::init_reset_cameras()
{
	if (isInitialized()) {
		logError("Cameras initialized, cannot init-reset.");
		return;
	}

	spkr_system = Spinnaker::System::GetInstance();
	spkr_camera_list = spkr_system->GetCameras();

	this->_init_all_cameras();
	_bIsInitialized.store(true);

	this->reset_cameras();

	this->release();
}

void FlirCameras::reset_cameras()
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot reset.");
		return;
	}

	for (unsigned int i = 0; i < spkr_camera_list.GetSize(); i++)
	{
		spkr_camera_list[i]->DeviceReset();
	}

	if (MY_DEBUG_VERBOSITY)
		logInfo("Cameras reset.");
}

void FlirCameras::set_default_settings()
{
	this->_stop_acquisition_all_cameras();

	this->set_framerate(30.0);
	this->set_exposure_time(2500.0);
	this->set_gain(10.0);
	this->set_trigger_mode_off();
	this->set_acquisition_mode_continuous();
	this->set_pixelformat_rg8();
	// doesn't do much
	//this->set_performance_parameters();
}
/// <summary>
/// Common settings for recording synchronized images from multiple cameras.
/// Run prior to:
///		synced_capture
///		synced_capture_async
/// </summary>
/// <param name="framerate"></param>
/// <returns></returns>
int FlirCameras::set_synced_capture_settings(const double framerate)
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
			// clamp as in set_framerate, above the max throws (USB2 connection, long exposure)
			double fr = spkr_camera_list[i]->AcquisitionFrameRate.GetMax();
			if (framerate <= fr)
				fr = framerate;
			else
				logWarning("Reference camera cannot reach the framerate, setting its max.");
			spkr_camera_list[i]->AcquisitionFrameRate.SetValue(fr);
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

	// will not acquire images until the trigger is set to off on reference camera
	this->_start_acquisition_all_cameras();

	if (MY_DEBUG_VERBOSITY)
		logInfo("Synchronization settings set.");

	return 0;
}

int FlirCameras::set_capture_one_camera_settings(const unsigned int camnum, const double framerate)
{
	if (!isInitialized()) {
		logError("Cameras not initialized, cannot set settings for synchronisation.");
		return -1;
	}

	// The framerate has to be set only for the reference camera, and unset for other.

	this->_stop_acquisition_all_cameras();

	Spinnaker::CameraPtr camera = spkr_camera_list[camnum];

	Spinnaker::GenApi::CEnumerationPtr ptrNode = camera->GetTLStreamNodeMap().GetNode("StreamBufferHandlingMode");
	ptrNode->SetIntValue(Spinnaker::StreamBufferHandlingMode_OldestFirst);

	camera->AcquisitionFrameRateEnable.SetValue(true);
	camera->AcquisitionFrameRate.SetValue(framerate);

	camera->AcquisitionMode.SetValue(Spinnaker::AcquisitionMode_Continuous);

	camera->TriggerMode.SetValue(Spinnaker::TriggerMode_Off);

	if (MY_DEBUG_VERBOSITY)
		logInfo("One camera recording settings set.");

	return 0;
}
