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
	serverAddress.Format(_T("%s:%d"), ip, port);

	// refresh the update structure
	this->csu.reset();

	CameraCommunicatorSImpl service(&this->csu, this->serverStatusGuiEdt, this->serverLogGuiEdt);

	ServerBuilder builder;
	builder.AddListeningPort(std::string(serverAddress), grpc::InsecureServerCredentials());
	builder.RegisterService(&service);
	//std::unique_ptr<Server> server(builder.BuildAndStart());
	server = builder.BuildAndStart();
	//this->server = server;

	CString buf;
	buf.Format(_T("Server is listening at %s\n"), serverAddress);
	setServerStatusGui(_T("Listening"));
	appendServerLog(buf);

	server->Wait();

}

void CameraServer::stop()
{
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

Status CameraCommunicatorSImpl::StartRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr)
{
	csu->trialNumber.store(srq->code());
	csu->startRecording.store(true);

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Start recording command\n"));

	return Status::OK;
}

Status CameraCommunicatorSImpl::CaptureSingleImage(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr)
{
	csu->successUpdate = false;
	csu->captureSingleImage.store(true);

	// HEREHRHHEHE

	sr->set_code(0);
	sr->set_description("OK");

	appendServerLog(_T("Capture single image command\n"));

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
	this->reset();
}

CameraServerUpdates::~CameraServerUpdates()
{
}

void CameraServerUpdates::reset()
{
	framerate.store(0);
	framerateUpdate.store(false);

	recordingPeriod.store(0);
	recordingPeriodUpdate.store(false);

	referenceCamera.store(0);
	referenceCameraUpdate.store(false);

	prepareRecording.store(false);
	startRecording.store(false);
}
