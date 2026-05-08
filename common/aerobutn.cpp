#include <windows.h>
#include <tchar.h>
#include "safassrt.h"
#include "aaeroint.h"
#include "aerosubc.h"
#include "aeroglss.h"
#include <gdiplus.h>

using namespace Gdiplus;

static LRESULT CALLBACK ButtonProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAERO_SUBCLASS_WND_DATA pWndData = (PAERO_SUBCLASS_WND_DATA)GetProp(hWnd, WINDOW_DATA_STRING);
    ASSERT(pWndData);
    ASSERT(pWndData->m_pDwmApiImpl);
    ASSERT(pWndData->m_pGdiPlus);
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
            LONG_PTR dwStyle = GetWindowLongPtr(hWnd, GWL_STYLE);
            LONG_PTR dwButtonStyle = LOWORD(dwStyle);
            LONG_PTR dwButtonType = dwButtonStyle & 0xF;

            BOOL bIsPushLike = (dwStyle & BS_PUSHLIKE) == BS_PUSHLIKE;
            BOOL bIsPushButton = (dwButtonType == BS_PUSHBUTTON) || (dwButtonType == BS_DEFPUSHBUTTON);

            RECT rcClient;
            VERIFY(GetClientRect(hWnd, &rcClient));

            if ((dwButtonType & BS_GROUPBOX) == BS_GROUPBOX)
            {
                HTHEME hTheme = pWndData->m_pUxTheme->OpenThemeData(hWnd, L"Button");
                if (hTheme)
                {
                    HDC hdcPaint = NULL;
                    BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
                    params.dwFlags = BPPF_ERASE;

                    RECT rcExclusion = rcClient;
                    params.prcExclude = &rcExclusion;

                    HFONT hFontOld = (HFONT)SendMessage(hWnd, WM_GETFONT, 0L, NULL);
                    if (hFontOld)
                        hFontOld = (HFONT)SelectObject(hdc, hFontOld);

                    RECT rcDraw = rcClient;
                    DWORD dwFlags = DT_SINGLELINE;
                    DrawTextW(hdc, L"A", -1, &rcDraw, dwFlags | DT_CALCRECT);

                    if (hFontOld)
                    {
                        SelectObject(hdc, hFontOld);
                        hFontOld = NULL;
                    }

                    VERIFY(InflateRect(&rcExclusion, -1, -1 * RECTHEIGHT(rcDraw)));

                    HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rcClient, BPBF_TOPDOWNDIB,
                        &params, &hdcPaint);
                    if (hdcPaint)
                    {
                        hFontOld = (HFONT)SendMessage(hWnd, WM_GETFONT, 0L, NULL);
                        if (hFontOld)
                            hFontOld = (HFONT)SelectObject(hdcPaint, hFontOld);

                        VERIFY(PatBlt(hdcPaint, 0, 0, RECTWIDTH(rcClient), RECTHEIGHT(rcClient), BLACKNESS));
                        VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintSetAlpha(hBufferedPaint, &ps.rcPaint, 0x00));

                        int iState = GBS_NORMAL;
                        if (dwStyle & WS_DISABLED) iState = GBS_DISABLED;

                        DTTOPTS DttOpts = { sizeof(DTTOPTS) };
                        DttOpts.dwFlags = DTT_COMPOSITED;
                        DttOpts.crText = RGB(255, 255, 255);
                        DttOpts.dwFlags |= DTT_GLOWSIZE;
                        DttOpts.iGlowSize = 12;
                        VERIFY(pWndData->m_pUxTheme->DetermineGlowSize(&DttOpts.iGlowSize));

                        COLORREF cr = RGB(0x00, 0x00, 0x00);
                        VERIFY(GetEditBorderColor(hWnd, pWndData->m_pUxTheme, &cr));
                        cr |= 0xff000000;

                        GpPen* myPen = NULL;
                        if (Ok == pWndData->m_pGdiPlus->GdipCreatePen1(Color(cr).GetValue(), 1.0f, UnitWorld, &myPen))
                        {
                            GpGraphics* myGraphics = NULL;
                            if (Ok == pWndData->m_pGdiPlus->GdipCreateFromHDC(hdcPaint, &myGraphics))
                            {
                                int iY = RECTHEIGHT(rcDraw) / 2;
                                pWndData->m_pGdiPlus->GdipDrawRectangleI(myGraphics, myPen, 
                                    (INT)rcClient.left, (INT)rcClient.top + iY,
                                    (INT)RECTWIDTH(rcClient) - 1, (INT)RECTHEIGHT(rcClient) - iY - 1);
                                
                                pWndData->m_pGdiPlus->GdipDeleteGraphics(myGraphics);
                            }
                            pWndData->m_pGdiPlus->GdipDeletePen(myPen);
                        }

                        int iLen = GetWindowTextLength(hWnd);
                        if (iLen)
                        {
                            iLen += 5;
                            LPWSTR szText = (LPWSTR)LocalAlloc(LPTR, sizeof(WCHAR) * iLen);
                            if (szText)
                            {
                                iLen = GetWindowTextW(hWnd, szText, iLen);
                                if (iLen)
                                {
                                    int iX = RECTWIDTH(rcDraw);
                                    rcDraw = rcClient;
                                    rcDraw.left += iX;
                                    DrawTextW(hdcPaint, szText, -1, &rcDraw, dwFlags | DT_CALCRECT);
                                    VERIFY(PatBlt(hdcPaint, rcDraw.left, rcDraw.top, RECTWIDTH(rcDraw) + 3, RECTHEIGHT(rcDraw), BLACKNESS));
                                    rcDraw.left++;
                                    rcDraw.right++;

                                    VERIFY(S_OK == pWndData->m_pUxTheme->DrawThemeTextEx(hTheme, hdcPaint, BP_GROUPBOX, iState, szText, -1,
                                        dwFlags, &rcDraw, &DttOpts));
                                }
                                VERIFY(!LocalFree(szText));
                            }
                        }

                        if (hFontOld) SelectObject(hdcPaint, hFontOld);
                        VERIFY(S_OK == pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
                    }
                    VERIFY(S_OK == pWndData->m_pUxTheme->CloseThemeData(hTheme));
                }
            }
            else if (bIsPushButton || bIsPushLike)
            {
                HTHEME hTheme = pWndData->m_pUxTheme->OpenThemeData(hWnd, L"Button");
                if (hTheme)
                {
                    HDC hdcPaint = NULL;
                    BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
                    params.dwFlags = BPPF_ERASE;
                    HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rcClient, BPBF_TOPDOWNDIB, &params, &hdcPaint);
                    if (hdcPaint)
                    {
                        VERIFY(PatBlt(hdcPaint, 0, 0, RECTWIDTH(rcClient), RECTHEIGHT(rcClient), BLACKNESS));
                        VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintSetAlpha(hBufferedPaint, &ps.rcPaint, 0x00));

                        int iState = PBS_NORMAL;
                        BOOL bDisabled = (dwStyle & WS_DISABLED);
                        BOOL bHot = FALSE;
                        BOOL bPressed = FALSE;
                        BOOL bFocused = (GetFocus() == hWnd);
                        BOOL bDefaulted = (dwButtonStyle == BS_DEFPUSHBUTTON);

                        POINT pt;
                        GetCursorPos(&pt);
                        ScreenToClient(hWnd, &pt);
                        if (PtInRect(&rcClient, pt)) bHot = TRUE;
                        if (SendMessage(hWnd, BM_GETSTATE, 0, 0) & BST_PUSHED) bPressed = TRUE;

                        LRESULT lCheckState = SendMessage(hWnd, BM_GETCHECK, 0, 0);

                        if (bDisabled)
                        {
                            iState = PBS_DISABLED;
                        }
                        else
                        {
                            if (bIsPushLike && (lCheckState == BST_CHECKED))
                            {
                                iState = PBS_PRESSED;
                            }
                            else if (bPressed)
                            {
                                iState = PBS_PRESSED;
                            }
                            else if (bHot)
                            {
                                iState = PBS_HOT;
                            }
                            else if (bDefaulted)
                            {
                                iState = PBS_DEFAULTED;
                            }
                        }

                        VERIFY(S_OK == pWndData->m_pUxTheme->DrawThemeBackground(hTheme, hdcPaint, BP_PUSHBUTTON, iState, &rcClient, NULL));

                        BOOL bHasIcon = (dwStyle & BS_ICON);
                        HICON hIcon = bHasIcon ? (HICON)SendMessage(hWnd, BM_GETIMAGE, IMAGE_ICON, 0) : NULL;

                        if (hIcon)
                        {
                            ICONINFO ii = { 0 };
                            int cxIcon = 16;
                            int cyIcon = 16;

                            if (GetIconInfo(hIcon, &ii))
                            {
                                BITMAP bmp;
                                if (GetObject(ii.hbmColor, sizeof(bmp), &bmp))
                                {
                                    cxIcon = bmp.bmWidth;
                                    cyIcon = bmp.bmHeight;
                                }
                                DeleteObject(ii.hbmColor);
                                DeleteObject(ii.hbmMask);
                            }

                            int x = (RECTWIDTH(rcClient) - cxIcon) / 2;
                            int y = (RECTHEIGHT(rcClient) - cyIcon) / 2;

                            DrawIconEx(hdcPaint, x, y, hIcon, cxIcon, cyIcon, 0, NULL, DI_NORMAL);

                            RECT rcIcon = { x, y, x + cxIcon, y + cyIcon };
                            VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, &rcIcon));
                        }
                        else
                        {
                            RECT rcContent = rcClient;
                            pWndData->m_pUxTheme->GetThemeBackgroundContentRect(hTheme, hdcPaint, BP_PUSHBUTTON, iState, &rcClient, &rcContent);

                            DTTOPTS DttOpts = { sizeof(DTTOPTS) };
                            DttOpts.dwFlags = DTT_COMPOSITED | DTT_GLOWSIZE;
                            DttOpts.iGlowSize = 12;
                            pWndData->m_pUxTheme->DetermineGlowSize(&DttOpts.iGlowSize);

                            COLORREF crText;
                            if (SUCCEEDED(pWndData->m_pUxTheme->GetThemeColor(hTheme, BP_PUSHBUTTON, iState, TMT_TEXTCOLOR, &crText)))
                            {
                                DttOpts.dwFlags |= DTT_TEXTCOLOR;
                                DttOpts.crText = crText;
                            }

                            HFONT hFontOld = (HFONT)SendMessage(hWnd, WM_GETFONT, 0L, NULL);
                            if (hFontOld) hFontOld = (HFONT)SelectObject(hdcPaint, hFontOld);

                            int iLen = GetWindowTextLength(hWnd);
                            if (iLen > 0)
                            {
                                iLen += 5;
                                LPWSTR szText = (LPWSTR)LocalAlloc(LPTR, sizeof(WCHAR) * iLen);
                                if (szText)
                                {
                                    GetWindowTextW(hWnd, szText, iLen);

                                    DWORD dwFlags = DT_SINGLELINE | DT_CENTER | DT_VCENTER;
                                    pWndData->m_pUxTheme->DrawThemeTextEx(hTheme, hdcPaint, BP_PUSHBUTTON, iState,
                                        szText, -1, dwFlags, &rcContent, &DttOpts);

                                    pWndData->m_pUxTheme->BufferedPaintMakeOpaque_(hBufferedPaint, &rcContent);

                                    if (bFocused)
                                    {
                                        RECT rcFocus = rcContent;
                                        InflateRect(&rcFocus, -3, -3);
                                        DrawFocusRect(&rcFocus, hdcPaint, pWndData->m_pGdiPlus);
                                    }
                                    LocalFree(szText);
                                }
                            }
                            if (hFontOld) SelectObject(hdcPaint, hFontOld);
                        }

                        VERIFY(S_OK == pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
                    }
                    VERIFY(S_OK == pWndData->m_pUxTheme->CloseThemeData(hTheme));
                }
            }
            else if (dwButtonType == BS_CHECKBOX || dwButtonType == BS_AUTOCHECKBOX ||
                dwButtonType == BS_3STATE || dwButtonType == BS_AUTO3STATE ||
                dwButtonType == BS_RADIOBUTTON || dwButtonType == BS_AUTORADIOBUTTON)
            {
                HTHEME hTheme = pWndData->m_pUxTheme->OpenThemeData(hWnd, L"Button");
                if (hTheme)
                {
                    HDC hdcPaint = NULL;
                    BP_PAINTPARAMS params = { sizeof(BP_PAINTPARAMS) };
                    params.dwFlags = BPPF_ERASE;
                    HPAINTBUFFER hBufferedPaint = pWndData->m_pUxTheme->BeginBufferedPaint(hdc, &rcClient, BPBF_TOPDOWNDIB, &params, &hdcPaint);
                    if (hdcPaint)
                    {
                        VERIFY(PatBlt(hdcPaint, 0, 0, RECTWIDTH(rcClient), RECTHEIGHT(rcClient), BLACKNESS));
                        VERIFY(S_OK == pWndData->m_pUxTheme->BufferedPaintSetAlpha(hBufferedPaint, &ps.rcPaint, 0x00));

                        int iPartId = (dwButtonType == BS_RADIOBUTTON || dwButtonType == BS_AUTORADIOBUTTON) ? BP_RADIOBUTTON : BP_CHECKBOX;

                        LRESULT dwCheckState = SendMessage(hWnd, BM_GETCHECK, 0, NULL);
                        POINT pt; GetCursorPos(&pt); ScreenToClient(hWnd, &pt);
                        BOOL bHot = PtInRect(&rcClient, pt);
                        BOOL bFocus = (GetFocus() == hWnd);

                        int iState = GetStateFromBtnState(dwStyle, bHot, bFocus, dwCheckState, iPartId, FALSE);

                        SIZE sizePart = { 13, 13 };
                        pWndData->m_pUxTheme->GetThemePartSize(hTheme, hdcPaint, iPartId, iState, NULL, TS_TRUE, &sizePart);

                        RECT rcIcon = rcClient;
                        rcIcon.right = rcIcon.left + sizePart.cx;
                        rcIcon.top = rcClient.top + (RECTHEIGHT(rcClient) - sizePart.cy) / 2;
                        rcIcon.bottom = rcIcon.top + sizePart.cy;

                        if (dwStyle & BS_CENTER) { }

                        pWndData->m_pUxTheme->DrawThemeBackground(hTheme, hdcPaint, iPartId, iState, &rcIcon, NULL);

                        RECT rcText = rcClient;
                        rcText.left += sizePart.cx + 4;

                        DTTOPTS DttOpts = { sizeof(DTTOPTS) };
                        DttOpts.dwFlags = DTT_COMPOSITED | DTT_GLOWSIZE;
                        DttOpts.crText = RGB(255, 255, 255);
                        DttOpts.iGlowSize = 12;
                        pWndData->m_pUxTheme->DetermineGlowSize(&DttOpts.iGlowSize);

                        HFONT hFontOld = (HFONT)SendMessage(hWnd, WM_GETFONT, 0L, NULL);
                        if (hFontOld) hFontOld = (HFONT)SelectObject(hdcPaint, hFontOld);

                        int iLen = GetWindowTextLength(hWnd);
                        if (iLen)
                        {
                            iLen += 5;
                            LPWSTR szText = (LPWSTR)LocalAlloc(LPTR, sizeof(WCHAR) * iLen);
                            if (szText)
                            {
                                GetWindowTextW(hWnd, szText, iLen);
                                pWndData->m_pUxTheme->DrawThemeTextEx(hTheme, hdcPaint, iPartId, iState, szText, -1, DT_SINGLELINE | DT_VCENTER | DT_LEFT, &rcText, &DttOpts);
                                LocalFree(szText);
                            }
                        }
                        if (hFontOld) SelectObject(hdcPaint, hFontOld);

                        VERIFY(S_OK == pWndData->m_pUxTheme->EndBufferedPaint(hBufferedPaint, TRUE));
                    }
                    VERIFY(S_OK == pWndData->m_pUxTheme->CloseThemeData(hTheme));
                }
            }
            else
            {
                PaintControl(hWnd, hdc, &ps.rcPaint, (pWndData->m_dwFlags & WD_DRAW_BORDER) != 0);
            }
        }

        EndPaint(hWnd, &ps);
        return 1;
    }
    break;
    case WM_SETTEXT:
    {
        // Lock Redraw: Tells the standard button control "not" to attempt to draw itself when updating text
        // which prevents it from using GDI to corrupt our alpha channel.
        SendMessage(hWnd, WM_SETREDRAW, FALSE, 0);

        // Call the original Windows program to update the internal text buffer.
        LRESULT lRet = CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);

        // Unlock Redraw
        SendMessage(hWnd, WM_SETREDRAW, TRUE, 0);

        // Force redraw: This will trigger WM_PAINT, allowing our Aero drawing code to take over.
        // Use asynchronous updating instead of syncrhonous RedrawWindow.
        InvalidateRect(hWnd, NULL, TRUE);
        
        return lRet;
    }
    case WM_DESTROY:
    case WM_NCDESTROY:
        VERIFY(UnsubclassControl(hWnd, ButtonProc, pWndData));
        break;
    }

    return CallWindowProc(pOldProc, hWnd, uMsg, wParam, lParam);
}

BOOL AeroSubClassButton(HWND hwnd)
{
    return AeroSubClassControl(hwnd, ButtonProc, WD_IN_PAINT_CONTROL);
}
