// ProtocolAppDlg.cpp : implementation file
//

#include "ProtocolAppDlg.h"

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

	DDX_Control(pDX, IDC_CAMERAS_LST, m_cameraLstCtrl);
	DDX_Control(pDX, IDC_SERVER_STATUS_EDT, m_serverStatusCtrl);
	DDX_Control(pDX, IDC_SERVER_LOG_EDT, m_serverLogCtrl);
	DDX_Control(pDX, IDC_SERVER_PRESET_CMB, m_serverPresetCtrl);
	DDX_Control(pDX, IDC_TRIAL_NUMBER_EDT, m_currentTrialCtrl);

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
	ON_BN_CLICKED(IDC_LOAD_CONFIG_BTN, OnLoadProtBtnClicked)
	ON_BN_CLICKED(IDC_SAVE_CONFIG_BTN, OnSaveProtBtnClicked)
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

	//////// enable/disable fields
	enableFiledsCameraInitialized(false);
	enableServerCtrls(true); 
	enableCapturingCtrls(false);
	GetDlgItem(IDC_BREAK_BTN)->EnableWindow(false);

	// Fill the presets and set a default
	for (size_t i = 0; i < m_protocol.params.cs_presets.size(); i++)
		m_serverPresetCtrl.AddString(m_protocol.params.cs_presets[i]);
	m_serverPresetCtrl.SetCurSel(m_serverPresetCtrl.FindStringExact(0, _T("PC1 (local)")));
	OnServerPresetSelectionChanged();

	// Cameras are not capturing
	bCamerasCapturing.store(false);
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CProtocolAppDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	UINT command = (nID & 0xFFF0);

	if (command == SC_CLOSE) {
		//OnStopProtocolBtnClicked();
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

	m_protocol.setWorkingDirectory();

	return 0;
}

/// <summary>
/// Runs in a thread monitoring the updates of variables by the server.
/// Opened and closed together with the server.
/// </summary>
/// <param name="csu">Holds atomic variables updated by the server</param>
void CProtocolAppDlg::cameraServerMonitor(CameraServerUpdates* csu)
{
	while (!this->stopCsm.load())
	{
		if (csu->framerateUpdate.load()) {
			UpdateData(FromControlsToVariables);
			m_protocol.params.cs_framerate = csu->framerate.load();
			csu->framerateUpdate.store(false);
			UpdateData(FromVariablesToControls);
		}

		if (csu->recordingPeriodUpdate.load()) {
			UpdateData(FromControlsToVariables);
			m_protocol.params.cs_recordingPeriod = csu->recordingPeriod.load();
			csu->recordingPeriodUpdate.store(false);
			UpdateData(FromVariablesToControls);
		}

		if (csu->referenceCameraUpdate.load()) {
			m_protocol.setReferenceCamera(csu->referenceCamera.load());
			this->setReferenceCameraText(m_protocol.getReferenceCameraIndex());
			csu->referenceCameraUpdate.store(false);
		}

		if (csu->outputDirectoryUpdate.load()) {
			UpdateData(FromControlsToVariables);
			// NOT IMPLEMENTED
			//m_protocol.setWorkingDirectory(std::string(csu->outputDirectory.load()));
			csu->outputDirectoryUpdate.store(false);
			UpdateData(FromVariablesToControls);
		}

		if (csu->gainUpdate.load()) {
			UpdateData(FromControlsToVariables);
			if (csu->gainType.load() == 1)
				m_protocol.params.gain = "auto";
			else {
				CString buf;
				buf.Format("%f", csu->gain.load());
				m_protocol.params.gain = buf;
			}
			csu->gainUpdate.store(false);
			UpdateData(FromVariablesToControls);
		}

		if (csu->exposureUpdate.load()) {
			UpdateData(FromControlsToVariables);
			if (csu->exposureType.load() == 1)
				m_protocol.params.exposure = "auto";
			else {
				CString buf;
				buf.Format("%f", csu->exposure.load());
				m_protocol.params.exposure = buf;
			}
			csu->exposureUpdate.store(false);
			UpdateData(FromVariablesToControls);
		}

		if (csu->prepareRecording.load()) {
			csu->prepareRecording.store(false);
			// TODO Init system if not initialized?
		}

		if (csu->startRecording.load()) {
			csu->startRecording.store(false);
			// get the sent trial number and set it here
			setCurrentTrial(csu->trialNumber.load());
			if (!bCamerasCapturing.load() && m_protocol.isCamerasInit())
				OnCaptureBtnClicked();
		}

		if (csu->captureSingleImage.load()) {
			csu->captureSingleImage.store(false);
			if (!bCamerasCapturing.load() && m_protocol.isCamerasInit())
				OnCaptureSingleFrameBtnClicked();
		}

		if (csu->breakRecording.load()) {
			csu->breakRecording.store(false);
			OnBreakCaptureBtnClicked();
		}

	}
}

bool CProtocolAppDlg::isCameraServerRunning()
{
	return !cameraServerMonitorThread || !cameraServerThread;
}

void CProtocolAppDlg::cameraCaptureSingleImage()
{
	// DISABLE all capturing buttons and enable break
	enableCapturingCtrls(false);

	if (!updateProtocolParameters()) {  // no errors during update
		// call the capture
		m_protocol.captureSingleFrame();
	}

	enableCapturingCtrls(true);
}

/// <summary>
/// Runs in a thread, controls a trial, enables-disables several buttons.
/// </summary>
void CProtocolAppDlg::cameraCaptureInParallel()
{
	// DISABLE all capturing buttons and enable break
	enableCapturingCtrls(false);

	if (!updateProtocolParameters()) {  // no errors during update
		m_protocol.runTrial();
	}

	enableCapturingCtrls(true);
}

void CProtocolAppDlg::cameraCaptureOneCamera(int camnum)
{
	// DISABLE all capturing buttons and enable break
	enableCapturingCtrls(false);

	if (!updateProtocolParameters()) {  // no errors during update
		m_protocol.captureSingleCamera(camnum);
	}

	enableCapturingCtrls(true);
}

void CProtocolAppDlg::setCurrentTrial(int currentTrial)
{
	// set on GUI
	CStringA nTrialsConverted;
	nTrialsConverted.Format(_T("%03d"), currentTrial);
	m_currentTrialCtrl.SetWindowText(nTrialsConverted);

	// send to cameras
	m_protocol.setCurrentTrial(currentTrial);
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

	GetDlgItem(IDC_RELEASE_SYSTEM_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SET_REFERENCE_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SELECT_ALL_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_DESELECT_BTN)->EnableWindow(enable);
}

void CProtocolAppDlg::enableFiledsCameraInitialized(bool init)
{
	enableSystemFields(init);
	enableCapturingCtrls(init);
}

void CProtocolAppDlg::enableServerCtrls(bool enable)
{
	GetDlgItem(IDC_START_SERVER_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_SERVER_PRESET_CMB)->EnableWindow(enable);

	GetDlgItem(IDC_STOP_SERVER_BTN)->EnableWindow(!enable);

	GetDlgItem(IDC_SERVER_IP_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_SERVER_PORT_EDT)->EnableWindow(enable);
}

void CProtocolAppDlg::enableCapturingCtrls(bool enable)
{
	bCamerasCapturing.store(!enable);

	// all capturing buttons
	GetDlgItem(IDC_CAPTURE_SINGLE_FRAME_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_CAPTURE_ONE_CAMERA_BTN)->EnableWindow(enable);
	GetDlgItem(IDC_CAPTURE_BTN)->EnableWindow(enable);

	// changing parameters
	GetDlgItem(IDC_OUTPUT_FOLDER_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_GAIN_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_EXPOSURE_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_FRAMERATE_EDT)->EnableWindow(enable);
	GetDlgItem(IDC_PERIOD_EDT)->EnableWindow(enable);

	// break button
	GetDlgItem(IDC_BREAK_BTN)->EnableWindow(!enable);
}

void CProtocolAppDlg::OnSaveProtBtnClicked()
{
	AfxMessageBox("Not implemented.");
	return;

	UpdateData(FromControlsToVariables); // updates the frequency of interest
	const TCHAR szFilter[] = _T("Protocol Files (*.pro)|*.pro||");
	CFileDialog dlg(FALSE, _T("Saving a Protocol Config File"), NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter, this);
	if (dlg.DoModal() == IDOK)
	{
		CString sFilePath = dlg.GetPathName();
		std::ofstream os(sFilePath);
		//os << m_protocol.params.maxWaitTime << " ";
		//os << m_protocol.params.framerate << " ";
		//os << m_protocol.params.gain << " ";
		//os << m_protocol.params.exposure << endl;
	}
}

void CProtocolAppDlg::OnLoadProtBtnClicked()
{
	AfxMessageBox("Not implemented.");
	return;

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
		//m_protocol.params.maxWaitTime = (long)params[0];
		//m_protocol.params.framerate = (double)params[1];
		//m_protocol.params.gain = (double)params[2];
		//m_protocol.params.exposure = (double)params[3];
		UpdateData(FromVariablesToControls);
	}
}

void CProtocolAppDlg::OnInitSystemBtnClicked()
{
	if (m_protocol.initCameras()) {
		// error
		AfxMessageBox("No cameras detected!");
		return;
	}

	m_protocol.setReferenceCameraIndex(-1);
	this->setReferenceCameraText(-1);

	this->enableFiledsCameraInitialized(true);
}

void CProtocolAppDlg::OnReleaseSystemBtnClicked()
{
	m_protocol.releaseCameras();
	this->OnClearAllBtnClicked();
	this->enableFiledsCameraInitialized(false);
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
	int bufsize = m_cameraLstCtrl.GetCount();
	int* buf = new int[bufsize];
	int nSelected = m_cameraLstCtrl.GetSelItems(bufsize, buf);
	
	if (nSelected < 1) {
		AfxMessageBox("No cameras selected. Assumed reference camera connected to another program.");
		m_protocol.setReferenceCameraIndex(-1);
		setReferenceCameraText(-1);
		return;
	}
	if (nSelected > 1) {
		AfxMessageBox("Too many cameras selected.");
		return;
	}

	m_protocol.setReferenceCameraIndex(buf[0]);

	setReferenceCameraText(buf[0]);
}

void CProtocolAppDlg::OnCaptureSingleFrameBtnClicked()
{
	cameraCaptureThread = new thread(&CProtocolAppDlg::cameraCaptureSingleImage, this);
}

void CProtocolAppDlg::OnCaptureOneCameraBtnClicked()
{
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

	cameraCaptureThread = new thread(&CProtocolAppDlg::cameraCaptureOneCamera, this, buf[0]);
}

void CProtocolAppDlg::OnStartServerBtnClicked()
{
	UpdateData(FromControlsToVariables); // updates the ip and port

	m_cameraServer.ip = m_protocol.params.cs_serverIp;
	m_cameraServer.port = m_protocol.params.cs_port;
	m_cameraServer.serverStatusGuiEdt = &m_serverStatusCtrl;
	m_cameraServer.serverLogGuiEdt = &m_serverLogCtrl;

	this->stopCsm.store(false);
	
	cameraServerMonitorThread = new thread(&CProtocolAppDlg::cameraServerMonitor, this, &m_cameraServer.csu);

	cameraServerThread = new thread(&CameraServer::run, &m_cameraServer);

	enableServerCtrls(false);
}

void CProtocolAppDlg::OnStopServerBtnClicked()
{
	if (cameraServerThread) {
		m_cameraServer.stop();
		cameraServerThread->join();
		delete cameraServerThread; cameraServerThread = nullptr;
	}

	if (cameraServerMonitorThread) {
		stopCsm.store(true);
		cameraServerMonitorThread->join();
		delete cameraServerMonitorThread; cameraServerMonitorThread = nullptr;
	}

	enableServerCtrls(true);
}

void CProtocolAppDlg::OnCaptureBtnClicked()
{
	cameraCaptureThread = new thread(&CProtocolAppDlg::cameraCaptureInParallel, this);
}

void CProtocolAppDlg::OnServerPresetSelectionChanged()
{
	UpdateData(FromControlsToVariables);

	CString selectedText;
	m_serverPresetCtrl.GetLBText(m_serverPresetCtrl.GetCurSel(), selectedText);

	if (selectedText == _T("PC1 (local)")) {
		m_protocol.setWorkingDirectory(std::string("D:/camera_data/"));
		m_protocol.params.cs_serverIp = "localhost";
		m_protocol.params.cs_port = 63874;
	}
	else if (selectedText == _T("PC2")) {
		m_protocol.setWorkingDirectory(std::string("D:/camera_data/"));
		m_protocol.params.cs_serverIp = "205.208.87.188";
		m_protocol.params.cs_port = 63874;
	}
	else if (selectedText == _T("PC3")) {
		m_protocol.setWorkingDirectory(std::string("D:/camera_data/"));
		m_protocol.params.cs_serverIp = "205.208.63.128";
		m_protocol.params.cs_port = 63874;
	}
	else if (selectedText == _T("Anton")) {
		m_protocol.setWorkingDirectory(std::string("E:/camera_data/"));
		m_protocol.params.cs_serverIp = "localhost";
		m_protocol.params.cs_port = 63874;
		if (m_protocol.isCamerasInit() && m_protocol.getCameraNames().size() < 2) {
			m_protocol.setReferenceCameraIndex(0);
			this->setReferenceCameraText(0);
		}
		m_protocol.params.cs_framerate = 20;
		m_protocol.params.cs_recordingPeriod = 5;
	}
	else {
		AfxMessageBox(_T("Unimplemented preset was selected."));
	}

	UpdateData(FromVariablesToControls);
}

void CProtocolAppDlg::OnBreakCaptureBtnClicked()
{
	m_protocol.breakTrial();
}

void CProtocolAppDlg::fillCameraList(std::vector<std::string> cameraNames)
{
	m_cameraLstCtrl.ResetContent();
	for (int i = 0; i < cameraNames.size(); i++)
	{
		m_cameraLstCtrl.AddString(cameraNames[i].c_str());
	}
}

void CProtocolAppDlg::setReferenceCameraText(int ind)
{
	vector<string> cameraNames = m_protocol.getCameraNames();
	if (ind >= 0)
		cameraNames[ind] += " <-- ref";
	fillCameraList(cameraNames);
}
