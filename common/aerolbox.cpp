#include <windows.h>
#include <tchar.h>
#include "safassrt.h"
#include "aaeroint.h"
#include "aerosubc.h"
#include "aeroglss.h"
#include <gdiplus.h>

using namespace Gdiplus;

LRESULT CALLBACK ListBoxProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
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
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        if (hdc)
        {
            RECT rc;
            VERIFY(GetWindowRect(hWnd, &rc));
            VERIFY(MapWindowPoints(NULL, hWnd, (LPPOINT)&rc, 2));
            PaintControl(hWnd, hdc, &ps.rcPaint, false);
            DrawEditBorder(hWnd, pWndData);
        }
        EndPaint(hWnd, &ps);
        return 1;
    }
    break;
    // Intercept scroll messages and prevent the default handling function from drawing directly
    case WM_VSCROLL:
    case WM_HSCROLL:
    case WM_MOUSEWHEEL:
    case WM_LBUTTONDOWN:
    {
        // Lock drawing: This prevents standard scrolling from performing logical operations and thus avoids drawing on the screen.
        SendMessage(hWnd, WM_SETREDRAW, FALSE, 0);

        // Execute original handlers
        LRESULT lRet = CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

        // Unlock drawing
        SendMessage(hWnd, WM_SETREDRAW, TRUE, 0);

        // Force Aero redraw: This will trigger our WM_PAINT above, drawing the correct alpha channel.
        RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_FRAME);

        return lRet;
    }
    case WM_NCDESTROY:
    case WM_DESTROY:
        VERIFY(UnsubclassControl(hWnd, ListBoxProc, pWndData));
        break;
    }

    LRESULT lRet = CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

    switch (uMsg)
    {
    case WM_NCPAINT:
    case WM_VSCROLL:
        InvalidateRgn(hWnd, NULL, TRUE);
        VERIFY(UpdateWindow(hWnd));
        break;
    }

    return lRet;
}

BOOL AeroSubClassListBox(HWND hwnd)
{
    return AeroSubClassControl(hwnd, ListBoxProc, WD_IN_PAINT_CONTROL);
}
