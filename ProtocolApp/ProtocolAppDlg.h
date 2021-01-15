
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
	CButton m_checkUsb3Btn;

	// runtime edts
	CEdit m_outputFolderEdt;
	CEdit m_currentTrialCtrl;

	// camera settings
	CEdit m_gainEdt;
	CEdit m_exposureEdt;
	CEdit m_framerateEdt;
	CEdit m_periodEdt;

	// collection for m_protocol
	std::vector<CWnd*>* startWnds;
	std::vector<CWnd*>* stopWnds;
	std::vector<CEdit*>* parameterWnds;

	//////// Protocol control
	Protocol m_protocol;
	int updateProtocolParameters();

	//////// Enable/disable fields
	void enableProtocolCtrls(bool enable);
	void enableSystemFields(bool enable);
	void enableServerCtrls(bool enable);

	/////// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();

	// Camera System
	afx_msg void OnInitSystemBtnClicked();
	afx_msg void OnReleaseSystemBtnClicked();

	afx_msg void OnClearAllBtnClicked();
	afx_msg void OnDeselectBtnClicked();
	afx_msg void OnSelectAllBtnClicked();
	afx_msg void OnSetReferenceBtnClicked();

	afx_msg void OnCaptureSingleFrameBtnClicked();
	afx_msg void OnCaptureOneCameraBtnClicked();
	afx_msg void OnCaptureBtnClicked();
	afx_msg void OnBreakCaptureBtnClicked();

	afx_msg void OnCheckUsb3BtnClicked();

	// Client
	afx_msg void OnStartServerBtnClicked();
	afx_msg void OnStopServerBtnClicked();
	afx_msg void OnServerPresetSelectionChanged();

	void fillCameraList(std::vector<std::string> cameraNames);
	void setReferenceCameraText(int ind);
	
	DECLARE_MESSAGE_MAP()
};