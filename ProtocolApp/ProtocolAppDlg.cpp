// ProtocolAppDlg.cpp : implementation file
//

#include "ProtocolAppDlg.h"

using namespace std;

constexpr auto ENABLED = true;
constexpr auto DISABLED = false;

// CProtocolAppDlg dialog

CProtocolAppDlg::CProtocolAppDlg(CWnd* pParent /*=nullptr*/) : CDialogEx(IDD_PROTOCOLAPP_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CProtocolAppDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);

	DDX_Text(pDX, IDC_GAIN_EDT, m_protocol.params.gain);
	DDX_Text(pDX, IDC_EXPOSURE_EDT, m_protocol.params.exposure);

	DDX_Text(pDX, IDC_SERVER_IP_EDT, m_protocol.params.cs_serverIp);
	DDX_Text(pDX, IDC_SERVER_PORT_EDT, m_protocol.params.cs_port);
	DDX_Text(pDX, IDC_FRAMERATE_EDT, m_protocol.params.cs_framerate);
	DDX_Text(pDX, IDC_PERIOD_EDT, m_protocol.params.cs_recordingPeriod);

	DDX_Text(pDX, IDC_TRIAL_NUMBER_EDT, m_protocol.params.trialNum);

	// camera list
	DDX_Control(pDX, IDC_CAMERAS_LST, m_cameraLstCtrl);
	// server
	DDX_Control(pDX, IDC_SERVER_STATUS_EDT, m_serverStatusCtrl);
	DDX_Control(pDX, IDC_SERVER_LOG_EDT, m_serverLogCtrl);
	DDX_Control(pDX, IDC_SERVER_PRESET_CMB, m_serverPresetCtrl);

	// buttons capture-based enabled or disabled
	DDX_Control(pDX, IDC_CAPTURE_BTN, m_captureBtn);
	DDX_Control(pDX, IDC_CAPTURE_SINGLE_FRAME_BTN, m_captureSingleFrameBtn);
	DDX_Control(pDX, IDC_CAPTURE_ONE_CAMERA_BTN, m_captureOneCameraBtn);
	DDX_Control(pDX, IDC_BREAK_BTN, m_breakBtn);
	DDX_Control(pDX, IDC_SET_REFERENCE_BTN, m_setReferenceBtn);
	DDX_Control(pDX, IDC_CHECK_USB3_BTN, m_checkUsb3Btn);

	// runtime edts
	DDX_Control(pDX, IDC_OUTPUT_FOLDER_EDT, m_outputFolderEdt);
	DDX_Control(pDX, IDC_TRIAL_NUMBER_EDT, m_currentTrialCtrl);

	// camera settings
	DDX_Control(pDX, IDC_GAIN_EDT, m_gainEdt);
	DDX_Control(pDX, IDC_EXPOSURE_EDT, m_exposureEdt);
	DDX_Control(pDX, IDC_FRAMERATE_EDT, m_framerateEdt);
	DDX_Control(pDX, IDC_PERIOD_EDT, m_periodEdt);

	// set the work path
	DDX_Text(pDX, IDC_OUTPUT_FOLDER_EDT, m_protocol.params.outputFolder);
}

/// <summary>
/// Overrides the Return button press (close the interface) to update data.
/// </summary>
void CProtocolAppDlg::OnOK()
{
	UpdateData(FromControlsToVariables);
}

BEGIN_MESSAGE_MAP(CProtocolAppDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_INIT_SYSTEM_BTN, OnInitSystemBtnClicked)
	ON_BN_CLICKED(IDC_RELEASE_SYSTEM_BTN, OnReleaseSystemBtnClicked)
	ON_BN_CLICKED(IDC_SELECT_ALL_BTN, OnSelectAllBtnClicked)
	ON_BN_CLICKED(IDC_DESELECT_BTN, OnDeselectBtnClicked)
	ON_BN_CLICKED(IDC_SET_REFERENCE_BTN, OnSetReferenceBtnClicked)
	ON_BN_CLICKED(IDC_CAPTURE_SINGLE_FRAME_BTN, OnCaptureSingleFrameBtnClicked)
	ON_BN_CLICKED(IDC_START_SERVER_BTN, OnStartServerBtnClicked)
	ON_BN_CLICKED(IDC_STOP_SERVER_BTN, OnStopServerBtnClicked)
	ON_BN_CLICKED(IDC_CAPTURE_BTN, OnCaptureBtnClicked)
	ON_CBN_CLOSEUP(IDC_SERVER_PRESET_CMB, OnServerPresetSelectionChanged)
	ON_BN_CLICKED(IDC_BREAK_BTN, OnBreakCaptureBtnClicked)
	ON_BN_CLICKED(IDC_CAPTURE_ONE_CAMERA_BTN, OnCaptureOneCameraBtnClicked)
	ON_BN_CLICKED(IDC_CHECK_USB3_BTN, OnCheckUsb3BtnClicked)
	ON_BN_CLICKED(IDC_POWERCYCLE_BTN, &CProtocolAppDlg::OnBnClickedPowercycleBtn)
END_MESSAGE_MAP()

// CProtocolAppDlg message handlers
// Set the initial status of the interface here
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

	// Connect editeable fields to server
	m_protocol.setServerGui(&m_serverStatusCtrl, &m_serverLogCtrl);

	// send GUI pointers to the protocol
	startWnds = new vector<CWnd*> {
		&m_captureBtn, &m_captureSingleFrameBtn, &m_captureOneCameraBtn, 
		&m_setReferenceBtn, &m_checkUsb3Btn
	};
	stopWnds = new vector<CWnd*> {
		&m_breakBtn
	};
	parameterWnds = new vector<CEdit*>{
		&m_currentTrialCtrl,
		&m_gainEdt, &m_exposureEdt, &m_framerateEdt, &m_periodEdt
	};

	m_protocol.setRecordingControls(startWnds, stopWnds, parameterWnds);

	// give protocol a reference to this window to trigger updates
	m_protocol.mainWindow = this;
	// and a reference to the camera list to update the reference from the server
	// a bit of a hack, but whatever
	m_protocol.cameraLstCtrl = &m_cameraLstCtrl;

	//////// Fill the server presets and set a default
	for (auto& preset : m_protocol.params.presets)
		m_serverPresetCtrl.AddString(preset.name.c_str());
	// corrected Bin Li's search
	bool presentIP;
	for (auto& preset : m_protocol.params.presets)
	{
		presentIP = MatchIP::matchIP(preset.ip);
		if (presentIP) { // the list is sorted
			m_serverPresetCtrl.SetCurSel(m_serverPresetCtrl.FindStringExact(0, preset.name.c_str()));
			break;
		}
	}
	if (!presentIP && !m_protocol.params.presets.empty())
		m_serverPresetCtrl.SetCurSel(m_serverPresetCtrl.FindStringExact(0, m_protocol.params.presets[0].name.c_str()));

	OnServerPresetSelectionChanged();

	//////// enable/disable fields
	enableSystemFields(false);
	enableServerCtrls(true);
	m_protocol.enableParameterButtons(true);
	m_protocol.enableStartRecordingButtons(false);
	m_protocol.enableStopRecordingButtons(false);

	TryAutoStart();
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}


void CProtocolAppDlg::TryAutoStart() {
	if (m_protocol.shouldAutoStart()) {
		OnInitSystemBtnClicked();
		OnStartServerBtnClicked();
	}
}



void CProtocolAppDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	UINT command = (nID & 0xFFF0);

	if (command == SC_CLOSE) {
		OnReleaseSystemBtnClicked();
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

/// <summary>
/// Updates protocol variables from GUI, asks Protocol to apply them to cameras
/// and sets working directory for export
/// </summary>
int CProtocolAppDlg::updateProtocolParameters()
{
	UpdateData(FromControlsToVariables);

	int setansw = m_protocol.setCameraParameters();
	if (setansw == -1) {
		AfxMessageBox("Could not set gain. Aborting.");
		return -1;
	}
	if (setansw == -2) {
		AfxMessageBox("Could not set exposure. Aborting.");
		return -2;
	}

	return 0;
}

//////////////// ENABLE and DISABLE parts of interface based on current state
void CProtocolAppDlg::enableProtocolCtrls(bool enable)
{
	GetDlgItem(IDC_LOAD_CONFIG_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SAVE_CONFIG_BTN)->EnableWindow(enable);
}

void CProtocolAppDlg::enableSystemFields(bool enable)
{
	GetDlgItem(IDC_INIT_SYSTEM_BTN)->EnableWindow(!enable);
	GetDlgItem(IDC_POWERCYCLE_BTN)->EnableWindow(!enable);

	GetDlgItem(IDC_RELEASE_SYSTEM_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SELECT_ALL_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_DESELECT_BTN)->EnableWindow(enable);
}

void CProtocolAppDlg::enableServerCtrls(bool enable)
{
	GetDlgItem(IDC_START_SERVER_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SERVER_PRESET_CMB)->EnableWindow(enable);

	GetDlgItem(IDC_STOP_SERVER_BTN)->EnableWindow(!enable);

	GetDlgItem(IDC_SERVER_IP_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_SERVER_PORT_EDT)->EnableWindow(enable);
}

void CProtocolAppDlg::OnInitSystemBtnClicked()
{
	int res = m_protocol.initCameras();

	if (res == -1) {
		// error
		AfxMessageBox("Error during cameras initialization!"
			" Press powercycle button, wait for 10 seconds, and try to init again."
			" If the error persists, physically powercycle them by unplugging and plugging back in.");
		return;
	}

	if (res == -2) {
		// error
		AfxMessageBox("No cameras detected!");
		return;
	}

	m_protocol.setReferenceCameraIndex(-1);
	m_protocol.setReferenceCameraText(-1);

	this->enableSystemFields(true);

	OnCheckUsb3BtnClicked();
}

void CProtocolAppDlg::OnReleaseSystemBtnClicked()
{
	m_protocol.releaseCameras();
	this->OnClearAllBtnClicked();
	this->enableSystemFields(false);
}

void CProtocolAppDlg::OnClearAllBtnClicked()
{
	int nCount = m_cameraLstCtrl.GetCount();
	for (int i = m_cameraLstCtrl.GetCount() - 1; i >= 0; i--)
	{
		m_cameraLstCtrl.DeleteString(i);
	}
}

void CProtocolAppDlg::OnDeselectBtnClicked()
{
	m_cameraLstCtrl.SelItemRange(FALSE, 0, m_cameraLstCtrl.GetCount() - 1);
}

void CProtocolAppDlg::OnSelectAllBtnClicked()
{
	if (m_cameraLstCtrl.GetCount() == 1)
		m_cameraLstCtrl.SetSel(0, true);
	else
		m_cameraLstCtrl.SelItemRange(TRUE, 0, m_cameraLstCtrl.GetCount() - 1);
}

void CProtocolAppDlg::OnSetReferenceBtnClicked()
{
	// find which one is selected
	int bufsize = m_cameraLstCtrl.GetCount();
	int* buf = new int[bufsize];
	int nSelected = m_cameraLstCtrl.GetSelItems(bufsize, buf);
	
	if (nSelected < 1) {
		AfxMessageBox("No cameras selected. Assumed reference camera connected to another program.");
		m_protocol.setReferenceCameraIndex(-1);
		m_protocol.setReferenceCameraText(-1);
		return;
	}
	if (nSelected > 1) {
		AfxMessageBox("Too many cameras selected.");
		return;
	}

	m_protocol.setReferenceCameraIndex(buf[0]);
	m_protocol.setReferenceCameraText(buf[0]);
}

void CProtocolAppDlg::OnCaptureSingleFrameBtnClicked()
{
	if (!updateProtocolParameters()) {
		m_protocol.launchCaptureSingleFrame();
	}
}

void CProtocolAppDlg::OnCaptureOneCameraBtnClicked()
{
	// find which camera is selected
	int bufsize = m_cameraLstCtrl.GetCount();
	int* buf = new int[bufsize];
	int nSelected = m_cameraLstCtrl.GetSelItems(bufsize, buf);

	if (nSelected < 1) {
		AfxMessageBox("No cameras selected. Not capturing.");
		return;
	}
	if (nSelected > 1) {
		AfxMessageBox("Too many cameras selected. Not capturing.");
		return;
	}

	// capture
	if (!updateProtocolParameters()) {
		m_protocol.launchCaptureSingleCamera(buf[0]);
	}
}

void CProtocolAppDlg::OnStartServerBtnClicked()
{
	UpdateData(FromControlsToVariables); // updates the ip and port

	m_protocol.startServer();

	enableServerCtrls(false);
}

void CProtocolAppDlg::OnStopServerBtnClicked()
{
	m_protocol.stopServer();

	enableServerCtrls(true);
}

void CProtocolAppDlg::OnCaptureBtnClicked()
{
	if (!updateProtocolParameters()) {
		m_protocol.launchTrial();
	}
}

void CProtocolAppDlg::OnServerPresetSelectionChanged()
{
	UpdateData(FromControlsToVariables);

	CString selectedText;
	m_serverPresetCtrl.GetLBText(m_serverPresetCtrl.GetCurSel(), selectedText);

	bool found = false;
	for (auto& preset : m_protocol.params.presets) {
		if (selectedText == preset.name.c_str()) {
			found = true;
			m_protocol.params.outputFolder = preset.outputFolder.c_str();
			m_protocol.params.cs_serverIp = preset.ip.c_str();
			break;
		}
	}

	if (!found)
		AfxMessageBox(_T("Unimplemented preset was selected."));

	UpdateData(FromVariablesToControls);
}

void CProtocolAppDlg::OnBreakCaptureBtnClicked()
{
	m_protocol.breakTrial();
}

void CProtocolAppDlg::OnCheckUsb3BtnClicked()
{
	vector<int> res = m_protocol.checkUsb3();
	if (res.size() > 0) {
		if (res[0] == -1) {
			AfxMessageBox(_T("Cameras not initialized."));
		}
		else {
			string buf = "Cameras with serials: ";
			vector<string> camera_names = m_protocol.getCameraNames();
			for (int e : res) {
				buf += camera_names[e] + " ";
			}
			buf += "are not connected as USB3, framerate is limited. Release the system, unplug them, plug back in and check again.";
			AfxMessageBox(buf.c_str());
		}
	}
	/*
	else {
		AfxMessageBox(_T("All cameras initialized as USB3."));
	}*/
}


void CProtocolAppDlg::OnBnClickedPowercycleBtn()
{
	GetDlgItem(IDC_POWERCYCLE_BTN)->EnableWindow(false);

	m_protocol.powercycleCameras();
	Sleep(1000);

	GetDlgItem(IDC_POWERCYCLE_BTN)->EnableWindow(true);
}
