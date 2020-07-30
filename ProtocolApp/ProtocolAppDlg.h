
// ProtocolAppDlg.h : header file
//

#pragma once

#include <atomic>         // std::atomic
#include <cstdlib>
#include <string>
#include <thread>
#include <future>
#include <ctime>
#include <algorithm>
#include "Protocol.h"
#include "ProtocolApp.h"
#include "CStaticColor.h"
#include "CStreamDialog.h"
#include "CameraServer.h"

#ifndef NDEBUG
	#define new DEBUG_NEW
#endif

// CProtocolAppDlg dialog
class CProtocolAppDlg : public CDialogEx
{
// Construction
public:
	CProtocolAppDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_PROTOCOLAPP_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support

// Implementation
protected:
	virtual void OnOK() override;
	enum UpdateDataDirection { FromVariablesToControls = FALSE, FromControlsToVariables = TRUE };

	HICON m_hIcon;
	
	///////// edit controls
	//CEdit m_gainEdtCtrl;
	//CEdit m_exposureEdtCtrl;
	//CEdit m_outputFolderEdtCtrl;
	CListBox m_cameraLstCtrl;
	CEdit m_serverStatusCtrl;
	CEdit m_serverLogCtrl;
	CComboBox m_serverPresetCtrl;

	//////// Thread control
	// Protocol 
	std::thread * protocolThread;
	Protocol m_protocol;
	atomic<bool> m_stopProtocol;

	void stopProtocolThread();

	// trial
	std::thread * trialMonitorThread;
	atomic<bool> m_startTrial;
	atomic<bool> m_stopTrial;
	atomic<bool> m_trialTimout;
	atomic<int> m_trialNumber;

	virtual void trialMonitor();

	// client
	std::thread* cameraServerThread;
	std::thread* cameraServerMonitorThread;
	atomic<bool> stopCsm;
	virtual void cameraServerMonitor(CameraServerUpdates* csu);
	CameraServer m_cameraServer;
	bool isCameraServerRunning();

	// capturing in a separate thread
	void cameraCaptureInParallel();
	std::thread* cameraCaptureThread;

	/////// Stream from camera to window (does not work yet)
	vector<CStreamDialog*> m_streamDialogues;
	vector<int> m_streamDialogCameraId;

	//////// Enable/disable fields
	void enableProtocolCtrls(bool enable);
	void enableICFields(bool enable);
	void enableECFields(bool enable);
	void enableSystemFields(bool enable);
	void enableFiledsCameraInitialized(bool init);
	void enableServerCtrls(bool enable);
	void enableServerCaptureCtrls(bool enable);

	/////// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();

	// load/save
	afx_msg void OnSaveProtBtnClicked();
	afx_msg void OnLoadProtBtnClicked();

	// Camera System
	afx_msg void OnInitSystemBtnClicked();
	afx_msg void OnReleaseSystemBtnClicked();
	afx_msg void OnClearAllBtnClicked();
	afx_msg void OnDeselectBtnClicked();
	afx_msg void OnSelectAllBtnClicked();
	afx_msg void OnSetReferenceBtnClicked();
	afx_msg void OnCaptureSingleFrameBtnClicked();
	afx_msg void OnStreamBtnClicked();

	// Client
	afx_msg void OnStartServerBtnClicked();
	afx_msg void OnStopServerBtnClicked();
	afx_msg void OnCaptureBtnClicked();
	afx_msg void OnPrepareClientCaptureBtnClicked();
	afx_msg void OnServerPresetSelectionChanged();
	afx_msg void OnBreakCaptureBtnClicked();

	void fillCameraList(std::vector<std::string> cameraNames);
	void setReferenceCameraText(int ind);
	
	DECLARE_MESSAGE_MAP()
};