#include "stdafx.h"
#include "CameraServer.h"

CameraServer::CameraServer()
{
	ip = "localhost";
	port = 60000;

}

CameraServer::~CameraServer()
{
}

void CameraServer::run()
{
	setServerStatusGui(_T("Starting..."));
	appendServerLog(_T("Starting server...\n"));

	CString serverAddress;
	serverAddress.Format(_T("%s:%ld"), ip.GetString(), port);

	// refresh the update structure
	this->csu.reset();

	CameraCommunicatorSImpl service(&this->csu, this->serverStatusGuiEdt, this->serverLogGuiEdt);

	ServerBuilder builder;
	builder.AddListeningPort(std::string(serverAddress), grpc::InsecureServerCredentials());
	builder.RegisterService(&service);
	server = builder.BuildAndStart();
	// null if the address cannot be bound, e.g. ip of another PC or port in use
	if (!server) {
		setServerStatusGui(_T("Failed"));
		appendServerLog(_T("Server failed to start. Check the ip and port.\n"));
		return;
	}

	CString buf;
	buf.Format(_T("Server is listening at %s\n"), serverAddress.GetString());
	setServerStatusGui(_T("Listening"));
	appendServerLog(buf);

	server->Wait();
}

void CameraServer::stop()
{
	if (server)
		server->Shutdown();
	setServerStatusGui(_T("Stopped"));
	appendServerLog(_T("Server stopped.\n"));
}

void CameraServer::setServerStatusGui(CString status)
{
	if (serverStatusGuiEdt)
		serverStatusGuiEdt->SetWindowText(status);
}

void CameraServer::appendServerLog(CString text)
{
	if (serverLogGuiEdt) {
		int idx = GetWindowTextLength(*serverLogGuiEdt);
		CT2A ascii(text, CP_UTF8);
		SendMessage(*serverLogGuiEdt, EM_SETSEL, (WPARAM)idx, (LPARAM)idx);
		SendMessage(*serverLogGuiEdt, EM_REPLACESEL, 0, (LPARAM)ascii.m_psz);
	}
}

CameraCommunicatorSImpl::CameraCommunicatorSImpl(CameraServerUpdates* csu_, CEdit* serverStatusGuiEdt, CEdit* serverLogGuiEdt)
{
	this->csu = csu_;
	this->serverStatusGuiEdt = serverStatusGuiEdt;
	this->serverLogGuiEdt = serverLogGuiEdt;
}

Status CameraCommunicatorSImpl::SetTimestamp(ServerContext* context, const SetTimestampRequest* setTimestampRequest, SimpleResponse* sr)
{
	int ts = setTimestampRequest->timestamp();
	csu->timestamp.store(ts);
	csu->timestampUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	CString ts_str;
	ts_str.Format("%d", ts);
	appendServerLog(_T("Timestamp arrived: " + ts_str + "\n"));

	return Status::OK;
 }

Status CameraCommunicatorSImpl::SetFramerate(ServerContext* context, const SetFramerateRequest* setFramerateRequest, SimpleResponse* sr)
{
	// set the framerate in the gui
	csu->framerate.store(setFramerateRequest->framerate());
	csu->framerateUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Framerate arrived\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::SetRecordingPeriod(ServerContext* context, const SetRecordingPeriodRequest* setRecordingPeriodRequest, SimpleResponse* sr)
{
	csu->recordingPeriod.store(setRecordingPeriodRequest->time());
	csu->recordingPeriodUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Recording period arrived\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::SetReferenceCamera(ServerContext* context, const SetReferenceCameraRequest* setReferenceCameraRequest, SimpleResponse* sr)
{
	csu->referenceCamera.store(setReferenceCameraRequest->serial());
	csu->referenceCameraUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Reference camera serial arrived\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::SetDirectory(ServerContext* context, const SetDirectoryRequest* sdirr, SimpleResponse* sr)
{
	//csu->outputDirectory.store(sdirr->directory().c_str());
	csu->outputDirectoryUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Output directory arrived\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::SetGain(ServerContext* context, const SetGainRequest* sgair, SimpleResponse* sr)
{
	csu->gain.store(sgair->gain());
	csu->gainType.store(sgair->gain_type());
	csu->gainUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Gain arrived\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::SetExposure(ServerContext* context, const SetExposureRequest* sexpr, SimpleResponse* sr)
{
	csu->exposure.store(sexpr->exposure());
	csu->exposureType.store(sexpr->exposure_type());
	csu->exposureUpdate.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Exposure arrived\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::PrepareRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr)
{
	csu->prepareRecording.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Prepare recording command\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::StartRecording(ServerContext* context, const StartRecordingRequest* srrq, SimpleResponse* sr)
{
	// Request the main thread to process the command
	csu->successUpdate = false;
	csu->trialNumber.store(srrq->trialnumber());
	csu->startRecording.store(true);

	appendServerLog(_T("Start recording command\n"));

	// wait if it was successfull
	auto timoutStart = Times::getCurrentTime();
	while (!csu->successUpdate.load() && !Times::isTimeout(timoutStart, csu->responseWaitTimeout)) {}

	// formulate response to the client
	if (csu->successUpdate.load()) {
		if (csu->success == 0) {
			sr->set_code(0);
			sr->set_description("OK");
		}
		else {
			sr->set_code(csu->success);
			sr->set_description("Problems starting recording. Possible still recording.");
		}
	}
	else {
		sr->set_code(-1);
		sr->set_description("Main thread not responding.");
	}

	return Status::OK;
}

Status CameraCommunicatorSImpl::CaptureSingleImage(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr)
{
	// Request the main thread to process the command
	csu->successUpdate = false;
	csu->captureSingleImage.store(true);
	appendServerLog(_T("Capture single image command\n"));

	// wait if it was successfull
	auto timoutStart = Times::getCurrentTime();
	while (!csu->successUpdate.load() && !Times::isTimeout(timoutStart, csu->responseWaitTimeout)) {}

	// formulate response to the client
	if (csu->successUpdate.load()) {
		if (csu->success == 0) {
			sr->set_code(0);
			sr->set_description("OK");
		}
		else {
			sr->set_code(csu->success);
			sr->set_description("Problems starting recording. Possible still recording.");
		}
	}
	else {
		sr->set_code(-1);
		sr->set_description("Main thread not responding.");
	}

	return Status::OK;
}

Status CameraCommunicatorSImpl::BreakRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr)
{
	csu->breakRecording.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Break recording command\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::AreYouDoneSaving(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr)
{
	// Request the main thread to process the command
	csu->successUpdate = false;
	csu->doneSavingRequest = true;
	appendServerLog(_T("Done Saving request.\n"));

	// wait if it was successfull
	auto timoutStart = Times::getCurrentTime();
	while (!csu->successUpdate.load() && !Times::isTimeout(timoutStart, csu->responseWaitTimeout)) {}

	// formulate response to the client
	if (csu->successUpdate.load()) {
		if (csu->success == 1) {
			sr->set_code(1);
			sr->set_description("Saving is finished.");
		}
		else {
			sr->set_code(0);
			sr->set_description("Saving is not finished.");
		}
	}
	else {
		sr->set_code(-1);
		sr->set_description("Main thread not responding.");
	}
	
	return Status::OK;
}

Status CameraCommunicatorSImpl::SyncMessageTrialStart(ServerContext* context, const Empty* eq, Empty* es)
{
	csu->syncTrialStart = true;
	return Status::OK;
}

Status CameraCommunicatorSImpl::SyncMessageTrialEnd(ServerContext* context, const Empty* eq, Empty* es)
{
	csu->syncTrialEnd = true;
	return Status::OK;
}

void CameraCommunicatorSImpl::setServerStatusGui(CString status)
{
	if (serverStatusGuiEdt)
		serverStatusGuiEdt->SetWindowText(status);
}

void CameraCommunicatorSImpl::appendServerLog(CString text)
{
	if (serverLogGuiEdt) {
		int idx = GetWindowTextLength(*serverLogGuiEdt);
		CT2A ascii(text, CP_UTF8);
		SendMessage(*serverLogGuiEdt, EM_SETSEL, (WPARAM)idx, (LPARAM)idx);
		SendMessage(*serverLogGuiEdt, EM_REPLACESEL, 0, (LPARAM)ascii.m_psz);
	}
}

CameraServerUpdates::CameraServerUpdates()
{
}

CameraServerUpdates::~CameraServerUpdates()
{
}

void CameraServerUpdates::reset()
{
	framerateUpdate.store(false);
	recordingPeriodUpdate.store(false);
	referenceCameraUpdate.store(false);
	outputDirectoryUpdate.store(false);
	gainUpdate.store(false);
	exposureUpdate.store(false);

	prepareRecording.store(false);
	startRecording.store(false);
	captureSingleImage.store(false);
	breakRecording.store(false);
	successUpdate.store(false);
}
