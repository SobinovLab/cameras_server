// CStreamDialog.cpp : implementation file
//

#include "stdafx.h"
#include "ProtocolApp.h"
#include "CStreamDialog.h"
#include "afxdialogex.h"


// CStreamDialog dialog

IMPLEMENT_DYNAMIC(CStreamDialog, CDialogEx)

CStreamDialog::CStreamDialog(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_STREAM_DIALOG, pParent)
{

}

CStreamDialog::~CStreamDialog()
{
}

void CStreamDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CStreamDialog, CDialogEx)
END_MESSAGE_MAP()


// CStreamDialog message handlers
