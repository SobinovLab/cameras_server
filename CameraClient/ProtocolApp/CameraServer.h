#pragma once

#include <atomic>

class CameraServer
{
public:
	CameraServer();
	virtual ~CameraServer();

	virtual void run();

	std::atomic<bool> stopServer;
	CEdit* serverStatusGuiEdt;
	CEdit* serverLogGuiEdt;

	CString ip;
	long port;

private:
	void setServerStatusGui(CString status);
	void appendServerLog(CString text);
};

