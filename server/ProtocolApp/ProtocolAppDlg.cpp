// ProtocolAppDlg.cpp : implementation file
//

#include "ProtocolAppDlg.h"

constexpr auto ENABLED = true;
constexpr auto DISABLED = false;

// CProtocolAppDlg dialog

CProtocolAppDlg::CProtocolAppDlg(CWnd* pParent /*=nullptr*/) : CDialogEx(IDD_PROTOCOLAPP_DIALOG, pParent), m_stopProtocol(false)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CProtocolAppDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_CURRENT_TRIAL_EDT_BOX, m_currentTrialEdtCtrl);
	DDX_Control(pDX, IDC_MAX_WAIT_EDT_BOX, m_maxWaitEdtCtrl);
	DDX_Control(pDX, IDC_FRAME_RATE_EDT, m_frameRateEdtCtrl);
	DDX_Control(pDX, IDC_GAIN_EDT, m_gainEdtCtrl);
	DDX_Control(pDX, IDC_EXPOSURE_EDT, m_exposureEdtCtrl);

	DDX_Control(pDX, IDC_TEXTURE_COMBO, m_textureComboCtrl);
	DDX_Control(pDX, IDC_TEXTURES_LST, m_texturesLstCtrl);
	
	DDX_Text(pDX, IDC_MAX_WAIT_EDT_BOX, m_protocol.params.maxWaitTime);
	DDX_Text(pDX, IDC_FRAME_RATE_EDT, m_protocol.params.framerate);
	DDX_Text(pDX, IDC_GAIN_EDT, m_protocol.params.gain);
	DDX_Text(pDX, IDC_EXPOSURE_EDT, m_protocol.params.exposure);

	CString str;
	for (int i = 0; i < m_protocol.params.texture_list.size(); i++) {
		m_textureComboCtrl.AddString(m_protocol.params.texture_list[i].c_str());
	}
	m_textureComboCtrl.SetCurSel(0);

	this->enableProtocolCtrls(ENABLED);
	this->enableTrialCtrls(ENABLED);
	GetDlgItem(IDC_START_TRIAL_BTN)->EnableWindow(DISABLED);
}

BEGIN_MESSAGE_MAP(CProtocolAppDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_LOAD_CONFIG_BTN, OnLoadProtBtnClicked)
	ON_BN_CLICKED(IDC_SAVE_CONFIG_BTN, OnSaveProtBtnClicked)
	ON_BN_CLICKED(IDC_STOP_PROTOCOL_BTN, OnStopProtocolBtnClicked)
	ON_BN_CLICKED(IDC_START_PROTOCOL_BTN, OnStartProtocolBtnClicked)
	ON_BN_CLICKED(IDC_APPEND_TEXTURE_BTN, OnAppendTextureBtnClicked)
	ON_BN_CLICKED(IDC_REMOVE_SELECTED_BTN, OnRemoveSelectedBtnClicked)
	ON_BN_CLICKED(IDC_APPEND_RANDOMIZED_ORDER_BTN, OnAppendRandomizedOrderBtnClicked)
	ON_BN_CLICKED(IDC_START_TRIAL_BTN, OnStartTrialBtnClicked)
	ON_BN_CLICKED(IDC_STOP_TRIAL_BTN, OnStopTrialBtnClicked)
	ON_BN_CLICKED(IDC_CLEAR_ORDER_BTN, OnClearAllBtnClicked)
END_MESSAGE_MAP()

// CProtocolAppDlg message handlers
BOOL CProtocolAppDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CProtocolAppDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	UINT command = (nID & 0xFFF0);

	if (command == SC_CLOSE) {
		OnStopProtocolBtnClicked();
	}
	CDialogEx::OnSysCommand(nID, lParam);
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CProtocolAppDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CProtocolAppDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CProtocolAppDlg::OnStartProtocolBtnClicked()
{
	UpdateData(FromControlsToVariables);
	enableProtocolCtrls(DISABLED);
	m_stopProtocol.store(false);
	protocolThread = new thread(&Protocol::run, &m_protocol, &m_stopProtocol, &m_startTrial, &m_stopTrial, &m_trialTimout, &m_trialNumber, &m_currentTrialEdtCtrl);

	enableTrialCtrls(ENABLED);

	m_trialTimout.store(false);
	trialMonitorThread = new thread(&CProtocolAppDlg::trialMonitor, this);
}

void CProtocolAppDlg::OnStopProtocolBtnClicked()
{
	stopProtocolThread();
	enableProtocolCtrls(ENABLED);

	enableTrialCtrls(ENABLED);
	GetDlgItem(IDC_START_TRIAL_BTN)->EnableWindow(DISABLED);
}

void CProtocolAppDlg::OnAppendTextureBtnClicked()
{
	int sel = m_textureComboCtrl.GetCurSel();
	if (sel != CB_ERR)
		m_texturesLstCtrl.AddString(m_protocol.params.texture_list[sel].c_str());
}

void CProtocolAppDlg::OnRemoveSelectedBtnClicked()
{
	int nCount = m_texturesLstCtrl.GetCount();
	for (int i = nCount-1; i >= 0; i--)
	{
		if (m_texturesLstCtrl.GetSel(i) > 0) {
			m_texturesLstCtrl.DeleteString(i);
		}
	}
}

void CProtocolAppDlg::OnAppendRandomizedOrderBtnClicked()
{
	std::srand(unsigned(std::time(0)));

	std::vector<std::string> vec(m_protocol.params.texture_list);
	std::random_shuffle(vec.begin(), vec.end());
	for (int i = 0; i < vec.size(); i++)
	{
		m_texturesLstCtrl.AddString(vec[i].c_str());
	}
}

void CProtocolAppDlg::OnStartTrialBtnClicked()
{
	m_startTrial.store(true);
	enableTrialCtrls(DISABLED);

}

void CProtocolAppDlg::OnStopTrialBtnClicked()
{
	m_stopTrial.store(true);
}

void CProtocolAppDlg::OnClearAllBtnClicked()
{
	int nCount = m_texturesLstCtrl.GetCount();
	for (int i = m_texturesLstCtrl.GetCount() - 1; i >= 0; i--)
	{
		m_texturesLstCtrl.DeleteString(i);
	}
}

void CProtocolAppDlg::trialMonitor()
{
	char buf[MY_CHARBUF_SIZE];
	CString buf2;
	int n;
	while (!m_stopProtocol.load()) {
		while (!m_trialTimout.load() && !m_stopProtocol.load())
			Sleep(10);
		if (m_stopProtocol.load())
			break;
		m_trialTimout.store(false);

		if (m_texturesLstCtrl.GetCount() > 0) {
			n = m_texturesLstCtrl.GetTextLen(0);
			m_texturesLstCtrl.GetText(0, buf2.GetBuffer(n));
			buf2.ReleaseBuffer();
			sprintf_s(buf, "Trial #%d finished. Texture %s was used.", m_trialNumber.load(), (const char *)buf2);
			m_texturesLstCtrl.DeleteString(0);
		}
		else {
			sprintf_s(buf, "Trial #%d finished. Unknown texture was used.", m_trialNumber.load());
		}
		logInfo(buf);

		enableTrialCtrls(ENABLED);
		GetDlgItem(IDC_START_TRIAL_BTN)->EnableWindow(DISABLED);
		while (!m_protocol.trialDoneSaving.load() && !m_stopProtocol.load())
			Sleep(10);
		m_protocol.trialDoneSaving.store(true);
		GetDlgItem(IDC_START_TRIAL_BTN)->EnableWindow(ENABLED);
	}
}

void CProtocolAppDlg::stopProtocolThread()
{
	if (protocolThread) {
		m_stopProtocol.store(true);
		protocolThread->join();
		delete protocolThread; protocolThread = nullptr;
	}

	if (trialMonitorThread) {
		trialMonitorThread->join();
		delete trialMonitorThread; trialMonitorThread = nullptr;
	}
}

void CProtocolAppDlg::enableProtocolCtrls(bool enable)
{
	GetDlgItem(IDC_START_PROTOCOL_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_LOAD_CONFIG_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SAVE_CONFIG_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_MAX_WAIT_EDT_BOX)->EnableWindow(enable);
	GetDlgItem(IDC_FRAME_RATE_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_GAIN_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_EXPOSURE_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_STOP_PROTOCOL_BTN)->EnableWindow(!enable);
}

void CProtocolAppDlg::enableTrialCtrls(bool enable)
{
	GetDlgItem(IDC_TEXTURES_LST)->EnableWindow(enable);
	GetDlgItem(IDC_TEXTURE_COMBO)->EnableWindow(enable);
	GetDlgItem(IDC_START_TRIAL_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_APPEND_TEXTURE_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_APPEND_RANDOMIZED_ORDER_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_REMOVE_SELECTED_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_CLEAR_ORDER_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_STOP_TRIAL_BTN)->EnableWindow(!enable);
}

void CProtocolAppDlg::OnSaveProtBtnClicked()
{
	UpdateData(FromControlsToVariables); // updates the frequency of interest
	const TCHAR szFilter[] = _T("Protocol Files (*.pro)|*.pro||");
	CFileDialog dlg(FALSE, _T("Saving a Protocol Config File"), NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter, this);
	if (dlg.DoModal() == IDOK)
	{
		CString sFilePath = dlg.GetPathName();
		std::ofstream os(sFilePath);
		os << m_protocol.params.maxWaitTime << " ";
		os << m_protocol.params.framerate << " ";
		os << m_protocol.params.gain << " ";
		os << m_protocol.params.exposure << endl;
	}
}

void CProtocolAppDlg::OnLoadProtBtnClicked()
{
	const TCHAR szFilter[] = _T("Protocol Files (*.pro)|*.pro||");
	CFileDialog dlg(TRUE, _T("Opening a Protocol Config File"), NULL, NULL, szFilter, this);
	if (dlg.DoModal() == IDOK)
	{
		CString sFilePath = dlg.GetPathName();
		std::ifstream is(sFilePath);
		std::istream_iterator<double> start(is), end;
		std::vector<double> params(start, end);
		if (params.size() != 4)
		{
			AfxMessageBox("Error loading protocol params. Wrong parameters number!");
			return;
		}
		m_protocol.params.maxWaitTime = (long)params[0];
		m_protocol.params.framerate = (double)params[1];
		m_protocol.params.gain = (double)params[2];
		m_protocol.params.exposure = (double)params[3];
		UpdateData(FromVariablesToControls);
	}
}