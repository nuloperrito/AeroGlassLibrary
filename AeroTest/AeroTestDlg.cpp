// AeroTestDlg.cpp : implementation file
//

#include "stdafx.h"
#include "AeroTest.h"
#include "AeroTestDlg.h"
#include <aerosubc.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CAeroTestDlg dialog

CAeroTestDlg::CAeroTestDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CAeroTestDlg::IDD, pParent), m_pStream(NULL)
{
	//{{AFX_DATA_INIT(CAeroTestDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	// Prepare the PRNG Engine
	std::random_device rd;
	gen = std::mt19937(rd());

	m_nCurSel = -1;
	m_pPages[0] = &m_Page1;
	m_pPages[1] = &m_Page2;
	m_pPages[2] = &m_Page3;
}

void CAeroTestDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAeroTestDlg)
	// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
	DDX_Control(pDX, IDC_MYCHECK, m_myCheck);
	DDX_Control(pDX, IDC_MYCOMBO, m_myCombo);
	DDX_Control(pDX, IDC_MYEDIT, m_myEdit);
	DDX_Control(pDX, IDC_MYHOTKEY, m_myHotkey);
	DDX_Control(pDX, IDC_MYLIST, m_myList);
	DDX_Control(pDX, IDC_MYPROGRESS, m_myProgress);
	DDX_Control(pDX, IDC_MYSLIDER, m_mySlider);
	DDX_Control(pDX, IDC_MYTAB, m_myTab);
	DDX_Control(pDX, IDC_SCROLLBAR_HOR, m_scrollHor);
	DDX_Control(pDX, IDC_SCROLLBAR_VERT, m_scrollVert);
	DDX_Control(pDX, IDC_MYDATEPICKER, m_myDatePicker);
	DDX_Control(pDX, IDC_MYPIC, m_myPic);
	DDX_Control(pDX, IDC_MYTEXTLIST, m_myTextList);
	DDX_Control(pDX, IDC_MYTREE, m_myTree);
	DDX_Control(pDX, IDC_MYEDITBROWSER, m_myEditBrowser);
}

BEGIN_MESSAGE_MAP(CAeroTestDlg, CDialog)
	//{{AFX_MSG_MAP(CAeroTestDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_WM_DROPFILES()
	ON_NOTIFY(TCN_SELCHANGE, IDC_MYTAB, &CAeroTestDlg::OnTcnSelchangeTabctrl) // Bind tab switching events
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL IsVistaOrLater()
{
	OSVERSIONINFOEXW osvi = { sizeof(osvi), 0, 0, 0, 0, {0}, 0, 0 };
	DWORDLONG const dwlConditionMask = VerSetConditionMask(
		VerSetConditionMask(
			VerSetConditionMask(
				0, VER_MAJORVERSION, VER_GREATER_EQUAL),
			VER_MINORVERSION, VER_GREATER_EQUAL),
		VER_SERVICEPACKMAJOR, VER_GREATER_EQUAL);

	osvi.dwMajorVersion = 6;
	osvi.dwMinorVersion = 0;
	osvi.wServicePackMajor = 0;

	return VerifyVersionInfoW(&osvi, VER_MAJORVERSION | VER_MINORVERSION | VER_SERVICEPACKMAJOR, dwlConditionMask);
}

void CAeroTestDlg::FillListCtrl()
{
	// Start with a copy of the available shell icon IDs.
	std::vector<SHSTOCKICONID> shuffledIconIDs = g_shellIconIDs;

	// Shuffle the entire list to guarantee unique icons for the selection.
	std::shuffle(shuffledIconIDs.begin(), shuffledIconIDs.end(), gen);

	// The number of items to display
	const int numItems = 8;

	// Initialize List Control
	m_myList.ModifyStyle(LVS_TYPEMASK, LVS_ICON);

	// Create the image list (32x32 pixels, suitable for SHGetStockIconInfo's SHGSI_LARGEICON flag)
	m_imageList.Create(32, 32, ILC_COLOR32 | ILC_MASK, 0, numItems);

	// Add Items to CListCtrl with Unique Shell Icons
	CString strItemText[] = { _T("Amarillo"),
	_T("Rojo"),
	_T("Verde"),
	_T("Fucsia"),
	_T("Azul"),
	_T("Naranja"),
	_T("Morado"),
	_T("Cian")
	};
	int nIconIndex = 0;

	// Structure to receive the icon information
	SHSTOCKICONINFO sii = { 0 };
	sii.cbSize = sizeof(sii);

	for (int i = 0; i < numItems; ++i)
	{
		// Select the next unique ID from the shuffled list
		SHSTOCKICONID selectedIconID = shuffledIconIDs[i];

		// Call SHGetStockIconInfo to retrieve the HICON handle
		// We request the large icon (32x32) using SHGSI_LARGEICON
		HRESULT hr = SHGetStockIconInfo(
			selectedIconID,
			SHGSI_ICON | SHGSI_LARGEICON, // Flags: Get the icon handle and use the large size
			&sii
		);

		if (SUCCEEDED(hr) && sii.hIcon)
		{
			// Add the retrieved HICON to the CImageList
			nIconIndex = m_imageList.Add(sii.hIcon);

			// Insert the item into the List Control
			m_myList.InsertItem(i, strItemText[i], nIconIndex);

			// Destroy the icon handle returned by SHGetStockIconInfo (required)
			::DestroyIcon(sii.hIcon);
		}
		else
		{
			// Fallback if the function fails (e.g., running on a very old OS)
			m_myList.InsertItem(i, strItemText[i], -1);
		}
	}

	// Attach and Arrange
	m_myList.SetImageList(&m_imageList, LVSIL_NORMAL);
	m_myList.Arrange(LVA_DEFAULT);
	SetWindowTheme(m_myList.m_hWnd, L"Explorer", NULL);
}

void CAeroTestDlg::FillListTree()
{
	std::uniform_int_distribution<int> d(0, 49);

	// Disable drawing to speed up the insertion of multiple elements
	m_myTextList.SetRedraw(FALSE);
	for (int i = 0; i < 50; i++) {
		CString strItem;
		strItem.Format(_T("Item %d"), i + 1);
		m_myTextList.AddString(strItem);
	}
	// Reactivate the drawing and repaint the control
	m_myTextList.SetRedraw(TRUE);
	m_myTextList.Invalidate();
	m_myTextList.UpdateWindow();
	m_myTextList.SetCurSel(d(gen));

	// TVS_HASBUTTONS: Displays the [+] and [-] expansion buttons.
	// TVS_HASLINES: Draws lines linking the items at the same level.
	// TVS_LINESATROOT: Draws lines connecting items at the root level.
	m_myTree.ModifyStyle(0, TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT);
	m_myTree.SetRedraw(FALSE);
	// Add the node root
	HTREEITEM hRoot = m_myTree.InsertItem(_T("Main Root"), 0, 0);

	// Add many nodes to force the scroll bar
	for (int i = 0; i < 5; ++i)
	{
		CString strParent;
		strParent.Format(_T("Padre del Nivel Superior %d"), i + 1);
		HTREEITEM hParent = m_myTree.InsertItem(strParent, 1, 1, hRoot);

		for (int j = 0; j < 10; ++j)
		{
			CString strChild;
			strChild.Format(_T("Hijo %d del Padre %d"), j + 1, i + 1);
			// We insert the children, using the TVI_LAST macro for efficiency
			m_myTree.InsertItem(strChild, 2, 2, hParent, TVI_LAST);
		}
		// Expand the main nodes so that all children are visible, 
		// which ensures that the vertical scroll bar appears.
		m_myTree.Expand(hParent, TVE_EXPAND);
	}

	SetWindowTheme(m_myTree.m_hWnd, L"Explorer", NULL);
	m_myTree.SetRedraw(TRUE);
	m_myTree.Invalidate();
	m_myTree.UpdateWindow();
}

BOOL LoadResourceToIStream(UINT nID, LPCTSTR lpType, IStream** ppStream)
{
	HRSRC hRes = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(nID), lpType);
	if (hRes == NULL) return FALSE;

	HGLOBAL hGlobal = LoadResource(AfxGetResourceHandle(), hRes);
	if (hGlobal == NULL) return FALSE;

	LPVOID lpResourceData = LockResource(hGlobal);
	DWORD dwSize = SizeofResource(AfxGetResourceHandle(), hRes);

	HGLOBAL hGMem = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, dwSize + 1);
	if (hGMem == NULL) return FALSE;

	LPVOID lpGMem = GlobalLock(hGMem);
	if (lpGMem == NULL) return FALSE;

	memcpy(lpGMem, lpResourceData, dwSize);
	GlobalUnlock(hGMem);

	if (CreateStreamOnHGlobal(hGMem, TRUE, ppStream) != S_OK)
	{
		GlobalFree(hGMem);
		return FALSE;
	}

	return TRUE;
}

void CAeroTestDlg::ShowJpegImage()
{
	if (LoadResourceToIStream(IDR_JPG_MYIMAGE, RT_RCDATA, &m_pStream))
	{
		m_pBitmap = Gdiplus::Bitmap::FromStream(m_pStream);

		if (m_pBitmap->GetLastStatus() != Gdiplus::Ok)
		{
			delete m_pBitmap;
			m_pBitmap = NULL;

			m_pStream->Release();
			m_pStream = NULL;
		}
	}
	else
	{
		m_pBitmap = NULL;
		if (m_pStream) { m_pStream->Release(); m_pStream = NULL; }
	}

	if (m_pBitmap)
	{
		m_myPic.SetBitmap(m_pBitmap);
	}
}

void CAeroTestDlg::FillTabs()
{
	// Insert Tabs
	m_myTab.InsertItem(0, _T("Setting Page 1"));
	m_myTab.InsertItem(1, _T("Log Page 2"));
	m_myTab.InsertItem(2, _T("About Page 3"));

	// To create three child dialog boxes, we must specify the main dialog box (this) 
	// as the parent window, and its style must be WS_CHILD | WS_VISIBLE
	m_Page1.Create(IDD_PAGE1_DIALOG, &m_myTab);
	m_Page2.Create(IDD_PAGE2_DIALOG, &m_myTab);
	m_Page3.Create(IDD_PAGE3_DIALOG, &m_myTab);

	// Calculate the rectangle of the tab's customer area
	CRect rectClient;
	m_myTab.GetClientRect(&rectClient);

	// Retrieve the drawing area inside the tab (excluding the tab title)
	m_myTab.AdjustRect(FALSE, &rectClient);

	// Adjust the size and position of the child dialog boxes to fill the tab's client area
	for (int i = 0; i < 3; i++)
	{
		m_pPages[i]->MoveWindow(&rectClient);
	}

	m_myTab.SetCurSel(0);
	OnTcnSelchangeTabctrl(nullptr, nullptr);
}

void CAeroTestDlg::OnTcnSelchangeTabctrl(NMHDR* pNMHDR, LRESULT* pResult)
{
	int nNewSel = m_myTab.GetCurSel();

	// If the currently selected page is valid
	if (m_nCurSel != -1)
	{
		// Hide the previous page
		m_pPages[m_nCurSel]->ShowWindow(SW_HIDE);
	}

	// Show a new page
	if (nNewSel >= 0 && nNewSel < 3)
	{
		m_pPages[nNewSel]->ShowWindow(SW_SHOW);
		m_nCurSel = nNewSel; // Update the currently selected index
	}
	else
	{
		m_nCurSel = -1;
	}

	// If it comes from an event notification
	if (pNMHDR != nullptr)
		*pResult = 0;
}

/////////////////////////////////////////////////////////////////////////////
// CAeroTestDlg message handlers

BOOL CAeroTestDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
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
	
	DragAcceptFiles(TRUE);

	m_myCheck.SetCheck(1);

	m_myCombo.AddString(_T("Perro"));
	m_myCombo.AddString(_T("Gato"));
	m_myCombo.AddString(_T("Papagayo"));
	m_myCombo.AddString(_T("Serpiente"));
	m_myCombo.SetCurSel(3);

	FillListCtrl();
	FillListTree();

	ShowJpegImage();

	m_myProgress.SetRange(0, 100);
	m_myProgress.SetPos(0);
	StartCycle();

	FillTabs();

	m_myEditBrowser.EnableFileBrowseButton(_T("exe"), _T("Executable Files|*.exe|All Files|*.*||"));

	// Apply global window aero glass
	if (IsVistaOrLater())
		AeroAutoSubclass(m_hWnd, ASC_SUBCLASS_ALL_CONTROLS, 0L);

	return TRUE;  // return TRUE unless you set the focus to a control
}

void CAeroTestDlg::StartCycle()
{
	const int MARQUEE_INTERVAL_MS = 30;
	// Turn on Marquee
	m_myProgress.ModifyStyle(0, PBS_MARQUEE);
	m_myProgress.SetMarquee(TRUE, MARQUEE_INTERVAL_MS);
	m_currentState = STATE_MARQUEE;

	// Get Progress actual client width in pixels
	CRect rc;
	m_myProgress.GetClientRect(&rc);
	int clientWidthPx = rc.Width();

	// Get current DPI (Win7+ compatible)
	UINT dpi = 96;
	HDC hdc = ::GetDC(m_myProgress.GetSafeHwnd());
	if (hdc)
	{
		dpi = GetDeviceCaps(hdc, LOGPIXELSX);
		::ReleaseDC(m_myProgress.GetSafeHwnd(), hdc);
	}

	// DPI correctly estimates Block width
	const int LOGICAL_BLOCK_WIDTH_96DPI = 100;   // Visual standard value
	int estimatedBlockWidthPx = MulDiv(LOGICAL_BLOCK_WIDTH_96DPI, dpi, 96);

	// DPI correctly estimates pixels moved per step
	const int LOGICAL_STEP_PX_96DPI = 5;
	int estimatedStepPx = MulDiv(LOGICAL_STEP_PX_96DPI, dpi, 96);

	if (estimatedStepPx <= 0)
		estimatedStepPx = 1;

	// Calculate approximately how many steps are needed to scan the entire progress control
	int approxSteps =
		(clientWidthPx + estimatedBlockWidthPx + estimatedStepPx - 1) / estimatedStepPx;

	// Get the "one complete visual period" from interval × steps
	int approxPeriodMs = approxSteps * MARQUEE_INTERVAL_MS;

	// Floor value to prevent issues with extremely small controls
	if (approxPeriodMs < 300)
		approxPeriodMs = 300;

	// Use the "calculated value" to set the timer's period
	SetTimer(STATE_MARQUEE, approxPeriodMs, NULL);

	m_nMarqueeCycles = 0;
}


// Start progress bar advancing (0% -> 100%)
void CAeroTestDlg::StartAdvance()
{
	m_currentState = STATE_ADVANCE;
	// Remove PBS_MARQUEE, restore to normal progress bar mode, so SetPos is effective
	m_myProgress.ModifyStyle(PBS_MARQUEE, 0);
	m_myProgress.SetPos(0); // Set to 0%
	// Set timer, advance 1% every 15ms
	SetTimer(STATE_ADVANCE, 15, NULL);
}

// Start progress bar retreating (100% -> 0%)
void CAeroTestDlg::StartRetreat()
{
	m_currentState = STATE_RETREAT;
	m_myProgress.ModifyStyle(PBS_MARQUEE, 0);
	m_myProgress.SetPos(100); // Set to 100%
	// Set timer, retreat 1% every 15ms
	SetTimer(STATE_RETREAT, 15, NULL);
}

// Core: WM_TIMER message handler function
void CAeroTestDlg::OnTimer(UINT_PTR nIDEvent)
{
	switch (nIDEvent)
	{
	case STATE_MARQUEE:
		// Marquee timer triggered
		KillTimer(STATE_MARQUEE); // Turn off marquee timer
		m_myProgress.SetMarquee(FALSE, 0); // Turn off marquee animation

		// Enter advance stage
		StartAdvance();
		break;

	case STATE_ADVANCE:
	{
		int nPos = m_myProgress.GetPos();
		nPos += 1; // Advance 1%
		m_myProgress.SetPos(nPos);

		if (nPos >= 100)
		{
			// Advance complete (reached 100%)
			KillTimer(STATE_ADVANCE); // Turn off advance timer
			// Enter retreat stage
			StartRetreat();
		}
		break;
	}

	case STATE_RETREAT:
	{
		int nPos = m_myProgress.GetPos();
		nPos -= 1; // Retreat 1%
		m_myProgress.SetPos(nPos);

		if (nPos <= 0)
		{
			KillTimer(STATE_RETREAT); // Turn off retreat timer
			// Enter next cycle
			StartCycle();
		}
		break;
	}

	default:
		CDialogEx::OnTimer(nIDEvent);
		break;
	}
}

void CAeroTestDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CAeroTestDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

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
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CAeroTestDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CAeroTestDlg::OnDropFiles(HDROP hDropInfo)
{
	// This function is called when one or more files are dropped onto the dialog.

	// The maximum path length for a file (including null terminator)
	const int MAX_PATH_LEN = MAX_PATH;
	TCHAR szFilePath[MAX_PATH_LEN] = { 0 };

	// **1. Get the number of dropped files**
	// N.B.: The prompt specifies handling a *single* file.
	int nFiles = DragQueryFile(hDropInfo, 0xFFFFFFFF, NULL, 0);

	if (nFiles > 0)
	{
		// **2. Get the path of the first file (index 0)**
		// This function retrieves the filename of the dropped file.
		// It returns the count of characters copied.
		UINT nCopied = DragQueryFile(hDropInfo, 0, szFilePath, MAX_PATH_LEN);

		if (nCopied > 0)
		{
			// **3. Convert the path to CString and update the CMFCBrowseEdit control**
			CString strFilePath(szFilePath);

			// Set the path in the CMFCBrowseEdit control
			m_myEditBrowser.SetWindowText(strFilePath);

			// Optional: Show a message if multiple files were dropped but only one was processed.
			if (nFiles > 1)
			{
				CString strWarning;
				strWarning.Format(_T("Only the first file was processed:\n%s"), strFilePath);
				AfxMessageBox(strWarning, MB_ICONINFORMATION);
			}
		}
	}

	// **4. Release the memory**
	// It is essential to call DragFinish to free the memory allocated by the system.
	DragFinish(hDropInfo);

	CDialogEx::OnDropFiles(hDropInfo);
}

void CAeroTestDlg::OnDestroy()
{
	CDialogEx::OnDestroy();

	if (m_pBitmap)
	{
		delete m_pBitmap;
		m_pBitmap = NULL;
	}
	
	if (m_pStream)
	{
		m_pStream->Release();
		m_pStream = NULL;
	}
}
