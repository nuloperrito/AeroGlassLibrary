#ifndef AAEROINT_H__
#define AAEROINT_H__

#include <windows.h>
#include <tchar.h>
#include <gdiplus.h>
#include "aeroglss.h"

using namespace Gdiplus;


/// 
/// internal data types, functions and macros for autoaero implementation
/// 

class CDwmApiImpl;
class CUxThemeAeroImpl;

typedef struct tagAERO_SUBCLASS_WND_DATA
{
    DWORD m_dwFlags;
    WNDPROC m_oldWndProc;

    CDwmApiImpl *m_pDwmApiImpl;
    CUxThemeAeroImpl *m_pUxTheme;
    CGdiPlusImpl* m_pGdiPlus;
    CAviFileImpl* m_pAviFile;
    CMsVfwImpl* m_pMsVfw;

    UINT m_uiRedrawMsg;
    union
    {
        DWORD m_dwSelFirst;
        int m_iCurrentSliderPos;
    };
    DWORD m_dwSelLast;
    LPVOID m_pParam;
}
AERO_SUBCLASS_WND_DATA, *PAERO_SUBCLASS_WND_DATA;

typedef struct tagERROR_PARENT_AERO_SUBCLASS_WND_DATA
{
    PDWORD m_pdwError;
    DWORD m_dwFlags;
    HWND m_hWndParent;
    PAERO_SUBCLASS_WND_DATA m_pWndParentAeroData;
}
ERROR_PARENT_AERO_SUBCLASS_WND_DATA, *PERROR_PARENT_AERO_SUBCLASS_WND_DATA;

class CLocalFreeData
{
    LPVOID m_lpData;

    public:
        CLocalFreeData(LPVOID lpData) : m_lpData(lpData) {}

        ~CLocalFreeData(void)
        {
            DWORD dwLastError = GetLastError();
            VERIFY(!LocalFree(m_lpData));
           SetLastError(dwLastError);
        }
        void Clear(void)
        {
            m_lpData = NULL;
        }
};

void DrawFocusRect(LPRECT prcFocus, HDC hdcPaint, CGdiPlusImpl* pGdi);
void DrawRect(LPRECT prc, HDC hdcPaint, DashStyle dashStyle, Color clr, REAL width, CGdiPlusImpl* pGdi);
void FillRect(LPRECT prc, HDC hdcPaint, Color clr, CGdiPlusImpl* pGdi);
void DrawPolygon(const Point* points, IN INT count, HDC hdcPaint, DashStyle dashStyle, Color clr, REAL width, CGdiPlusImpl* pGdi);
void DrawLine(const Point& pt1, const Point& pt2, HDC hdcPaint, DashStyle dashStyle, Color clr, REAL width, CGdiPlusImpl* pGdi);
void Draw1PixelSolidLine(Point pt1, Point pt2, HDC hdcPaint, Color col, CGdiPlusImpl* pGdi);
void DrawSolidWndRectOnParent(HWND hWnd, Color clr, CGdiPlusImpl* pGdi);

#define WINDOW_DATA_STRING _T("AeroAutoSubclass")

#ifndef RECTWIDTH
#define RECTWIDTH(rc)   ((rc).right-(rc).left)
#endif

#ifndef RECTHEIGHT
#define RECTHEIGHT(rc)  ((rc).bottom-(rc).top)
#endif

#define WD_IN_PAINT_CONTROL   0x1
#define WD_DRAW_BORDER        0x2 
#define WD_RETURN_BLACK_BRUSH 0x4
#define WD_RETURN_WHITE_BRUSH 0x8
#define WD_PLAY               0x10
#define WD_NO_FRAME_EXTEND    0x20
#define WD_CARET_HIDDEN       0x40
#define WD_AVI_INIT_DONE      0x80


#ifndef dimof
#define dimof(a) (sizeof(a)/sizeof(a[0]))
#endif ///  dimof

#ifndef WM_DWMCOMPOSITIONCHANGED         
#define WM_DWMCOMPOSITIONCHANGED        0x031E
#endif /// WM_DWMCOMPOSITIONCHANGED         

LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL AeroSubClassChild(HWND hwnd, WNDPROC pWndProc, DWORD dwAddFlags, PAERO_SUBCLASS_WND_DATA pWndParentAeroData);
BOOL UnsubclassControl(HWND hWnd, WNDPROC Proc, PAERO_SUBCLASS_WND_DATA pWndData);
int GetStateFromBtnState(LONG_PTR dwStyle, BOOL bHot, BOOL bFocus, LRESULT dwCheckState, int iPartId, BOOL bHasMouseCapture);
BOOL AeroSubClassControl(HWND hwnd, WNDPROC pWndProc, DWORD dwAddFlags);
void PaintControl(HWND hWnd, HDC hdc, RECT* prc, bool bDrawBorder);
BOOL PaintBufferedRect(HDC hdc, LPRECT lprc, CUxThemeAeroImpl *pUx);

#ifdef _DEBUG
#ifndef TRACE 
void __cdecl TRACE(LPCTSTR lpszFormat, ...);
#endif // TRACE
#endif // _DEBUG

void ScreenToClient(HWND hWnd, LPRECT lprc);
void ClientToScreen(HWND hWnd, LPRECT lprc);
void DrawEditBorder(HWND hWnd, PAERO_SUBCLASS_WND_DATA pWndData);
BOOL GetEditBorderColor(HWND hWnd, CUxThemeAeroImpl *pUxTheme, COLORREF *pClr);


#endif // AAEROINT_H__
