#include "aeroglss.h"
#include "safassrt.h"

// ============================================================================
// CDwmApiImpl
// ============================================================================
typedef HRESULT(__stdcall* DWM_EXTEND_FRAME_INTO_CLIENT_AREA)(HWND, const MARGINS*);
typedef HRESULT(__stdcall* DWM_IS_COMPOSITION_ENABLED)(BOOL* pfEnabled);
typedef HRESULT(__stdcall* DWM_ENABLE_COMPOSITION)(UINT uCompositionAction);

CDwmApiImpl::CDwmApiImpl(void) : m_hDwmApiLib(NULL) {}

BOOL CDwmApiImpl::Initialize(void)
{
    if (m_hDwmApiLib) { SetLastError(ERROR_ALREADY_INITIALIZED); return FALSE; }
    m_hDwmApiLib = LoadLibraryW(L"dwmapi.dll");
    return IsInitialized();
}

BOOL CDwmApiImpl::IsInitialized(void) { return (NULL != m_hDwmApiLib); }

CDwmApiImpl::~CDwmApiImpl(void)
{
    if (IsInitialized()) { VERIFY(FreeLibrary(m_hDwmApiLib)); m_hDwmApiLib = NULL; }
}

HRESULT CDwmApiImpl::DwmExtendFrameIntoClientArea(HWND hWnd, const MARGINS* pMarInset)
{
    if (!IsInitialized()) return OLE_E_BLANK;
    auto pfn = (DWM_EXTEND_FRAME_INTO_CLIENT_AREA)GetProcAddress(m_hDwmApiLib, "DwmExtendFrameIntoClientArea");
    return pfn ? pfn(hWnd, pMarInset) : HRESULT_FROM_WIN32(GetLastError());
}

BOOL CDwmApiImpl::IsDwmCompositionEnabled(void)
{
    if (!IsInitialized()) { SetLastError((DWORD)OLE_E_BLANK); return FALSE; }
    auto pfn = (DWM_IS_COMPOSITION_ENABLED)GetProcAddress(m_hDwmApiLib, "DwmIsCompositionEnabled");
    if (!pfn) return FALSE;
    BOOL bEnabled = FALSE;
    return SUCCEEDED(pfn(&bEnabled)) && bEnabled;
}

HRESULT CDwmApiImpl::DwmEnableComposition(UINT uCompositionAction)
{
    if (!IsInitialized()) { SetLastError((DWORD)OLE_E_BLANK); return 0; }
    auto pfn = (DWM_ENABLE_COMPOSITION)GetProcAddress(m_hDwmApiLib, "DwmEnableComposition");
    return pfn ? pfn(uCompositionAction) : HRESULT_FROM_WIN32(GetLastError());
}

// ============================================================================
// CUxThemeAeroImpl
// ============================================================================
typedef HRESULT(__stdcall* BUFFERED_PAINT_INIT)(VOID);
typedef HTHEME(__stdcall* OPEN_THEME_DATA)(HWND hwnd, LPCWSTR pszClassList);
typedef HRESULT(__stdcall* CLOSE_THEME_DATA)(HTHEME hTheme);
typedef HPAINTBUFFER(__stdcall* BEGIN_BUFFERED_PAINT)(HDC hdcTarget, const RECT* prcTarget, BP_BUFFERFORMAT dwFormat, BP_PAINTPARAMS* pPaintParams, HDC* phdc);
typedef HRESULT(__stdcall* END_BUFFERED_PAINT)(HPAINTBUFFER hBufferedPaint, BOOL fUpdateTarget);
typedef HRESULT(__stdcall* DRAW_THEME_TEXT_EX)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText, int cchText, DWORD dwTextFlags, LPRECT pRect, const DTTOPTS* pOptions);
typedef HRESULT(__stdcall* GET_THEME_INT)(HTHEME hTheme, int iPartId, int iStateId, int iPropId, int* piVal);
typedef HRESULT(__stdcall* GET_THEME_SYS_FONT)(HTHEME hTheme, int iFontId, LOGFONTW* plf);
typedef HRESULT(__stdcall* BUFFERED_PAINT_SET_ALPHA)(HPAINTBUFFER hBufferedPaint, const RECT* prc, BYTE alpha);
typedef HRESULT(__stdcall* DRAW_THEME_BACKGROUND)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, const RECT* pRect, const RECT* pClipRect);
typedef HRESULT(__stdcall* GET_THEME_BKG_CONTENT_RECT)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT pBoundingRect, LPRECT pContentRect);
typedef HRESULT(__stdcall* GET_THEME_BKG_CONTENT_EXTENT)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT pContentRect, LPRECT pExtentRect);
typedef HRESULT(__stdcall* GET_THEME_BITMAP)(HTHEME hTheme, int iPartId, int iStateId, int iPropId, ULONG dwFlags, HBITMAP* phBitmap);
typedef HRESULT(__stdcall* DRAW_THEME_PARENT_BACKGROUND)(HWND hwnd, HDC hdc, const RECT* prc);
typedef BOOL(__stdcall* IS_THEME_BACKGROUND_PARTIALLY_TRANSPARENT)(HTHEME hTheme, int iPartId, int iStateId);
typedef HRESULT(__stdcall* DRAW_THEME_TEXT)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText, int iCharCount, DWORD dwTextFlags, DWORD dwTextFlags2, LPCRECT pRect);
typedef HRESULT(__stdcall* GET_THEME_COLOR)(HTHEME hTheme, int iPartId, int iStateId, int iPropId, COLORREF* pColor);
typedef HRESULT(__stdcall* GET_THEME_PART_SIZE)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT prc, THEMESIZE eSize, SIZE* psz);
typedef HRESULT(__stdcall* GET_THEME_POSITION)(HTHEME hTheme, int iPartId, int iStateId, int iPropId, POINT* pPoint);
typedef HRESULT(__stdcall* GET_THEME_MARGINS)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, int iPropId, LPRECT prc, MARGINS* pMargins);
typedef HRESULT(__stdcall* GET_THEME_METRIC)(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, int iPropId, int* piVal);
typedef HRESULT(__stdcall* GET_THEME_RECT)(HTHEME hTheme, int iPartId, int iStateId, int iPropId, LPRECT pRect);

CUxThemeAeroImpl::CUxThemeAeroImpl(void) : m_hUxThemeLib(NULL) {}

BOOL CUxThemeAeroImpl::Initialize(void)
{
    if (m_hUxThemeLib) { SetLastError(ERROR_ALREADY_INITIALIZED); return FALSE; }
    m_hUxThemeLib = LoadLibraryW(L"uxtheme.dll");
    return IsInitialized();
}

BOOL CUxThemeAeroImpl::IsInitialized(void) { return (NULL != m_hUxThemeLib); }

CUxThemeAeroImpl::~CUxThemeAeroImpl(void)
{
    if (IsInitialized()) { VERIFY(FreeLibrary(m_hUxThemeLib)); m_hUxThemeLib = NULL; }
}

#define IMPL_UX_HR(TypeDef, FnName, ...) \
    if (!IsInitialized()) return OLE_E_BLANK; \
    TypeDef pfn = (TypeDef)GetProcAddress(m_hUxThemeLib, #FnName); \
    if (!pfn) return HRESULT_FROM_WIN32(GetLastError()); \
    return pfn(__VA_ARGS__);

#define IMPL_UX_PTR(TypeDef, FnName, ...) \
    if (!IsInitialized()) { SetLastError((DWORD)OLE_E_BLANK); return NULL; } \
    TypeDef pfn = (TypeDef)GetProcAddress(m_hUxThemeLib, #FnName); \
    if (!pfn) return NULL; \
    return pfn(__VA_ARGS__);

#define IMPL_UX_BOOL(TypeDef, FnName, ...) \
    if (!IsInitialized()) return FALSE; \
    TypeDef pfn = (TypeDef)GetProcAddress(m_hUxThemeLib, #FnName); \
    if (!pfn) return FALSE; \
    return pfn(__VA_ARGS__);

HRESULT CUxThemeAeroImpl::BufferedPaintInit(void) { IMPL_UX_HR(BUFFERED_PAINT_INIT, BufferedPaintInit) }
HRESULT CUxThemeAeroImpl::BufferedPaintUnInit(void) { IMPL_UX_HR(BUFFERED_PAINT_INIT, BufferedPaintUnInit) }
HTHEME CUxThemeAeroImpl::OpenThemeData(HWND hwnd, LPCWSTR pszClassList) { IMPL_UX_PTR(OPEN_THEME_DATA, OpenThemeData, hwnd, pszClassList) }
HRESULT CUxThemeAeroImpl::CloseThemeData(HTHEME hTheme) { IMPL_UX_HR(CLOSE_THEME_DATA, CloseThemeData, hTheme) }
HANDLE CUxThemeAeroImpl::BeginBufferedPaint(HDC hdcTarget, const RECT* prcTarget, BP_BUFFERFORMAT dwFormat, BP_PAINTPARAMS* pPaintParams, HDC* phdc) { IMPL_UX_PTR(BEGIN_BUFFERED_PAINT, BeginBufferedPaint, hdcTarget, prcTarget, dwFormat, pPaintParams, phdc) }
HRESULT CUxThemeAeroImpl::EndBufferedPaint(HPAINTBUFFER hBufferedPaint, BOOL fUpdateTarget) { IMPL_UX_HR(END_BUFFERED_PAINT, EndBufferedPaint, hBufferedPaint, fUpdateTarget) }
HRESULT CUxThemeAeroImpl::DrawThemeTextEx(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText, int cchText, DWORD dwTextFlags, LPRECT pRect, const DTTOPTS* pOptions) { IMPL_UX_HR(DRAW_THEME_TEXT_EX, DrawThemeTextEx, hTheme, hdc, iPartId, iStateId, pszText, cchText, dwTextFlags, pRect, pOptions) }
HRESULT CUxThemeAeroImpl::GetThemeInt(HTHEME hTheme, int iPartId, int iStateId, int iPropId, int* piVal) { IMPL_UX_HR(GET_THEME_INT, GetThemeInt, hTheme, iPartId, iStateId, iPropId, piVal) }
HRESULT CUxThemeAeroImpl::GetThemeSysFont(HTHEME hTheme, int iFontId, LOGFONTW* plf) { IMPL_UX_HR(GET_THEME_SYS_FONT, GetThemeSysFont, hTheme, iFontId, plf) }
HRESULT CUxThemeAeroImpl::BufferedPaintSetAlpha(HPAINTBUFFER hBufferedPaint, const RECT* prc, BYTE alpha) { IMPL_UX_HR(BUFFERED_PAINT_SET_ALPHA, BufferedPaintSetAlpha, hBufferedPaint, prc, alpha) }
HRESULT CUxThemeAeroImpl::BufferedPaintMakeOpaque_(HPAINTBUFFER hBufferedPaint, const RECT* prc) { return BufferedPaintSetAlpha(hBufferedPaint, prc, 255); }
HRESULT CUxThemeAeroImpl::DrawThemeBackground(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, const RECT* pRect, const RECT* pClipRect) { IMPL_UX_HR(DRAW_THEME_BACKGROUND, DrawThemeBackground, hTheme, hdc, iPartId, iStateId, pRect, pClipRect) }
HRESULT CUxThemeAeroImpl::GetThemeBackgroundContentRect(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT pBoundingRect, LPRECT pContentRect) { IMPL_UX_HR(GET_THEME_BKG_CONTENT_RECT, GetThemeBackgroundContentRect, hTheme, hdc, iPartId, iStateId, pBoundingRect, pContentRect) }
HRESULT CUxThemeAeroImpl::GetThemeBackgroundExtent(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT pContentRect, LPRECT pExtentRect) { IMPL_UX_HR(GET_THEME_BKG_CONTENT_EXTENT, GetThemeBackgroundExtent, hTheme, hdc, iPartId, iStateId, pContentRect, pExtentRect) }
HRESULT CUxThemeAeroImpl::GetThemeBitmap(HTHEME hTheme, int iPartId, int iStateId, int iPropId, ULONG dwFlags, HBITMAP* phBitmap) { IMPL_UX_HR(GET_THEME_BITMAP, GetThemeBitmap, hTheme, iPartId, iStateId, iPropId, dwFlags, phBitmap) }

BOOL CUxThemeAeroImpl::DetermineGlowSize(int* piSize, LPCWSTR pszClassIdList)
{
    if (!piSize) { SetLastError(ERROR_INVALID_PARAMETER); return FALSE; }
    if (!pszClassIdList) pszClassIdList = L"CompositedWindow::Window";
    HTHEME hThemeWindow = OpenThemeData(NULL, pszClassIdList);
    if (hThemeWindow != NULL) {
        VERIFY(SUCCEEDED(GetThemeInt(hThemeWindow, 0, 0, TMT_TEXTGLOWSIZE, piSize)));
        VERIFY(SUCCEEDED(CloseThemeData(hThemeWindow)));
        return TRUE;
    }
    SetLastError(ERROR_FILE_NOT_FOUND);
    return FALSE;
}

HRESULT CUxThemeAeroImpl::DrawThemeParentBackground(HWND hwnd, HDC hdc, const RECT* prc) { IMPL_UX_HR(DRAW_THEME_PARENT_BACKGROUND, DrawThemeParentBackground, hwnd, hdc, prc) }
BOOL CUxThemeAeroImpl::IsThemeBackgroundPartiallyTransparent(HTHEME hTheme, int iPartId, int iStateId) { IMPL_UX_BOOL(IS_THEME_BACKGROUND_PARTIALLY_TRANSPARENT, IsThemeBackgroundPartiallyTransparent, hTheme, iPartId, iStateId) }
HRESULT CUxThemeAeroImpl::DrawThemeText(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCWSTR pszText, int iCharCount, DWORD dwTextFlags, DWORD dwTextFlags2, LPCRECT pRect) { IMPL_UX_HR(DRAW_THEME_TEXT, DrawThemeText, hTheme, hdc, iPartId, iStateId, pszText, iCharCount, dwTextFlags, dwTextFlags2, pRect) }
HRESULT CUxThemeAeroImpl::GetThemeColor(HTHEME hTheme, int iPartId, int iStateId, int iPropId, COLORREF* pColor) { IMPL_UX_HR(GET_THEME_COLOR, GetThemeColor, hTheme, iPartId, iStateId, iPropId, pColor) }
HRESULT CUxThemeAeroImpl::GetThemePartSize(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, LPCRECT prc, THEMESIZE eSize, SIZE* psz) { IMPL_UX_HR(GET_THEME_PART_SIZE, GetThemePartSize, hTheme, hdc, iPartId, iStateId, prc, eSize, psz) }
HRESULT CUxThemeAeroImpl::GetThemePosition(HTHEME hTheme, int iPartId, int iStateId, int iPropId, POINT* pPoint) { IMPL_UX_HR(GET_THEME_POSITION, GetThemePosition, hTheme, iPartId, iStateId, iPropId, pPoint) }
HRESULT CUxThemeAeroImpl::GetThemeMargins(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, int iPropId, LPRECT prc, MARGINS* pMargins) { IMPL_UX_HR(GET_THEME_MARGINS, GetThemeMargins, hTheme, hdc, iPartId, iStateId, iPropId, prc, pMargins) }
HRESULT CUxThemeAeroImpl::GetThemeMetric(HTHEME hTheme, HDC hdc, int iPartId, int iStateId, int iPropId, int* piVal) { IMPL_UX_HR(GET_THEME_METRIC, GetThemeMetric, hTheme, hdc, iPartId, iStateId, iPropId, piVal) }
HRESULT CUxThemeAeroImpl::GetThemeRect(HTHEME hTheme, int iPartId, int iStateId, int iPropId, LPRECT pRect) { IMPL_UX_HR(GET_THEME_RECT, GetThemeRect, hTheme, iPartId, iStateId, iPropId, pRect) }

// ============================================================================
// CAviFileImpl
// ============================================================================
typedef LONG(STDAPICALLTYPE* PFNAVISTREAMSAMPLETOTIME)(PAVISTREAM, LONG);
typedef ULONG(STDAPICALLTYPE* PFNAVISTREAMRELEASE)(PAVISTREAM);
typedef LPVOID(STDAPICALLTYPE* PFNAVISTREAMGETFRAME)(PGETFRAME, LONG);
typedef HRESULT(STDAPICALLTYPE* PFNAVISTREAMINFOW)(PAVISTREAM, AVISTREAMINFOW*, LONG);
typedef HRESULT(STDAPICALLTYPE* PFNAVISTREAMSTART)(PAVISTREAM);
typedef HRESULT(STDAPICALLTYPE* PFNAVISTREAMOPENFROMFILEW)(PAVISTREAM*, LPCWSTR, DWORD, LONG, UINT, CLSID*);
typedef HRESULT(STDAPICALLTYPE* PFNAVISTREAMGETFRAMECLOSE)(PGETFRAME);
typedef LONG(STDAPICALLTYPE* PFNAVISTREAMLENGTH)(PAVISTREAM);
typedef void (STDAPICALLTYPE* PFNAVIFILEINIT)(void);
typedef PGETFRAME(STDAPICALLTYPE* PFNAVISTREAMGETFRAMEOPEN)(PAVISTREAM, LPBITMAPINFOHEADER);
typedef void (STDAPICALLTYPE* PFNAVIFILEEXIT)(void);

CAviFileImpl::CAviFileImpl(void) : m_hLib(NULL) {}
CAviFileImpl::~CAviFileImpl(void) { if (IsInitialized()) FreeLibrary(m_hLib); }
BOOL CAviFileImpl::Initialize(void) { if (m_hLib) return TRUE; m_hLib = LoadLibraryW(L"avifil32.dll"); return IsInitialized(); }
BOOL CAviFileImpl::IsInitialized(void) { return (m_hLib != NULL); }

LONG CAviFileImpl::AVIStreamSampleToTime(PAVISTREAM pavi, LONG lSample) {
    if (!IsInitialized()) return 0;
    auto pfn = (PFNAVISTREAMSAMPLETOTIME)GetProcAddress(m_hLib, "AVIStreamSampleToTime");
    return pfn ? pfn(pavi, lSample) : 0;
}
ULONG CAviFileImpl::AVIStreamRelease(PAVISTREAM pavi) {
    if (!IsInitialized()) return 0;
    auto pfn = (PFNAVISTREAMRELEASE)GetProcAddress(m_hLib, "AVIStreamRelease");
    return pfn ? pfn(pavi) : 0;
}
LPVOID CAviFileImpl::AVIStreamGetFrame(PGETFRAME pg, LONG lPos) {
    if (!IsInitialized()) return NULL;
    auto pfn = (PFNAVISTREAMGETFRAME)GetProcAddress(m_hLib, "AVIStreamGetFrame");
    return pfn ? pfn(pg, lPos) : NULL;
}
HRESULT CAviFileImpl::AVIStreamInfoW(PAVISTREAM pavi, AVISTREAMINFOW* psi, LONG lSize) {
    if (!IsInitialized()) return E_FAIL;
    auto pfn = (PFNAVISTREAMINFOW)GetProcAddress(m_hLib, "AVIStreamInfoW");
    return pfn ? pfn(pavi, psi, lSize) : E_FAIL;
}
HRESULT CAviFileImpl::AVIStreamStart(PAVISTREAM pavi) {
    if (!IsInitialized()) return E_FAIL;
    auto pfn = (PFNAVISTREAMSTART)GetProcAddress(m_hLib, "AVIStreamStart");
    return pfn ? pfn(pavi) : E_FAIL;
}
HRESULT CAviFileImpl::AVIStreamOpenFromFileW(PAVISTREAM* ppavi, LPCWSTR szFile, DWORD fccType, LONG lParam, UINT mode, CLSID* pclsidHandler) {
    if (!IsInitialized()) return E_FAIL;
    auto pfn = (PFNAVISTREAMOPENFROMFILEW)GetProcAddress(m_hLib, "AVIStreamOpenFromFileW");
    return pfn ? pfn(ppavi, szFile, fccType, lParam, mode, pclsidHandler) : E_FAIL;
}
HRESULT CAviFileImpl::AVIStreamGetFrameClose(PGETFRAME pg) {
    if (!IsInitialized()) return E_FAIL;
    auto pfn = (PFNAVISTREAMGETFRAMECLOSE)GetProcAddress(m_hLib, "AVIStreamGetFrameClose");
    return pfn ? pfn(pg) : E_FAIL;
}
LONG CAviFileImpl::AVIStreamLength(PAVISTREAM pavi) {
    if (!IsInitialized()) return 0;
    auto pfn = (PFNAVISTREAMLENGTH)GetProcAddress(m_hLib, "AVIStreamLength");
    return pfn ? pfn(pavi) : 0;
}
void CAviFileImpl::AVIFileInit(void) {
    if (!IsInitialized()) return;
    auto pfn = (PFNAVIFILEINIT)GetProcAddress(m_hLib, "AVIFileInit");
    if (pfn) pfn();
}
PGETFRAME CAviFileImpl::AVIStreamGetFrameOpen(PAVISTREAM pavi, LPBITMAPINFOHEADER lpbiWanted) {
    if (!IsInitialized()) return NULL;
    auto pfn = (PFNAVISTREAMGETFRAMEOPEN)GetProcAddress(m_hLib, "AVIStreamGetFrameOpen");
    return pfn ? pfn(pavi, lpbiWanted) : NULL;
}
void CAviFileImpl::AVIFileExit(void) {
    if (!IsInitialized()) return;
    auto pfn = (PFNAVIFILEEXIT)GetProcAddress(m_hLib, "AVIFileExit");
    if (pfn) pfn();
}

// ============================================================================
// CMsVfwImpl
// ============================================================================
typedef BOOL(VFWAPIV* PFNDRAWDIBDRAW)(HDRAWDIB, HDC, int, int, int, int, LPBITMAPINFOHEADER, LPVOID, int, int, int, int, UINT);
typedef BOOL(VFWAPIV* PFNDRAWDIBCLOSE)(HDRAWDIB);
typedef HDRAWDIB(VFWAPIV* PFNDRAWDIBOPEN)(void);

CMsVfwImpl::CMsVfwImpl(void) : m_hLib(NULL) {}
CMsVfwImpl::~CMsVfwImpl(void) { if (IsInitialized()) FreeLibrary(m_hLib); }
BOOL CMsVfwImpl::Initialize(void) { if (m_hLib) return TRUE; m_hLib = LoadLibraryW(L"msvfw32.dll"); return IsInitialized(); }
BOOL CMsVfwImpl::IsInitialized(void) { return (m_hLib != NULL); }

BOOL CMsVfwImpl::DrawDibDraw(HDRAWDIB hdd, HDC hdc, int xDst, int yDst, int dxDst, int dyDst, LPBITMAPINFOHEADER lpbi, LPVOID lpBits, int xSrc, int ySrc, int dxSrc, int dySrc, UINT wFlags) {
    if (!IsInitialized()) return FALSE;
    auto pfn = (PFNDRAWDIBDRAW)GetProcAddress(m_hLib, "DrawDibDraw");
    return pfn ? pfn(hdd, hdc, xDst, yDst, dxDst, dyDst, lpbi, lpBits, xSrc, ySrc, dxSrc, dySrc, wFlags) : FALSE;
}
BOOL CMsVfwImpl::DrawDibClose(HDRAWDIB hdd) {
    if (!IsInitialized()) return FALSE;
    auto pfn = (PFNDRAWDIBCLOSE)GetProcAddress(m_hLib, "DrawDibClose");
    return pfn ? pfn(hdd) : FALSE;
}
HDRAWDIB CMsVfwImpl::DrawDibOpen(void) {
    if (!IsInitialized()) return NULL;
    auto pfn = (PFNDRAWDIBOPEN)GetProcAddress(m_hLib, "DrawDibOpen");
    return pfn ? pfn() : NULL;
}

// ============================================================================
// CGdiPlusImpl
// ============================================================================
typedef GpStatus(WINGDIPAPI* PFNGdipDrawPolygonI)(GpGraphics*, GpPen*, const Point*, INT);
typedef GpStatus(WINGDIPAPI* PFNGdipCreateSolidFill)(ARGB, GpSolidFill**);
typedef GpStatus(WINGDIPAPI* PFNGdipSetPenDashStyle)(GpPen*, GpDashStyle);
typedef GpStatus(WINGDIPAPI* PFNGdipCloneBrush)(GpBrush*, GpBrush**);
typedef GpStatus(WINGDIPAPI* PFNGdipFillRectangleI)(GpGraphics*, GpBrush*, INT, INT, INT, INT);
typedef GpStatus(WINGDIPAPI* PFNGdipDrawLineI)(GpGraphics*, GpPen*, INT, INT, INT, INT);
typedef GpStatus(WINGDIPAPI* PFNGdipCreateBitmapFromHICON)(HICON, GpBitmap**);
typedef GpStatus(WINGDIPAPI* PFNGdipDrawRectangleI)(GpGraphics*, GpPen*, INT, INT, INT, INT);
typedef GpStatus(WINGDIPAPI* PFNGdipDeletePen)(GpPen*);
typedef GpStatus(WINGDIPAPI* PFNGdipCreatePen1)(ARGB, REAL, GpUnit, GpPen**);
typedef GpStatus(WINGDIPAPI* PFNGdipGetImageHeight)(GpImage*, UINT*);
typedef GpStatus(WINGDIPAPI* PFNGdipCloneImage)(GpImage*, GpImage**);
typedef GpStatus(WINGDIPAPI* PFNGdipDeleteBrush)(GpBrush*);
typedef GpStatus(WINGDIPAPI* PFNGdipCreateBitmapFromHBITMAP)(HBITMAP, HPALETTE, GpBitmap**);
typedef GpStatus(WINGDIPAPI* PFNGdipDisposeImage)(GpImage*);
typedef GpStatus(WINGDIPAPI* PFNGdipBitmapSetPixel)(GpBitmap*, INT, INT, ARGB);
typedef GpStatus(WINGDIPAPI* PFNGdipDrawCachedBitmap)(GpGraphics*, GpCachedBitmap*, INT, INT);
typedef GpStatus(WINGDIPAPI* PFNGdipCloneBitmapAreaI)(INT, INT, INT, INT, PixelFormat, GpBitmap*, GpBitmap**);
typedef void* (WINGDIPAPI* PFNGdipAlloc)(size_t);
typedef void (WINGDIPAPI* PFNGdipFree)(void*);
typedef GpStatus(WINGDIPAPI* PFNGdipCreateCachedBitmap)(GpBitmap*, GpGraphics*, GpCachedBitmap**);
typedef GpStatus(WINGDIPAPI* PFNGdipCreateFromHDC)(HDC, GpGraphics**);
typedef GpStatus(WINGDIPAPI* PFNGdipBitmapGetPixel)(GpBitmap*, INT, INT, ARGB*);
typedef GpStatus(WINGDIPAPI* PFNGdipDeleteGraphics)(GpGraphics*);
typedef GpStatus(WINGDIPAPI* PFNGdipGetImageWidth)(GpImage*, UINT*);
typedef GpStatus(WINGDIPAPI* PFNGdipDeleteCachedBitmap)(GpCachedBitmap*);

CGdiPlusImpl::CGdiPlusImpl(void) : m_hLib(NULL) {}
CGdiPlusImpl::~CGdiPlusImpl(void) { if (IsInitialized()) FreeLibrary(m_hLib); }
BOOL CGdiPlusImpl::Initialize(void) { if (m_hLib) return TRUE; m_hLib = LoadLibraryW(L"gdiplus.dll"); return IsInitialized(); }
BOOL CGdiPlusImpl::IsInitialized(void) { return (m_hLib != NULL); }

#define IMPL_GDI(FnName, ...) \
    if(!IsInitialized()) return AccessDenied; \
    auto pfn = (PFN##FnName)GetProcAddress(m_hLib, #FnName); \
    return pfn ? pfn(__VA_ARGS__) : GenericError;

#define IMPL_GDI_VOID(FnName, ...) \
    if(!IsInitialized()) return; \
    auto pfn = (PFN##FnName)GetProcAddress(m_hLib, #FnName); \
    if(pfn) pfn(__VA_ARGS__);

GpStatus CGdiPlusImpl::GdipDrawPolygonI(GpGraphics* graphics, GpPen* pen, const Point* points, INT count) { IMPL_GDI(GdipDrawPolygonI, graphics, pen, points, count) }
GpStatus CGdiPlusImpl::GdipCreateSolidFill(ARGB color, GpSolidFill** brush) { IMPL_GDI(GdipCreateSolidFill, color, brush) }
GpStatus CGdiPlusImpl::GdipSetPenDashStyle(GpPen* pen, GpDashStyle dashStyle) { IMPL_GDI(GdipSetPenDashStyle, pen, dashStyle) }
GpStatus CGdiPlusImpl::GdipCloneBrush(GpBrush* brush, GpBrush** cloneBrush) { IMPL_GDI(GdipCloneBrush, brush, cloneBrush) }
GpStatus CGdiPlusImpl::GdipFillRectangleI(GpGraphics* graphics, GpBrush* brush, INT x, INT y, INT width, INT height) { IMPL_GDI(GdipFillRectangleI, graphics, brush, x, y, width, height) }
GpStatus CGdiPlusImpl::GdipDrawLineI(GpGraphics* graphics, GpPen* pen, INT x1, INT y1, INT x2, INT y2) { IMPL_GDI(GdipDrawLineI, graphics, pen, x1, y1, x2, y2) }
GpStatus CGdiPlusImpl::GdipCreateBitmapFromHICON(HICON hicon, GpBitmap** bitmap) { IMPL_GDI(GdipCreateBitmapFromHICON, hicon, bitmap) }
GpStatus CGdiPlusImpl::GdipDrawRectangleI(GpGraphics* graphics, GpPen* pen, INT x, INT y, INT width, INT height) { IMPL_GDI(GdipDrawRectangleI, graphics, pen, x, y, width, height) }
GpStatus CGdiPlusImpl::GdipDeletePen(GpPen* pen) { IMPL_GDI(GdipDeletePen, pen) }
GpStatus CGdiPlusImpl::GdipCreatePen1(ARGB color, REAL width, GpUnit unit, GpPen** pen) { IMPL_GDI(GdipCreatePen1, color, width, unit, pen) }
GpStatus CGdiPlusImpl::GdipGetImageHeight(GpImage* image, UINT* height) { IMPL_GDI(GdipGetImageHeight, image, height) }
GpStatus CGdiPlusImpl::GdipCloneImage(GpImage* image, GpImage** cloneImage) { IMPL_GDI(GdipCloneImage, image, cloneImage) }
GpStatus CGdiPlusImpl::GdipDeleteBrush(GpBrush* brush) { IMPL_GDI(GdipDeleteBrush, brush) }
void* CGdiPlusImpl::GdipAlloc(size_t size) {
    if (!IsInitialized()) return NULL;
    auto pfn = (PFNGdipAlloc)GetProcAddress(m_hLib, "GdipAlloc");
    return pfn ? pfn(size) : NULL;
}
void CGdiPlusImpl::GdipFree(void* ptr) {
    if (!IsInitialized()) return;
    auto pfn = (PFNGdipFree)GetProcAddress(m_hLib, "GdipFree");
    if (pfn) pfn(ptr);
}
GpStatus CGdiPlusImpl::GdipCreateBitmapFromHBITMAP(HBITMAP hbm, HPALETTE hpal, GpBitmap** bitmap) { IMPL_GDI(GdipCreateBitmapFromHBITMAP, hbm, hpal, bitmap) }
GpStatus CGdiPlusImpl::GdipDisposeImage(GpImage* image) { IMPL_GDI(GdipDisposeImage, image) }
GpStatus CGdiPlusImpl::GdipBitmapSetPixel(GpBitmap* bitmap, INT x, INT y, ARGB color) { IMPL_GDI(GdipBitmapSetPixel, bitmap, x, y, color) }
GpStatus CGdiPlusImpl::GdipDrawCachedBitmap(GpGraphics* graphics, GpCachedBitmap* cachedBitmap, INT x, INT y) { IMPL_GDI(GdipDrawCachedBitmap, graphics, cachedBitmap, x, y) }
GpStatus CGdiPlusImpl::GdipCloneBitmapAreaI(INT x, INT y, INT width, INT height, PixelFormat format, GpBitmap* srcBitmap, GpBitmap** dstBitmap) { IMPL_GDI(GdipCloneBitmapAreaI, x, y, width, height, format, srcBitmap, dstBitmap) }
GpStatus CGdiPlusImpl::GdipCreateCachedBitmap(GpBitmap* bitmap, GpGraphics* graphics, GpCachedBitmap** cachedBitmap) { IMPL_GDI(GdipCreateCachedBitmap, bitmap, graphics, cachedBitmap) }
GpStatus CGdiPlusImpl::GdipCreateFromHDC(HDC hdc, GpGraphics** graphics) { IMPL_GDI(GdipCreateFromHDC, hdc, graphics) }
GpStatus CGdiPlusImpl::GdipBitmapGetPixel(GpBitmap* bitmap, INT x, INT y, ARGB* color) { IMPL_GDI(GdipBitmapGetPixel, bitmap, x, y, color) }
GpStatus CGdiPlusImpl::GdipDeleteGraphics(GpGraphics* graphics) { IMPL_GDI(GdipDeleteGraphics, graphics) }
GpStatus CGdiPlusImpl::GdipGetImageWidth(GpImage* image, UINT* width) { IMPL_GDI(GdipGetImageWidth, image, width) }
GpStatus CGdiPlusImpl::GdipDeleteCachedBitmap(GpCachedBitmap* cachedBitmap) { IMPL_GDI(GdipDeleteCachedBitmap, cachedBitmap) }
