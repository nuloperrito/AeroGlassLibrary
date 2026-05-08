#include <windows.h>
#include <tchar.h>
#include "safassrt.h"
#include "aaeroint.h"
#include "aerosubc.h"
#include "aeroglss.h"
#include <windowsx.h>
#include <gdiplus.h>
using namespace Gdiplus;

static void UpdateIfSelChanged(HWND hWnd, PAERO_SUBCLASS_WND_DATA pWndData)
{
    DWORD dwFirst, dwLast;
    SendMessage(hWnd, EM_GETSEL, (WPARAM)&dwFirst, (LPARAM)&dwLast);
    if (dwFirst != pWndData->m_dwSelFirst || dwLast != pWndData->m_dwSelLast)
    {
        pWndData->m_dwSelFirst = dwFirst;
        pWndData->m_dwSelLast = dwLast;
        VERIFY(InvalidateRect(hWnd, NULL, TRUE));
        VERIFY(UpdateWindow(hWnd));
    }
}

static LRESULT CALLBACK EditProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAERO_SUBCLASS_WND_DATA pWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    ASSERT(pWndData);
    ASSERT(pWndData->m_pDwmApiImpl);
    WNDPROC pOldProc = pWndData->m_oldWndProc;
    ASSERT(pOldProc);
    PAERO_SUBCLASS_WND_DATA pWndDataParent = (PAERO_SUBCLASS_WND_DATA)GetProp(GetParent(hWnd), WINDOW_DATA_STRING);

    // Check if Aero is enabled
    if (WM_DESTROY != uMsg && WM_NCDESTROY != uMsg && WM_DWMCOMPOSITIONCHANGED != uMsg && pWndDataParent && !pWndData->m_pDwmApiImpl->IsDwmCompositionEnabled())
        return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

    // Determine if the control requires the snapshot fallback method.
    TCHAR szClassName[64];
    bool bUseSnapshotMethod = false;
    if (GetClassName(hWnd, szClassName, dimof(szClassName)))
    {
        // This forces the control to draw normally and then captures the result,
        // preventing the "hollow/transparent" text issue caused by failed WM_PRINT handling.
        if (!_tcscmp(szClassName, _T("msctls_hotkey32")) ||
            !_tcscmp(szClassName, _T("RichEdit20W")) ||
            !_tcscmp(szClassName, _T("MfcEditBrowse")))
        {
            bUseSnapshotMethod = true;
        }
    }

    // Compatible with legacy asynchronous redrawing (retained just in case)
    if (pWndData->m_uiRedrawMsg == uMsg && pWndData->m_dwFlags & WD_IN_PAINT_CONTROL)
    {
        HDC hdc = GetDC(hWnd);
        if (hdc)
        {
            RECT rcClient;
            GetClientRect(hWnd, &rcClient);
            BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
            params.dwFlags = 0L;
            HDC hdcPaint = NULL;
            HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rcClient, BPBF_TOPDOWNDIB, &params, &hdcPaint);
            if (hdcPaint)
            {
                LONG_PTR dwStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
                DWORD_PTR dwSyscolorIdx = (dwStyle & WS_DISABLED || dwStyle & ES_READONLY) ? COLOR_3DFACE : COLOR_WINDOW;
                VERIFY(FillRect(hdcPaint, &rcClient, (HBRUSH)(dwSyscolorIdx + 1)));
                SendMessage(hWnd, WM_PRINTCLIENT, (WPARAM)hdcPaint, PRF_CLIENT | PRF_CHECKVISIBLE);
                VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, &rcClient));
                VERIFY(S_OK == pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
            }
            VERIFY(1 == ReleaseDC(hWnd, hdc));
            pWndData->m_dwFlags &= ~WD_IN_PAINT_CONTROL;
        }
        return 1;
    }

    switch (uMsg)
    {
    case WM_ERASEBKGND:
    {
        if (bUseSnapshotMethod)
        {
            // Revert to manual background fill; otherwise, the background is black (transparent)
            HDC hdc = (HDC)wParam;
            RECT rc;
            GetClientRect(hWnd, &rc);
            LONG_PTR dwStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
            DWORD_PTR dwSyscolorIdx = (dwStyle & WS_DISABLED) ? COLOR_3DFACE : COLOR_WINDOW;
            FillRect(hdc, &rc, (HBRUSH)(dwSyscolorIdx + 1));
            return 1; // We've already erased
        }
        else
        {
            // Absolutely prohibited to erase Edit/ComboBox, prevent flashing white light or see-through effects.
            return 1;
        }
    }

    case WM_PAINT:
    {
        if (bUseSnapshotMethod)
        {
            // These controls do not support WM_PRINTCLIENT reliably; they must be drawn to the screen (CallWindowProc),
            // then we capture the screen (BitBlt) to repair the alpha channel. 
            // This avoids flickering because HotKey/RichEdit/MfcEditBrowse does not frequently redraw the highlight like Edit does.

            // Let the original process be drawn first
            LRESULT lRes = CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

            // Fix alpha by taking screenshots
            HDC hdc = GetDC(hWnd);
            if (hdc)
            {
                RECT rcClient;
                GetClientRect(hWnd, &rcClient);
                BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
                HDC hdcPaint = NULL;
                HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rcClient, BPBF_TOPDOWNDIB, &params, &hdcPaint);

                if (hdcPaint)
                {
                    // Copy pixels from the screen
                    BitBlt(hdcPaint, 0, 0, RECTWIDTH(rcClient), RECTHEIGHT(rcClient), hdc, 0, 0, SRCCOPY);
                    // Force opaque
                    VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, &rcClient));
                    // Paste them back
                    VERIFY(S_OK == pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
                }
                ReleaseDC(hWnd, hdc);
            }
            return lRes;
        }
        else
        {
            // For standard Edit/ComboBox: Standard Edit controls support WM_PRINTCLIENT.
            // We utilize off-screen buffering for drawing, completely bypassing CallWindowProc to eliminate flickering entirely.

            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            if (hdc)
            {
                RECT rcClient;
                GetClientRect(hWnd, &rcClient);

                BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
                params.dwFlags = BPPF_ERASE;
                HDC hdcPaint = NULL;
                HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rcClient, BPBF_TOPDOWNDIB, &params, &hdcPaint);

                if (hdcPaint)
                {
                    LONG_PTR dwStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
                    DWORD_PTR dwSyscolorIdx = (dwStyle & WS_DISABLED || dwStyle & ES_READONLY) ? COLOR_3DFACE : COLOR_WINDOW;
                    FillRect(hdcPaint, &rcClient, (HBRUSH)(dwSyscolorIdx + 1));

                    // Note: Since MfcEditBrowse is now handled by bUseSnapshotMethod above,
                    // it will never reach this else block. We can keep standard handling here.
                    SendMessage(hWnd, WM_PRINTCLIENT, (WPARAM)hdcPaint, PRF_CLIENT | PRF_CHECKVISIBLE);

                    // Fix the Alpha
                    VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, &rcClient));
                    VERIFY(S_OK == pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
                }
            }
            EndPaint(hWnd, &ps);
            return 0; // We have taken over and will not invoke the original process
        }
    }
    break;

    case WM_KEYDOWN:
    {
        LONG_PTR dwStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
        if (dwStyle & WS_VSCROLL || dwStyle & ES_MULTILINE)
        {
            if (!(pWndData->m_dwFlags & WD_CARET_HIDDEN))
            {
                HideCaret(hWnd);
                pWndData->m_dwFlags |= WD_CARET_HIDDEN;
            }
        }
    }
    break;
    case WM_KEYUP:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_MOUSELEAVE:
    {
        LONG_PTR dwStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
        if (dwStyle & WS_VSCROLL || dwStyle & ES_MULTILINE)
        {
            if (pWndData->m_dwFlags & WD_CARET_HIDDEN)
            {
                ShowCaret(hWnd);
                pWndData->m_dwFlags &= ~WD_CARET_HIDDEN;
            }
            UpdateIfSelChanged(hWnd, pWndData);
        }
    }
    break;
    case WM_NCPAINT:
    {
        LRESULT lRes = 0;
        lRes = CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
        DrawEditBorder(hWnd, pWndData);
        return lRes;
    }
    case WM_NCDESTROY:
    case WM_DESTROY:
        VERIFY(UnsubclassControl(hWnd, EditProc, pWndData));
        break;
    }

    return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
}

BOOL AeroSubClassEdit(HWND hwnd)
{
    return AeroSubClassControl(hwnd, EditProc, WD_IN_PAINT_CONTROL);
}