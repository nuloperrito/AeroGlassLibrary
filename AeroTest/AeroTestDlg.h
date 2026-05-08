// AeroTestDlg.h : header file
//

#pragma once

#include <vector>
#include <algorithm>
#include <random>
#include <ShlObj.h>
#include "MyPictureStatic.h"
#include "DialogPage.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

enum ProgressState {
	STATE_MARQUEE = 1,
	STATE_ADVANCE,
	STATE_RETREAT
};

const std::vector<SHSTOCKICONID> g_shellIconIDs = {
	SIID_DOCNOASSOC, SIID_DOCASSOC, SIID_APPLICATION, SIID_FOLDER, SIID_FOLDEROPEN,
	SIID_DRIVE525, SIID_DRIVE35, SIID_DRIVEREMOVE, SIID_DRIVEFIXED, SIID_DRIVENET,
	SIID_DRIVENETDISABLED, SIID_DRIVECD, SIID_DRIVERAM, SIID_WORLD, SIID_SERVER,
	SIID_PRINTER, SIID_MYNETWORK, SIID_FIND, SIID_HELP, SIID_SHARE, SIID_LINK,
	SIID_SLOWFILE, SIID_RECYCLER, SIID_RECYCLERFULL, SIID_MEDIACDAUDIO, SIID_LOCK,
	SIID_AUTOLIST, SIID_PRINTERNET, SIID_SERVERSHARE, SIID_PRINTERFAX, SIID_PRINTERFAXNET,
	SIID_PRINTERFILE, SIID_STACK, SIID_MEDIASVCD, SIID_STUFFEDFOLDER, SIID_DRIVEUNKNOWN,
	SIID_DRIVEDVD, SIID_MEDIADVD, SIID_MEDIADVDRAM, SIID_MEDIADVDRW, SIID_MEDIADVDR,
	SIID_MEDIADVDROM, SIID_MEDIACDAUDIOPLUS, SIID_MEDIACDRW, SIID_MEDIACDR, SIID_MEDIACDBURN,
	SIID_MEDIABLANKCD, SIID_MEDIACDROM, SIID_AUDIOFILES, SIID_IMAGEFILES, SIID_VIDEOFILES,
	SIID_MIXEDFILES, SIID_FOLDERBACK, SIID_FOLDERFRONT, SIID_SHIELD, SIID_WARNING,
	SIID_INFO, SIID_ERROR, SIID_KEY, SIID_SOFTWARE, SIID_RENAME, SIID_DELETE,
	SIID_MEDIAAUDIODVD, SIID_MEDIAMOVIEDVD, SIID_MEDIAENHANCEDCD, SIID_MEDIAENHANCEDDVD,
	SIID_MEDIAHDDVD, SIID_MEDIABLURAY, SIID_MEDIAVCD, SIID_MEDIADVDPLUSR, SIID_MEDIADVDPLUSRW,
	SIID_DESKTOPPC, SIID_MOBILEPC, SIID_USERS, SIID_MEDIASMARTMEDIA, SIID_MEDIACOMPACTFLASH,
	SIID_DEVICECELLPHONE, SIID_DEVICECAMERA, SIID_DEVICEVIDEOCAMERA, SIID_DEVICEAUDIOPLAYER,
	SIID_NETWORKCONNECT, SIID_INTERNET, SIID_ZIPFILE, SIID_SETTINGS, SIID_DRIVEHDDVD,
	SIID_DRIVEBD, SIID_MEDIAHDDVDROM, SIID_MEDIAHDDVDR, SIID_MEDIAHDDVDRAM, SIID_MEDIABDROM,
	SIID_MEDIABDR, SIID_MEDIABDRE, SIID_CLUSTEREDDRIVE
};

/////////////////////////////////////////////////////////////////////////////
// CAeroTestDlg dialog

class CAeroTestDlg : public CDialogEx
{
// Construction
public:
	CAeroTestDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	//{{AFX_DATA(CAeroTestDlg)
	enum { IDD = IDD_AeroTest_DIALOG };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAeroTestDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	HICON m_hIcon;
	ProgressState m_currentState;
	int m_nMarqueeCycles;

	// Generated message map functions
	//{{AFX_MSG(CAeroTestDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	afx_msg void OnTcnSelchangeTabctrl(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDropFiles(HDROP hDropInfo);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	CImageList m_imageList;
	CDialogPage1 m_Page1;
	CDialogPage2 m_Page2;
	CDialogPage3 m_Page3;
	CDialog* m_pPages[3];
	int m_nCurSel;

	Gdiplus::Bitmap* m_pBitmap = NULL;
	IStream* m_pStream;
	std::mt19937 gen;

	void ShowJpegImage();
	void FillListCtrl();
	void FillListTree();
	void StartCycle(); // Start progressbar marquee cycle
	void StartAdvance();
	void StartRetreat();
	void FillTabs();

public:
	CButton m_myCheck;
	CComboBox m_myCombo;
	CEdit m_myEdit;
	CHotKeyCtrl m_myHotkey;
	CListCtrl m_myList;
	CProgressCtrl m_myProgress;
	CSliderCtrl m_mySlider;
	CTabCtrl m_myTab;
	CScrollBar m_scrollHor;
	CScrollBar m_scrollVert;
	CDateTimeCtrl m_myDatePicker;
	CMyPictureStatic m_myPic;
	CListBox m_myTextList;
	CTreeCtrl m_myTree;
	CMFCEditBrowseCtrl m_myEditBrowser;
};

