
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
	// camera list
	CListBox m_cameraLstCtrl;

	// server
	CEdit m_serverStatusCtrl;
	CEdit m_serverLogCtrl;
	CComboBox m_serverPresetCtrl;

	// buttons capture-based enabled or disabled
	CButton m_captureBtn;
	CButton m_captureSingleFrameBtn;
	CButton m_captureOneCameraBtn;
	CButton m_breakBtn;
	CButton m_setReferenceBtn;

	// runtime edts
	CEdit m_outputFolderEdt;
	CEdit m_currentTrialCtrl;

	// camera settings
	CEdit m_gainEdt;
	CEdit m_exposureEdt;
	CEdit m_framerateEdt;
	CEdit m_periodEdt;

	// collection for m_protocol
	vector<CWnd*>* startWnds;
	vector<CWnd*>* stopWnds;

	//////// Thread control
	Protocol m_protocol;
	int updateProtocolParameters();

	// capturing in a separate thread
	void cameraCaptureSingleImage();
	void cameraCaptureInParallel();
	void cameraCaptureOneCamera(int camnum);
	std::thread* cameraCaptureThread;  // contains currently running capture thread
	atomic<bool> bCamerasCapturing;  // needed to block commands from server if capturing

	void setCurrentTrial(int currentTrial);

	//////// Enable/disable fields
	void enableProtocolCtrls(bool enable);
	void enableSystemFields(bool enable);
	void enableFiledsCameraInitialized(bool init);
	void enableServerCtrls(bool enable);
	void enableCapturingCtrls(bool enable);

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
	afx_msg void OnCaptureOneCameraBtnClicked();

	// Client
	afx_msg void OnStartServerBtnClicked();
	afx_msg void OnStopServerBtnClicked();
	afx_msg void OnCaptureBtnClicked();
	afx_msg void OnServerPresetSelectionChanged();
	afx_msg void OnBreakCaptureBtnClicked();

	void fillCameraList(std::vector<std::string> cameraNames);
	void setReferenceCameraText(int ind);
	
	DECLARE_MESSAGE_MAP()
};