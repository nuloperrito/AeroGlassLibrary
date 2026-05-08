#include "aerosubc.h"
#include "aeroglss.h"
#include "safassrt.h"
#include "aaeroint.h"
#include <tchar.h>
#include <stdio.h>

#define REDRAWSTRING _T("AeroAutoSubclassRedraw")
#define LONGEST_CLASS_NAME 512

void __cdecl TRACE(LPCTSTR lpszFormat, ...)
{
#ifdef _DEBUG
    int nBuf;
    TCHAR szBuffer[512];
    va_list args;
    va_start(args, lpszFormat);
    nBuf = _vsntprintf_s(szBuffer, dimof(szBuffer), lpszFormat, args);
    ASSERT(nBuf >= 0); // was there an error? was the expanded string too long?
    OutputDebugString(szBuffer);
    va_end(args);
#else
    lpszFormat;
#endif /// _DEBUG
}

// Helper proc to force standard opaque rendering for nested controls
static LRESULT CALLBACK OpaquePaintProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAERO_SUBCLASS_WND_DATA pWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    // Safety check just in case
    if (!pWndData) return DefWindowProc(hWnd, uMsg, wParam, lParam);

    WNDPROC pOldProc = pWndData->m_oldWndProc;

    if (uMsg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        if (hdc)
        {
            RECT rc;
            GetClientRect(hWnd, &rc);

            // Use BufferedPaint to handle the Alpha channel correctly
            BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
            // We do not use BPPF_ERASE here because we manually fill the background below
            params.dwFlags = 0; 
            HDC hdcPaint = NULL;
            HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rc, BPBF_TOPDOWNDIB, &params, &hdcPaint);
            
            if (hdcPaint)
            {
                // 1. Fill with standard Dialog Face color (usually Gray) to ensure solid background.
                //    This prevents the "White" or "Transparent" background issue.
                COLORREF crFace = GetSysColor(COLOR_BTNFACE);
                Color colFace;
                colFace.SetFromCOLORREF(crFace);
                // Force alpha to 255 in the fill color just to be sure, though MakeOpaque will handle it later.
                FillRect(&rc, hdcPaint, colFace, pWndData->m_pGdiPlus);

                // 2. Ask the control to print itself normally on top of our gray background.
                SendMessage(hWnd, WM_PRINTCLIENT, (WPARAM)hdcPaint, PRF_CLIENT | PRF_CHECKVISIBLE | PRF_ERASEBKGND);

                // 3. CRITICAL: Force the entire buffer to be Opaque (Alpha = 255).
                //    This fixes the "Hollow Text" issue by telling DWM this region is NOT glass.
                pWndData->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, &rc);
                
                pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE);
            }
        }
        EndPaint(hWnd, &ps);
        return 0;
    }

    // Swallow background erasure to prevent flickering, since we handle it in WM_PAINT
    if (uMsg == WM_ERASEBKGND)
        return 1;

    // Clean up on destroy
    if (uMsg == WM_NCDESTROY || uMsg == WM_DESTROY)
    {
        if (WndProc == (WNDPROC)GetWindowLongPtr(hWnd, GWLP_WNDPROC)) // Ensure we are still the wndproc
        {
             SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)pWndData->m_oldWndProc);
             RemoveProp(hWnd, WINDOW_DATA_STRING);
             LocalFree(pWndData);
        }
        return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
    }

    return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
}

void PaintControl(HWND hWnd, HDC hdc, RECT *prc, bool bDrawBorder)
{
    HDC hdcPaint = NULL;
    PAERO_SUBCLASS_WND_DATA pwd = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    ASSERT(pwd);

    if (bDrawBorder)
        VERIFY(InflateRect(prc, 1, 1));
    HPAINTBUFFER hBufferedPaint = pwd->m_pUxTheme->BeginBufferedPaint(hdc, prc, BPBF_TOPDOWNDIB, NULL, &hdcPaint);
    if (hdcPaint)
    {
        RECT rc;
        VERIFY(GetWindowRect(hWnd, &rc));

        PatBlt(hdcPaint, 0, 0, RECTWIDTH(rc), RECTHEIGHT(rc), BLACKNESS);
        VERIFY(S_OK == pwd->m_pUxTheme->BufferedPaintSetAlpha(hBufferedPaint, &rc, 0x00));

        ///
        /// first blit white so list ctrls don't look ugly:
        ///
        VERIFY(PatBlt(hdcPaint, 0, 0, RECTWIDTH(rc), RECTHEIGHT(rc), WHITENESS));

        if (bDrawBorder)
            VERIFY(InflateRect(prc, -1, -1));
        // Tell the control to paint itself in our memory buffer
        SendMessage(hWnd, WM_PRINTCLIENT, (WPARAM)hdcPaint, PRF_CLIENT | PRF_ERASEBKGND | PRF_NONCLIENT | PRF_CHECKVISIBLE);

        if (bDrawBorder)
        {
            VERIFY(InflateRect(prc, 1, 1));
            VERIFY(FrameRect(hdcPaint, prc, (HBRUSH)GetStockObject(BLACK_BRUSH)));
        }

        // Make every pixel opaque
        VERIFY(S_OK == pwd->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, prc));
        VERIFY(S_OK == pwd->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
    }
}

BOOL PaintBufferedRect(HDC hdc, LPRECT lprc, CUxThemeAeroImpl *pUx)
{
    HDC hdcPaint = NULL;
    HPAINTBUFFER hBufferedPaint = pUx->BeginBufferedPaint(hdc, lprc, BPBF_TOPDOWNDIB, NULL, &hdcPaint);
    if (hdcPaint)
    {
        VERIFY(FrameRect(hdcPaint, lprc, (HBRUSH)GetStockObject(BLACK_BRUSH)));
        // Make every pixel opaque
        VERIFY(S_OK == pUx->BufferedPaintMakeOpaque_(hBufferedPaint, lprc));
        VERIFY(S_OK == pUx->EndBufferedPaint(hBufferedPaint, TRUE));
    }

    return TRUE;
}

BOOL CALLBACK SubclassChildWindows(
    HWND hwnd,    // handle to child window
    LPARAM lParam // application-defined value
)
{
    PERROR_PARENT_AERO_SUBCLASS_WND_DATA pErrParentAeroData = (PERROR_PARENT_AERO_SUBCLASS_WND_DATA)lParam;

    if (ERROR_SUCCESS != (*pErrParentAeroData->m_pdwError))
        return TRUE; 

    // Check if the immediate parent is the main window.
    // We defer this check until AFTER we handle the nested opaque container case.
    bool bIsDirectChild = (pErrParentAeroData->m_hWndParent == GetParent(hwnd));

    // We must ensure we do not subclass controls that are embedded inside 
    // container controls like Tab Controls (SysTabControl32) or nested Dialogs (#32770),
    // because these containers are opaque and break the glass effect.
    HWND hAncestor = GetParent(hwnd);
    bool bIsNestedInsideOpaqueContainer = false;

    // Walk up the parent chain until we hit the Main Glass Window or NULL
    while (hAncestor && hAncestor != pErrParentAeroData->m_hWndParent)
    {
        TCHAR szClass[256];
        if (GetClassName(hAncestor, szClass, dimof(szClass)))
        {
            // If we are inside a Tab Control, we must stop.
            if (_tcscmp(szClass, _T("SysTabControl32")) == 0)
            {
                bIsNestedInsideOpaqueContainer = true;
                break;
            }

            // If we are inside a nested Dialog (Page), we must stop.
            // (Note: The main window is also #32770, but the while loop condition 
            // 'hAncestor != pErrParentAeroData->m_hWndParent' handles that exception).
            if (_tcscmp(szClass, _T("#32770")) == 0)
            {
                bIsNestedInsideOpaqueContainer = true;
                break;
            }
        }
        hAncestor = GetParent(hAncestor);
    }

    // Logic to force opaque rendering for nested containers and controls
    if (bIsNestedInsideOpaqueContainer)
    {
        // If we are nested, we usually skip subclassing. 
        // We attach the main window's Aero Data (DWM pointers) to these controls so they can use BufferedPaint.
        // Note: We use OpaquePaintProc, not the standard transparent ones.
        AeroSubClassChild(hwnd, OpaquePaintProc, WD_IN_PAINT_CONTROL, pErrParentAeroData->m_pWndParentAeroData);
        
        return TRUE; // Done processing this control
    }

    // If we are NOT nested (direct child), but strict parent check failed, skip.
    if (!bIsDirectChild)
    {
        return TRUE;
    }

    ASSERT(pErrParentAeroData);
    TCHAR szWndClassName[LONGEST_CLASS_NAME];
    if (GetClassName(hwnd, szWndClassName, dimof(szWndClassName)))
    {
        if (!_tcscmp(szWndClassName, _T("ComboBox")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_COMBOBOX)
                VERIFY(AeroSubClassComboBox(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("ComboBoxEx32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_COMBOBOX)
                VERIFY(AeroSubClassComboBoxEx(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("SysAnimate32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_ANIMATION)
                VERIFY(AeroSubClassAnimation(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("Edit")) ||
            !_tcscmp(szWndClassName, _T("msctls_hotkey32")) ||
            !_tcscmp(szWndClassName, _T("RichEdit20W")) ||
            !_tcscmp(szWndClassName, _T("MfcEditBrowse")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_EDIT)
                VERIFY(AeroSubClassEdit(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("ListBox")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_LISTBOX)
                VERIFY(AeroSubClassListBox(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("Static")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_STATIC)
                VERIFY(AeroSubClassStatic(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("SysListView32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_LISTCTRL)
                VERIFY(AeroSubClassListCtrl(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("SysHeader32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_HDRCTRL)
                VERIFY(AeroSubClassHeaderCtrl(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("Button")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_BUTTON)
                VERIFY(AeroSubClassButton(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("msctls_trackbar32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_SLIDER)
                VERIFY(AeroSubClassSlider(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("msctls_updown32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_SPINCTRL)
                VERIFY(AeroSubClassSpinCtrl(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("SysIPAddress32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_IPADRCTRL)
                VERIFY(AeroSubClassIPAddressCtrl(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("SysDateTimePick32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_DATETIMEP)
                VERIFY(AeroSubClassDateTimePick(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("SysTreeView32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_TREECTRL)
                VERIFY(AeroSubClassTreeCtrl(hwnd));
            goto CLEANUP;
        }

        if (!_tcscmp(szWndClassName, _T("msctls_progress32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_PRGSCTRL)
                VERIFY(AeroSubClassProgressCtrl(hwnd));
            goto CLEANUP;
        }
        if (!_tcscmp(szWndClassName, _T("SysMonthCal32")))
        {
            if (pErrParentAeroData->m_dwFlags & ASC_SUBCLASS_MONTHCAL)
                VERIFY(AeroSubClassMonthCal(hwnd));
            goto CLEANUP;
        }
    }

CLEANUP:

    return TRUE;
}

BOOL AeroSubClassChild(HWND hwnd, WNDPROC pWndProc, DWORD dwAddFlags, PAERO_SUBCLASS_WND_DATA pWndParentAeroData)
{
    if (!hwnd || !pWndProc || !pWndParentAeroData)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }

    PAERO_SUBCLASS_WND_DATA pControlSubclassWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hwnd, WINDOW_DATA_STRING);
    if (pControlSubclassWndData)
    {
        SetLastError(ERROR_ALREADY_INITIALIZED);
        return FALSE;
    }

    pControlSubclassWndData = (PAERO_SUBCLASS_WND_DATA)LocalAlloc(LPTR, sizeof(AERO_SUBCLASS_WND_DATA));
    if (!pControlSubclassWndData)
        return FALSE; // use the LocalAlloc last error

    memcpy(pControlSubclassWndData, pWndParentAeroData, sizeof(AERO_SUBCLASS_WND_DATA));
    pControlSubclassWndData->m_dwFlags |= dwAddFlags;

    pControlSubclassWndData->m_dwSelFirst = pControlSubclassWndData->m_dwSelLast = (DWORD)-1;

    CLocalFreeData ctrlData(pControlSubclassWndData);

    if (!SetProp(hwnd, WINDOW_DATA_STRING, pControlSubclassWndData))
        return FALSE; // use the SetProp last error

    pControlSubclassWndData->m_oldWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)pWndProc);

    if (!pControlSubclassWndData->m_oldWndProc)
    {
        DWORD dwLastError = GetLastError();
        VERIFY(pControlSubclassWndData == RemoveProp(hwnd, WINDOW_DATA_STRING));
        SetLastError(dwLastError);
        return FALSE;
    }

    ctrlData.Clear();

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAERO_SUBCLASS_WND_DATA pWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    ASSERT(pWndData);
    ASSERT(pWndData->m_pDwmApiImpl);
    WNDPROC pOldProc = pWndData->m_oldWndProc;
    ASSERT(pOldProc);
    BOOL bCompositionEnabled = pWndData->m_pDwmApiImpl->IsDwmCompositionEnabled();

    ///
    /// if aero glass is turned off and if we are not in destruction code,
    /// just call the original wnd proc we had prior to subclassing:
    ///
    if (WM_COMMAND != uMsg && WM_DWMCOMPOSITIONCHANGED != uMsg && WM_DESTROY != uMsg && WM_NCDESTROY != uMsg && !bCompositionEnabled)
        return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

    if (uMsg == pWndData->m_uiRedrawMsg)
    {
        HWND hControl = (HWND)lParam;
        ASSERT(hControl);
        ASSERT(::IsWindow(hControl));

        PAERO_SUBCLASS_WND_DATA pCtrlData = (PAERO_SUBCLASS_WND_DATA)GetProp(hControl, WINDOW_DATA_STRING);
        if (pCtrlData && pCtrlData->m_dwFlags & WD_IN_PAINT_CONTROL)
        {
            HDC hdc = GetDC(hControl);
            if (hdc)
            {
                RECT rc;
                VERIFY(GetWindowRect(hControl, &rc));

                VERIFY(MapWindowPoints(NULL, hControl, (LPPOINT)&rc, 2));

                PaintControl(hControl, hdc, &rc, (pCtrlData->m_dwFlags & WD_DRAW_BORDER) != 0);
                VERIFY(1 == ReleaseDC(hControl, hdc));
            }
            pCtrlData->m_dwFlags &= ~WD_IN_PAINT_CONTROL;
            return 0;
        }
    }

    switch (uMsg)
    {
    case WM_CTLCOLORSTATIC:
    {
        HWND hControl = (HWND)lParam;
        ASSERT(hControl);
        ASSERT(IsWindow(hControl));
        PAERO_SUBCLASS_WND_DATA pCtrlData = (PAERO_SUBCLASS_WND_DATA)GetProp(hControl, WINDOW_DATA_STRING);
        if (pCtrlData)
        {
            if (pCtrlData->m_dwFlags & WD_RETURN_BLACK_BRUSH)
                return (LRESULT)GetStockObject(BLACK_BRUSH);

            else if (pCtrlData->m_dwFlags & WD_RETURN_WHITE_BRUSH)
                return (LRESULT)GetStockObject(WHITE_BRUSH);
            else
            {
                pCtrlData->m_dwFlags |= WD_IN_PAINT_CONTROL;
                PostMessage((HWND)lParam, pWndData->m_uiRedrawMsg, 0, NULL);
            }
        }
    }

    break;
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
        if (!IsIconic(hWnd) && !(pWndData->m_dwFlags & WD_NO_FRAME_EXTEND))
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            ///
            /// we have to paint the *entire* client area in black, not only the
            /// paint area inside ps, because otherwise we get ugly areas of white
            /// if we partially move the window out of the desktop and back in again:
            ///
            ///
            MARGINS marGlassInset = {-1, -1, -1, -1}; // -1 means the whole window
            if (hdc && pWndData->m_pDwmApiImpl->IsDwmCompositionEnabled() && SUCCEEDED(pWndData->m_pDwmApiImpl->DwmExtendFrameIntoClientArea(hWnd, &marGlassInset)))
            {
                RECT rcClient;
                VERIFY(GetClientRect(hWnd, &rcClient));
                VERIFY(PatBlt(hdc, 0, 0, RECTWIDTH(rcClient), RECTHEIGHT(rcClient), BLACKNESS));
            }

            EndPaint(hWnd, &ps);
            return 1;
        }
    }
    break;
    case WM_COMMAND:
    {
        if (bCompositionEnabled)
        {
            if (LBN_SELCHANGE == HIWORD(wParam))
            {
                InvalidateRgn((HWND)lParam, NULL, TRUE);
                VERIFY(UpdateWindow((HWND)lParam));
            }
        }

        if (ACN_STOP == HIWORD(wParam))
        {
            ///
            /// if it is an animation control that has just stopped playing,
            /// reset the WD_PLAY flag so it repaints itself properly again if
            /// e.g. Aero is turned off an on again:
            ///
            PAERO_SUBCLASS_WND_DATA pCtrlData = (PAERO_SUBCLASS_WND_DATA)GetProp((HWND)lParam, WINDOW_DATA_STRING);
            if (pCtrlData)
            {
                pCtrlData->m_dwFlags &= ~WD_PLAY;
            }
        }
        if (ACN_START == HIWORD(wParam))
        {
            PAERO_SUBCLASS_WND_DATA pCtrlData = (PAERO_SUBCLASS_WND_DATA)GetProp((HWND)lParam, WINDOW_DATA_STRING);
            if (pCtrlData)
            {
                pCtrlData->m_dwFlags |= WD_PLAY;
            }
        }
    }

    break;
    case WM_NOTIFY:
    {

        LPNMHDR lpnmh = (LPNMHDR)lParam;

        if (lpnmh)
        {
            ASSERT(lpnmh->hwndFrom);
            ASSERT(IsWindow(lpnmh->hwndFrom));

            switch (lpnmh->code)
            {
            case LVN_ITEMCHANGED:
            {
                ///
                /// if we select and deselect list view items,
                /// its header control sometimes vanishes so
                /// we have to force a redraw:
                ///
                HWND hHeader = ListView_GetHeader(lpnmh->hwndFrom);
                if (hHeader)
                {
                    InvalidateRgn(hHeader, NULL, TRUE);
                    VERIFY(UpdateWindow(hHeader));
                }
            }
            break;
            default:
                break;
            }
        }
    }

    break;
    case WM_DESTROY:
        VERIFY(SUCCEEDED(pWndData->m_pUxTheme->BufferedPaintUnInit()));
        if(pWndData->m_pUxTheme) delete pWndData->m_pUxTheme;
        if(pWndData->m_pDwmApiImpl) delete pWndData->m_pDwmApiImpl;
        if (pWndData->m_pGdiPlus) delete pWndData->m_pGdiPlus;
        if (pWndData->m_pAviFile) delete pWndData->m_pAviFile;
        if (pWndData->m_pMsVfw) delete pWndData->m_pMsVfw;
        if (WndProc == (WNDPROC)GetWindowLongPtr(hWnd, GWLP_WNDPROC))
        {
            VERIFY(WndProc == (WNDPROC)SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)pWndData->m_oldWndProc));
            VERIFY(pWndData == RemoveProp(hWnd, WINDOW_DATA_STRING));
            VERIFY(!LocalFree(pWndData));
        }
        break;
    case WM_NCDESTROY:
        if (WndProc == (WNDPROC)GetWindowLongPtr(hWnd, GWLP_WNDPROC))
        {
            VERIFY(WndProc == (WNDPROC)SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)pWndData->m_oldWndProc));
            VERIFY(pWndData == RemoveProp(hWnd, WINDOW_DATA_STRING));
            VERIFY(!LocalFree(pWndData));
        }
        break;
    }

    return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
}

BOOL AeroAutoSubclass(HWND hWnd, DWORD dwFlags, DWORD dwReserved)
{
    if (!hWnd || !IsWindow(hWnd) || 0L != dwReserved)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }

    UINT uiRedrawMsg = RegisterWindowMessage(REDRAWSTRING);
    if (!uiRedrawMsg)
        return FALSE; // use the RegisterWindowMessage last error

    CDwmApiImpl *pDwm = NULL;
    CUxThemeAeroImpl *pUxTheme = NULL;
    CGdiPlusImpl* pGdiPlus = NULL;
    PAERO_SUBCLASS_WND_DATA pWndData = NULL;
    DWORD dwLastError = ERROR_SUCCESS;
    MARGINS marGlassInset = {-1, -1, -1, -1};
    HRESULT hRes = S_OK;
    bool bBufferedPaintInitialized = false;
    ERROR_PARENT_AERO_SUBCLASS_WND_DATA errParentAeroData;
    ZeroMemory(&errParentAeroData, sizeof(errParentAeroData));
    errParentAeroData.m_dwFlags = dwFlags;
    errParentAeroData.m_hWndParent = hWnd;

    try { pDwm = new CDwmApiImpl; }
    catch (...) { dwLastError = ERROR_NOT_ENOUGH_MEMORY; }
    if (ERROR_SUCCESS != dwLastError) goto CLEANUP;

    try { pUxTheme = new CUxThemeAeroImpl; }
    catch (...) { dwLastError = ERROR_NOT_ENOUGH_MEMORY; }
    if (ERROR_SUCCESS != dwLastError) goto CLEANUP;

    try { pGdiPlus = new CGdiPlusImpl; }
    catch (...) { dwLastError = ERROR_NOT_ENOUGH_MEMORY; }
    if (ERROR_SUCCESS != dwLastError) goto CLEANUP;

    pWndData = (PAERO_SUBCLASS_WND_DATA)LocalAlloc(LPTR, sizeof(AERO_SUBCLASS_WND_DATA));
    if (!pWndData) { dwLastError = GetLastError(); goto CLEANUP;}

    if (!pDwm->Initialize()) { dwLastError = GetLastError(); goto CLEANUP; }
    if (!pUxTheme->Initialize()) { dwLastError = GetLastError(); goto CLEANUP; }
    if (!pGdiPlus->Initialize()) { dwLastError = GetLastError(); goto CLEANUP; }

    if (pDwm->IsDwmCompositionEnabled() && !(dwFlags & ASC_NO_FRAME_EXTENSION))
    {
        ///
        /// we do not evaluate the return value of pDwm->DwmExtendFrameIntoClientArea, because
        /// if composition is turned off in the tiny little race condition after the previous call
        /// to IsDwmCompositionEnabled and before the following call to DwmExtendFrameIntoClientArea,
        /// we would see DwmExtendFrameIntoClientArea fail. However, if composition is turned on again
        /// aterwards, the UI can display composition again without problems:
        ///
        pDwm->DwmExtendFrameIntoClientArea(hWnd, &marGlassInset);
    }

    hRes = pUxTheme->BufferedPaintInit();
    if (FAILED(hRes))
    {
        dwLastError = hRes;
        goto CLEANUP;
    }
    bBufferedPaintInitialized = true;

    if (!SetProp(hWnd, WINDOW_DATA_STRING, pWndData))
    {
        dwLastError = hRes;
        goto CLEANUP;
    }

    errParentAeroData.m_pdwError = &dwLastError;
    errParentAeroData.m_pWndParentAeroData = pWndData;
    pWndData->m_pDwmApiImpl = pDwm;
    pWndData->m_pUxTheme = pUxTheme;
    pWndData->m_pGdiPlus = pGdiPlus;
    pWndData->m_pAviFile = NULL;
    pWndData->m_pMsVfw = NULL;
    pWndData->m_uiRedrawMsg = uiRedrawMsg;

    if (dwFlags & ASC_NO_FRAME_EXTENSION)
        pWndData->m_dwFlags |= WD_NO_FRAME_EXTEND;

    if (!EnumChildWindows(hWnd, SubclassChildWindows, (LPARAM)&errParentAeroData))
    {
        if (ERROR_SUCCESS == dwLastError)
            dwLastError = GetLastError();
        goto CLEANUP;
    }

    if (ERROR_SUCCESS != dwLastError)
        goto CLEANUP;

    pWndData->m_oldWndProc = (WNDPROC)SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
    if (!pWndData->m_oldWndProc)
    {
        dwLastError = GetLastError();
        goto CLEANUP;
    }

CLEANUP:

    if (ERROR_SUCCESS != dwLastError)
    {
        RemoveProp(hWnd, WINDOW_DATA_STRING); // don't care if this fails

        if (pDwm)
            delete pDwm;
        if (pUxTheme)
        {
            if (bBufferedPaintInitialized)
                pUxTheme->BufferedPaintUnInit();
            delete pUxTheme;
        }
        if (pGdiPlus) delete pGdiPlus;
        if (pWndData)
            VERIFY(!LocalFree(pWndData));

        SetLastError(dwLastError);
        return FALSE;
    }

    return TRUE;
}

// [Rest of file is mostly drawing helpers, left as is]
void DrawFocusRect(LPRECT prcFocus, HDC hdcPaint, CGdiPlusImpl* pGdi)
{
    DrawRect(prcFocus, hdcPaint, DashStyleDot, Color(0xFF, 0, 0, 0), 1.0, pGdi);
};

void DrawRect(LPRECT prc, HDC hdcPaint, DashStyle dashStyle, Color clr, REAL width, CGdiPlusImpl* pGdi)
{
    if (!pGdi) return;

    GpPen* myPen = NULL;
    GpGraphics* myGraphics = NULL;

    if (Ok == pGdi->GdipCreatePen1(clr.GetValue(), width, UnitWorld, &myPen))
    {
        pGdi->GdipSetPenDashStyle(myPen, dashStyle);

        if (Ok == pGdi->GdipCreateFromHDC(hdcPaint, &myGraphics))
        {
            pGdi->GdipDrawRectangleI(myGraphics, myPen, (INT)prc->left, (INT)prc->top,
                (INT)prc->right - 1 - prc->left, (INT)prc->bottom - 1 - prc->top);

            pGdi->GdipDeleteGraphics(myGraphics);
        }
        pGdi->GdipDeletePen(myPen);
    }
}

void DrawPolygon(const Point* points, IN INT count, HDC hdcPaint, DashStyle dashStyle, Color clr, REAL width, CGdiPlusImpl* pGdi)
{
    if (!pGdi || !points || count < 2) return;

    GpPen* myPen = NULL;
    GpGraphics* myGraphics = NULL;

    if (Ok == pGdi->GdipCreatePen1(clr.GetValue(), width, UnitWorld, &myPen))
    {
        pGdi->GdipSetPenDashStyle(myPen, dashStyle);

        if (Ok == pGdi->GdipCreateFromHDC(hdcPaint, &myGraphics))
        {
            pGdi->GdipDrawPolygonI(myGraphics, myPen, points, count);

            pGdi->GdipDeleteGraphics(myGraphics);
        }
        pGdi->GdipDeletePen(myPen);
    }
}

void DrawLine(const Point& pt1, const Point& pt2, HDC hdcPaint, DashStyle dashStyle, Color clr, REAL width, CGdiPlusImpl* pGdi)
{
    if (!pGdi) return;

    GpPen* myPen = NULL;
    GpGraphics* myGraphics = NULL;

    if (Ok == pGdi->GdipCreatePen1(clr.GetValue(), width, UnitWorld, &myPen))
    {
        pGdi->GdipSetPenDashStyle(myPen, dashStyle);
        if (Ok == pGdi->GdipCreateFromHDC(hdcPaint, &myGraphics))
        {
            pGdi->GdipDrawLineI(myGraphics, myPen, pt1.X, pt1.Y, pt2.X, pt2.Y);
            pGdi->GdipDeleteGraphics(myGraphics);
        }
        pGdi->GdipDeletePen(myPen);
    }
}

void FillRect(LPRECT prc, HDC hdcPaint, Color clr, CGdiPlusImpl* pGdi)
{
    if (!pGdi) return;

    GpGraphics* myGraphics = NULL;
    GpSolidFill* pBrush = NULL;

    if (Ok == pGdi->GdipCreateSolidFill(clr.GetValue(), &pBrush))
    {
        if (Ok == pGdi->GdipCreateFromHDC(hdcPaint, &myGraphics))
        {
            pGdi->GdipFillRectangleI(myGraphics, (GpBrush*)pBrush, (INT)prc->left, (INT)prc->top,
                (INT)prc->right - prc->left, (INT)prc->bottom - prc->top);

            pGdi->GdipDeleteGraphics(myGraphics);
        }
        pGdi->GdipDeleteBrush((GpBrush*)pBrush);
    }
}

int GetStateFromBtnState(LONG_PTR dwStyle, BOOL bHot, BOOL bFocus, LRESULT dwCheckState, int iPartId, BOOL bHasMouseCapture)
{
    int iState = 0;
    switch (iPartId)
    {
    case BP_PUSHBUTTON:
        iState = PBS_NORMAL;
        if (dwStyle & WS_DISABLED)
            iState = PBS_DISABLED;
        else
        {
            if (dwStyle & BS_DEFPUSHBUTTON)
                iState = PBS_DEFAULTED;

            if (bHasMouseCapture && bHot)
                iState = PBS_PRESSED;
            else if (bHasMouseCapture || bHot)
                iState = PBS_HOT;
        }
        break;
    case BP_GROUPBOX:
        iState = (dwStyle & WS_DISABLED) ? GBS_DISABLED : GBS_NORMAL;
        break;

    case BP_RADIOBUTTON:
        iState = RBS_UNCHECKEDNORMAL;
        switch (dwCheckState)
        {
        case BST_CHECKED:
            if (dwStyle & WS_DISABLED)
                iState = RBS_CHECKEDDISABLED;
            else if (bFocus)
                iState = RBS_CHECKEDPRESSED;
            else if (bHot)
                iState = RBS_CHECKEDHOT;
            else
                iState = RBS_CHECKEDNORMAL;
            break;
        case BST_UNCHECKED:
            if (dwStyle & WS_DISABLED)
                iState = RBS_UNCHECKEDDISABLED;
            else if (bFocus)
                iState = RBS_UNCHECKEDPRESSED;
            else if (bHot)
                iState = RBS_UNCHECKEDHOT;
            else
                iState = RBS_UNCHECKEDNORMAL;
            break;
        }
        break;

    case BP_CHECKBOX:
        switch (dwCheckState)
        {
        case BST_CHECKED:
            if (dwStyle & WS_DISABLED)
                iState = CBS_CHECKEDDISABLED;
            else if (bFocus)
                iState = CBS_CHECKEDPRESSED;
            else if (bHot)
                iState = CBS_CHECKEDHOT;
            else
                iState = CBS_CHECKEDNORMAL;
            break;
        case BST_INDETERMINATE:
            if (dwStyle & WS_DISABLED)
                iState = CBS_MIXEDDISABLED;
            else if (bFocus)
                iState = CBS_MIXEDPRESSED;
            else if (bHot)
                iState = CBS_MIXEDHOT;
            else
                iState = CBS_MIXEDNORMAL;
            break;
        case BST_UNCHECKED:
            if (dwStyle & WS_DISABLED)
                iState = CBS_UNCHECKEDDISABLED;
            else if (bFocus)
                iState = CBS_UNCHECKEDPRESSED;
            else if (bHot)
                iState = CBS_UNCHECKEDHOT;
            else
                iState = CBS_UNCHECKEDNORMAL;
            break;
        }
        break;
    default:
        ASSERT(0);
        break;
    }

    return iState;
}

BOOL UnsubclassControl(HWND hWnd, WNDPROC Proc, PAERO_SUBCLASS_WND_DATA pWndData)
{
    if (Proc == (WNDPROC)GetWindowLongPtr(hWnd, GWLP_WNDPROC))
    {
        VERIFY(Proc == (WNDPROC)SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)pWndData->m_oldWndProc));
        VERIFY(pWndData == RemoveProp(hWnd, WINDOW_DATA_STRING));
        VERIFY(!LocalFree(pWndData));
        return TRUE;
    }

    return FALSE;
}

BOOL AeroSubClassControl(HWND hwnd, WNDPROC pWndProc, DWORD dwAddFlags)
{
    if (!hwnd || !IsWindow(hwnd) || !pWndProc)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }

    HWND hWndParent = GetParent(hwnd);
    if (!hWndParent)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }

    PAERO_SUBCLASS_WND_DATA pWndParentAeroData = (PAERO_SUBCLASS_WND_DATA)
        GetProp(hWndParent, WINDOW_DATA_STRING);

    if (!pWndParentAeroData)
    {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return FALSE;
    }

    return AeroSubClassChild(hwnd, pWndProc, dwAddFlags, pWndParentAeroData);
}

void ScreenToClient(HWND hWnd, LPRECT lprc)
{
    POINT pt;
    pt.x = lprc->left;
    pt.y = lprc->top;
    VERIFY(ScreenToClient(hWnd, &pt));
    lprc->left = pt.x;
    lprc->top = pt.y;

    pt.x = lprc->right;
    pt.y = lprc->bottom;
    VERIFY(ScreenToClient(hWnd, &pt));
    lprc->right = pt.x;
    lprc->bottom = pt.y;
}

void ClientToScreen(HWND hWnd, LPRECT lprc)
{
    POINT pt;
    pt.x = lprc->left;
    pt.y = lprc->top;
    VERIFY(ClientToScreen(hWnd, &pt));
    lprc->left = pt.x;
    lprc->top = pt.y;

    pt.x = lprc->right;
    pt.y = lprc->bottom;
    VERIFY(ClientToScreen(hWnd, &pt));
    lprc->right = pt.x;
    lprc->bottom = pt.y;
}

void Draw1PixelSolidLine(Point pt1, Point pt2, HDC hdcPaint, Color col, CGdiPlusImpl* pGdi)
{
    DrawLine(pt1, pt2, hdcPaint, DashStyleSolid, col, 1.0, pGdi);
}

void DrawSolidWndRectOnParent(HWND hWnd, Color clr, CGdiPlusImpl* pGdi)
{
    RECT rcWnd;
    VERIFY(GetWindowRect(hWnd, &rcWnd));
    HWND hParent = GetParent(hWnd);
    if (hParent)
    {
        ScreenToClient(hParent, &rcWnd);

        HDC hdc = GetDC(hParent);
        if (hdc)
        {
            DrawRect(&rcWnd, hdc, DashStyleSolid, clr, 1.0, pGdi);
            VERIFY(1 == ReleaseDC(hWnd, hdc));
        }
    }
}

BOOL GetEditBorderColor(HWND hWnd, CUxThemeAeroImpl *pUxTheme, COLORREF *pClr)
{
    ASSERT(pUxTheme);
    ASSERT(pClr);

    HTHEME hTheme = pUxTheme->OpenThemeData(hWnd, L"Edit");
    if (hTheme)
    {
        VERIFY(S_OK == pUxTheme->GetThemeColor(hTheme, EP_BACKGROUNDWITHBORDER, EBWBS_NORMAL, TMT_BORDERCOLOR, pClr));
        VERIFY(S_OK == pUxTheme->CloseThemeData(hTheme));
        return TRUE;
    }

    return FALSE;
}

void DrawEditBorder(HWND hWnd, PAERO_SUBCLASS_WND_DATA pWndData)
{
    ASSERT(pWndData);
    ASSERT(pWndData->m_pUxTheme);

    LONG_PTR dwStyleEx = GetWindowLongPtr(hWnd, GWL_EXSTYLE);
    if (!(dwStyleEx & WS_EX_CLIENTEDGE))
        return;

    COLORREF cr = RGB(0x00, 0x00, 0x00);
    VERIFY(GetEditBorderColor(hWnd, pWndData->m_pUxTheme, &cr));

    Color clr;
    clr.SetFromCOLORREF(cr);

    DrawSolidWndRectOnParent(hWnd, clr, pWndData->m_pGdiPlus);
}

BOOL AeroSubClassCtrl(HWND hwnd)
{
    DWORD dwError = ERROR_SUCCESS;
    ERROR_PARENT_AERO_SUBCLASS_WND_DATA errParentAeroData;
    ZeroMemory(&errParentAeroData, sizeof(errParentAeroData));
    errParentAeroData.m_dwFlags = ASC_SUBCLASS_ALL_CONTROLS;
    errParentAeroData.m_pdwError = &dwError;
    errParentAeroData.m_hWndParent = ::GetParent(hwnd);

    return SubclassChildWindows(hwnd, (LPARAM)&errParentAeroData);
}