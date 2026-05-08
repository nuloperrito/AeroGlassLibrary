#pragma once

#include "resource.h"

class CDialogPage1 : public CDialogEx
{
    DECLARE_DYNAMIC(CDialogPage1)

public:
    CDialogPage1(CWnd* pParent = nullptr);
    virtual ~CDialogPage1();

    enum { IDD = IDD_PAGE1_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()
};

class CDialogPage2 : public CDialogEx
{
    DECLARE_DYNAMIC(CDialogPage2)

public:
    CDialogPage2(CWnd* pParent = nullptr);
    virtual ~CDialogPage2();

    enum { IDD = IDD_PAGE2_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()
};

class CDialogPage3 : public CDialogEx
{
    DECLARE_DYNAMIC(CDialogPage3)

public:
    CDialogPage3(CWnd* pParent = nullptr);
    virtual ~CDialogPage3();

    enum { IDD = IDD_PAGE3_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()
};