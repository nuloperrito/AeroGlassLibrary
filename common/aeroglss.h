#ifndef AEROGLAS_H__
#define AEROGLAS_H__

#include <specstrings.h>

#if _MSC_VER<1400
#include <sal.h>
#endif // _MSC_VER<1400

#define TMSCHEMA_H 
#include <windows.h>
#include <Uxtheme.h>
#include <vssym32.h>
#include <vfw.h>
#include <gdiplus.h>

class CDwmApiImpl
{
private:
    HINSTANCE m_hDwmApiLib;
    BOOL IsInitialized(void);

public:
    CDwmApiImpl(void);
    ~CDwmApiImpl(void);
    BOOL Initialize(void);
    HRESULT DwmExtendFrameIntoClientArea(HWND hWnd, const MARGINS* pMarInset);
    BOOL IsDwmCompositionEnabled(void);
    HRESULT DwmEnableComposition(UINT uCompositionAction);
};

class CUxThemeAeroImpl
{
private:
    HINSTANCE m_hUxThemeLib;
    BOOL IsInitialized(void);

public:
    CUxThemeAeroImpl(void);
    BOOL Initialize(void);
    ~CUxThemeAeroImpl(void);
    HRESULT BufferedPaintInit(void);
    HRESULT BufferedPaintUnInit(void);
    HTHEME OpenThemeData(HWND hwnd, LPCWSTR pszClassList);
    BOOL DetermineGlowSize(int* piSize, LPCWSTR pszClassIdList = NULL);
    HRESULT CloseThemeData(HTHEME hTheme);
    HPAINTBUFFER BeginBufferedPaint(HDC hdcTarget, const RECT* prcTarget, BP_BUFFERFORMAT dwFormat, BP_PAINTPARAMS* pPaintParams, HDC* phdc);
    HRESULT EndBufferedPaint(HPAINTBUFFER hBufferedPaint, BOOL fUpdateTarget);
    HRESULT DrawThemeTextEx(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText, int cchText, DWORD dwTextFlags, LPRECT pRect, const DTTOPTS* pOptions);
    HRESULT GetThemeInt(HTHEME hTheme, int iPartId, int iStateId, int iPropId, int* piVal);
    HRESULT GetThemeSysFont(HTHEME hTheme, int iFontId, LOGFONTW* plf);
    HRESULT BufferedPaintSetAlpha(HPAINTBUFFER hBufferedPaint, const RECT* prc, BYTE alpha);
    HRESULT BufferedPaintMakeOpaque_(HPAINTBUFFER hBufferedPaint, const RECT* prc);
    HRESULT DrawThemeBackground(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, const RECT* pRect, const RECT* pClipRect);
    HRESULT GetThemeBackgroundContentRect(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT pBoundingRect, LPRECT pContentRect);
    HRESULT GetThemeBackgroundExtent(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT pContentRect, LPRECT pExtentRect);
    HRESULT GetThemeBitmap(HTHEME hTheme, int iPartId, int iStateId, int iPropId, ULONG dwFlags, HBITMAP* phBitmap);
    HRESULT DrawThemeParentBackground(HWND hwnd, HDC hdc, const RECT* prc);
    BOOL IsThemeBackgroundPartiallyTransparent(HTHEME hTheme, int iPartId, int iStateId);
    HRESULT DrawThemeText(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText, int iCharCount, DWORD dwTextFlags, DWORD dwTextFlags2, LPCRECT pRect);
    HRESULT GetThemeColor(HTHEME hTheme, int iPartId, int iStateId, int iPropId, COLORREF* pColor);
    HRESULT GetThemePartSize(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT prc, THEMESIZE eSize, SIZE* psz);
    HRESULT GetThemePosition(HTHEME hTheme, int iPartId, int iStateId, int iPropId, POINT* pPoint);
    HRESULT GetThemeMargins(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, int iPropId, LPRECT prc, MARGINS* pMargins);
    HRESULT GetThemeMetric(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, int iPropId, int* piVal);
    HRESULT GetThemeRect(HTHEME hTheme, int iPartId, int iStateId, int iPropId, LPRECT pRect);
};

class CAviFileImpl
{
private:
    HINSTANCE m_hLib;
    BOOL IsInitialized(void);

public:
    CAviFileImpl(void);
    ~CAviFileImpl(void);
    BOOL Initialize(void);

    LONG AVIStreamSampleToTime(PAVISTREAM pavi, LONG lSample);
    ULONG AVIStreamRelease(PAVISTREAM pavi);
    LPVOID AVIStreamGetFrame(PGETFRAME pg, LONG lPos);
    HRESULT AVIStreamInfoW(PAVISTREAM pavi, AVISTREAMINFOW* psi, LONG lSize);
    HRESULT AVIStreamStart(PAVISTREAM pavi);
    HRESULT AVIStreamOpenFromFileW(PAVISTREAM* ppavi, LPCWSTR szFile, DWORD fccType, LONG lParam, UINT mode, CLSID* pclsidHandler);
    HRESULT AVIStreamGetFrameClose(PGETFRAME pg);
    LONG AVIStreamLength(PAVISTREAM pavi);
    void AVIFileInit(void);
    PGETFRAME AVIStreamGetFrameOpen(PAVISTREAM pavi, LPBITMAPINFOHEADER lpbiWanted);
    void AVIFileExit(void);
};

class CMsVfwImpl
{
private:
    HINSTANCE m_hLib;
    BOOL IsInitialized(void);

public:
    CMsVfwImpl(void);
    ~CMsVfwImpl(void);
    BOOL Initialize(void);

    BOOL DrawDibDraw(HDRAWDIB hdd, HDC hdc, int xDst, int yDst, int dxDst, int dyDst, LPBITMAPINFOHEADER lpbi, LPVOID lpBits, int xSrc, int ySrc, int dxSrc, int dySrc, UINT wFlags);
    BOOL DrawDibClose(HDRAWDIB hdd);
    HDRAWDIB DrawDibOpen(void);
};

using namespace Gdiplus;
class CGdiPlusImpl
{
private:
    HINSTANCE m_hLib;
    BOOL IsInitialized(void);

public:
    CGdiPlusImpl(void);
    ~CGdiPlusImpl(void);
    BOOL Initialize(void);

    GpStatus GdipDrawPolygonI(GpGraphics* graphics, GpPen* pen, const Point* points, INT count);
    GpStatus GdipCreateSolidFill(ARGB color, GpSolidFill** brush);
    GpStatus GdipSetPenDashStyle(GpPen* pen, GpDashStyle dashStyle);
    GpStatus GdipCloneBrush(GpBrush* brush, GpBrush** cloneBrush);
    GpStatus GdipFillRectangleI(GpGraphics* graphics, GpBrush* brush, INT x, INT y, INT width, INT height);
    GpStatus GdipDrawLineI(GpGraphics* graphics, GpPen* pen, INT x1, INT y1, INT x2, INT y2);
    GpStatus GdipCreateBitmapFromHICON(HICON hicon, GpBitmap** bitmap);
    GpStatus GdipDrawRectangleI(GpGraphics* graphics, GpPen* pen, INT x, INT y, INT width, INT height);
    GpStatus GdipDeletePen(GpPen* pen);
    GpStatus GdipCreatePen1(ARGB color, REAL width, GpUnit unit, GpPen** pen);
    GpStatus GdipGetImageHeight(GpImage* image, UINT* height);
    GpStatus GdipCloneImage(GpImage* image, GpImage** cloneImage);
    GpStatus GdipDeleteBrush(GpBrush* brush);
    void* GdipAlloc(size_t size);
    void GdipFree(void* ptr);
    GpStatus GdipCreateBitmapFromHBITMAP(HBITMAP hbm, HPALETTE hpal, GpBitmap** bitmap);
    GpStatus GdipDisposeImage(GpImage* image);
    GpStatus GdipBitmapSetPixel(GpBitmap* bitmap, INT x, INT y, ARGB color);
    GpStatus GdipDrawCachedBitmap(GpGraphics* graphics, GpCachedBitmap* cachedBitmap, INT x, INT y);
    GpStatus GdipCloneBitmapAreaI(INT x, INT y, INT width, INT height, PixelFormat format, GpBitmap* srcBitmap, GpBitmap** dstBitmap);
    GpStatus GdipCreateCachedBitmap(GpBitmap* bitmap, GpGraphics* graphics, GpCachedBitmap** cachedBitmap);
    GpStatus GdipCreateFromHDC(HDC hdc, GpGraphics** graphics);
    GpStatus GdipBitmapGetPixel(GpBitmap* bitmap, INT x, INT y, ARGB* color);
    GpStatus GdipDeleteGraphics(GpGraphics* graphics);
    GpStatus GdipGetImageWidth(GpImage* image, UINT* width);
    GpStatus GdipDeleteCachedBitmap(GpCachedBitmap* cachedBitmap);
};

/// macros stolen from dwmapi.h:
#ifndef DWM_EC_DISABLECOMPOSITION
#define DWM_EC_DISABLECOMPOSITION 0
#endif /// DWM_EC_DISABLECOMPOSITION

#ifndef DWM_EC_ENABLECOMPOSITION
#define DWM_EC_ENABLECOMPOSITION 1
#endif /// DWM_EC_ENABLECOMPOSITION

#endif /// AEROGLAS_H__