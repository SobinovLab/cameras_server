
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
	enum UpdateDataDirection { FromVariablesToControls = FALSE, FromControlsToVariables = TRUE };

	HICON m_hIcon;
	
	CEdit m_currentTrialEdtCtrl;
	CEdit m_maxWaitEdtCtrl;
	CEdit m_frameRateEdtCtrl;
	CEdit m_gainEdtCtrl;
	CEdit m_exposureEdtCtrl;
	CComboBox m_textureComboCtrl;
	CListBox m_texturesLstCtrl;

	std::thread * protocolThread;
	Protocol m_protocol;
	atomic<bool> m_stopProtocol;

	std::thread * trialMonitorThread;
	atomic<bool> m_startTrial;
	atomic<bool> m_stopTrial;
	atomic<bool> m_trialTimout;
	atomic<int> m_trialNumber;

	virtual void trialMonitor();

	void stopProtocolThread();
	// Generated message map functions
	virtual BOOL OnInitDialog();
	void enableProtocolCtrls(bool enable);
	void enableTrialCtrls(bool enable);

	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnSaveProtBtnClicked();
	afx_msg void OnLoadProtBtnClicked();
	afx_msg void OnStartProtocolBtnClicked();
	afx_msg void OnStopProtocolBtnClicked();
	afx_msg void OnAppendTextureBtnClicked();
	afx_msg void OnRemoveSelectedBtnClicked();
	afx_msg void OnAppendRandomizedOrderBtnClicked();
	afx_msg void OnStartTrialBtnClicked();
	afx_msg void OnStopTrialBtnClicked();
	afx_msg void OnClearAllBtnClicked();
	
	DECLARE_MESSAGE_MAP()
};