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
	appendServerLog(TEXT("Starting server...\n"));


	CStringA buf;
	buf.Format(TEXT("Server is listening at %s:%d\n"), ip, port);
	setServerStatusGui(_T("Listening"));
	appendServerLog(buf);

	// main server loop
	while (!stopServer.load())
	{
	}
	OutputDebugString(_T("Out of loop \n"));

	//setServerStatusGui(serverStatusGuiEdt, _T("Stopped"));
	OutputDebugString(_T("Sent stopped status\n"));
	//appendServerLog(serverLogGuiEdt, TEXT("Server stopped.\n"));

	OutputDebugString(_T("Finished line\n"));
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

