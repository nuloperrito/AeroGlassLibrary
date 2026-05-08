#include "stdafx.h"
#include "DialogPage.h"
#include "resource.h"

// CDialogPage1

IMPLEMENT_DYNAMIC(CDialogPage1, CDialogEx)

CDialogPage1::CDialogPage1(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_PAGE1_DIALOG, pParent)
{
}

CDialogPage1::~CDialogPage1()
{
}

void CDialogPage1::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CDialogPage1, CDialogEx)
END_MESSAGE_MAP()

// CDialogPage2

IMPLEMENT_DYNAMIC(CDialogPage2, CDialogEx)

CDialogPage2::CDialogPage2(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_PAGE2_DIALOG, pParent)
{
}

CDialogPage2::~CDialogPage2()
{
}

void CDialogPage2::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CDialogPage2, CDialogEx)
END_MESSAGE_MAP()


// CDialogPage3

IMPLEMENT_DYNAMIC(CDialogPage3, CDialogEx)

CDialogPage3::CDialogPage3(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_PAGE3_DIALOG, pParent)
{
}

CDialogPage3::~CDialogPage3()
{
}

void CDialogPage3::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CDialogPage3, CDialogEx)
END_MESSAGE_MAP()
