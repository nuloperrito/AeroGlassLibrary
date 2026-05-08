#include <windows.h>
#include <tchar.h>
#include "safassrt.h"
#include "aaeroint.h"
#include "aerosubc.h"
#include "aeroglss.h"
#include <gdiplus.h>

using namespace Gdiplus;

LRESULT CALLBACK ComboProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAERO_SUBCLASS_WND_DATA pWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    ASSERT(pWndData);
    ASSERT(pWndData->m_pDwmApiImpl);
    WNDPROC pOldProc = pWndData->m_oldWndProc;
    ASSERT(pOldProc);
    PAERO_SUBCLASS_WND_DATA pWndDataParent = (PAERO_SUBCLASS_WND_DATA)GetProp(GetParent(hWnd), WINDOW_DATA_STRING);

    ///
    /// if aero glass is turned off and if we are not in destruction code,
    /// just call the original wnd proc we had prior to subclassing:
    ///
    if (WM_DESTROY != uMsg && WM_NCDESTROY != uMsg && pWndDataParent && !pWndData->m_pDwmApiImpl->IsDwmCompositionEnabled())
        return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

    switch (uMsg)
    {
    case WM_CTLCOLOREDIT:
    {
        PAERO_SUBCLASS_WND_DATA pCtrlData = (PAERO_SUBCLASS_WND_DATA)GetProp((HWND)lParam, WINDOW_DATA_STRING);
        if (pCtrlData)
            pCtrlData->m_dwFlags |= WD_IN_PAINT_CONTROL;
        PostMessage((HWND)lParam, pWndData->m_uiRedrawMsg, 0, NULL);
    }
    break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        if (hdc)
            PaintControl(hWnd, hdc, &ps.rcPaint, (pWndData->m_dwFlags & WD_DRAW_BORDER) != 0);
        EndPaint(hWnd, &ps);
        return 1;
    }
    break;
    case WM_NCDESTROY:
    case WM_DESTROY:
        VERIFY(UnsubclassControl(hWnd, ComboProc, pWndData));
        break;
    }

    return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK ComboProcEx(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAERO_SUBCLASS_WND_DATA pWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    ASSERT(pWndData);
    ASSERT(pWndData->m_pDwmApiImpl);
    WNDPROC pOldProc = pWndData->m_oldWndProc;
    ASSERT(pOldProc);
    PAERO_SUBCLASS_WND_DATA pWndDataParent = (PAERO_SUBCLASS_WND_DATA)GetProp(GetParent(hWnd), WINDOW_DATA_STRING);

    ///
    /// if aero glass is turned off and if we are not in destruction code,
    /// just call the original wnd proc we had prior to subclassing:
    ///
    if (WM_DESTROY != uMsg && WM_NCDESTROY != uMsg && pWndDataParent && !pWndData->m_pDwmApiImpl->IsDwmCompositionEnabled())
        return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

    switch (uMsg)
    {
    case WM_CTLCOLOREDIT:
    {
        PAERO_SUBCLASS_WND_DATA pCtrlData = (PAERO_SUBCLASS_WND_DATA)GetProp((HWND)lParam, WINDOW_DATA_STRING);
        if (pCtrlData)
            pCtrlData->m_dwFlags |= WD_IN_PAINT_CONTROL;
        PostMessage((HWND)lParam, pWndData->m_uiRedrawMsg, 0, NULL);
    }
    break;
    case WM_NCDESTROY:
    case WM_DESTROY:
        VERIFY(UnsubclassControl(hWnd, ComboProcEx, pWndData));
        break;
    }

    return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
}

#define EDIT_CLASSNAME _T("Edit")

BOOL CALLBACK SubclassEditCtrls(
    HWND hwnd,    // handle to child window
    LPARAM lParam // application-defined value
)
{
    PBOOL pbSuccess = (PBOOL)lParam;
    ASSERT(pbSuccess);

    TCHAR szWndClassName[dimof(EDIT_CLASSNAME)];
    if (GetClassName(hwnd, szWndClassName, dimof(szWndClassName)))
    {
        if (!_tcscmp(szWndClassName, EDIT_CLASSNAME))
            *pbSuccess = AeroSubClassEdit(hwnd);
    }

    return TRUE;
}

BOOL AeroSubClassComboBox(HWND hwnd)
{
    BOOL bSuccess = FALSE;
    bSuccess = AeroSubClassControl(hwnd, ComboProc, WD_IN_PAINT_CONTROL);
    if (bSuccess)
        EnumChildWindows(hwnd, SubclassEditCtrls, (LPARAM)&bSuccess);
    return bSuccess;
}

#define COMBOBOX_CLASSNAME _T("ComboBox")

BOOL CALLBACK SubclassComboBoxCtrls(
    HWND hwnd,    // handle to child window
    LPARAM lParam // application-defined value
)
{
    PBOOL pbSuccess = (PBOOL)lParam;
    ASSERT(pbSuccess);

    TCHAR szWndClassName[dimof(COMBOBOX_CLASSNAME)];
    if (GetClassName(hwnd, szWndClassName, dimof(szWndClassName)))
    {
        if (!_tcscmp(szWndClassName, COMBOBOX_CLASSNAME))
            *pbSuccess = AeroSubClassComboBox(hwnd);
    }

    return TRUE;
}

BOOL AeroSubClassComboBoxEx(HWND hwnd)
{
    BOOL bSuccess = FALSE;
    bSuccess = AeroSubClassControl(hwnd, ComboProcEx, 0);
    if (bSuccess)
        EnumChildWindows(hwnd, SubclassComboBoxCtrls, (LPARAM)&bSuccess);
    return bSuccess;
}
