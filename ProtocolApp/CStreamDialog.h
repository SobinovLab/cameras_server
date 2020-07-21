#pragma once


// CStreamDialog dialog

class CStreamDialog : public CDialogEx
{
	DECLARE_DYNAMIC(CStreamDialog)

public:
	CStreamDialog(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CStreamDialog();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_STREAM_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
};
