#include "stdafx.h"
#include "CameraServer.h"

CameraServer::CameraServer()
{
	ip = "localhost";
	port = 60000;
	stopServer.store(false);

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

	CameraCommunicatorSImpl service(&this->csu);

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

	// main server loop
	//while (!stopServer.load())
	//{
	//}
	OutputDebugString(_T("Out of loop \n"));

	//setServerStatusGui(_T("Stopped"));
	//OutputDebugString(_T("Sent stopped status\n"));
	//appendServerLog(_T("Server stopped.\n"));

	//OutputDebugString(_T("Finished line\n"));
	//OutputDebugString(_T("Shutdown server\n"));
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

CameraCommunicatorSImpl::CameraCommunicatorSImpl(CameraServerUpdates* csu_)
{
	this->csu = csu_;
}

Status CameraCommunicatorSImpl::SetFramerate(ServerContext* context, const SetFramerateRequest* setFramerateRequest, SetFramerateResponse* setFramerateResponse)
{
	// set the framerate in the gui
	csu->framerate.store(setFramerateRequest->framerate());
	csu->framerateUpdate.store(true);

	setFramerateResponse->set_code(0);
	setFramerateResponse->set_description("OK");

	OutputDebugString(_T("Set framerate\n"));
	//appendServerLog(_T("Server stopped.\n"));

	return Status::OK;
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
}
