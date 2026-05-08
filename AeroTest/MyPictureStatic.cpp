#include "StdAfx.h"
#include "MyPictureStatic.h"

IMPLEMENT_DYNAMIC(CMyPictureStatic, CStatic)

BEGIN_MESSAGE_MAP(CMyPictureStatic, CStatic)
    ON_WM_PAINT()
    ON_MESSAGE(WM_PRINTCLIENT, &CMyPictureStatic::OnPrintClient)
END_MESSAGE_MAP()

CMyPictureStatic::CMyPictureStatic()
    : m_pBitmap(NULL)
{
}

CMyPictureStatic::~CMyPictureStatic()
{
}

void CMyPictureStatic::SetBitmap(Gdiplus::Bitmap* pBitmap)
{
    m_pBitmap = pBitmap;
    Invalidate();
}

// Helper function to draw the image
void CMyPictureStatic::DrawImage(HDC hdc, const CRect& rect)
{
    if (m_pBitmap && hdc)
    {
        Gdiplus::Graphics graphics(hdc);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.DrawImage(m_pBitmap, rect.left, rect.top, rect.Width(), rect.Height());
    }
}

// Handler for Aero Glass composition (called by AeroGlassLibrary)
LRESULT CMyPictureStatic::OnPrintClient(WPARAM wParam, LPARAM lParam)
{
    HDC hdc = (HDC)wParam;
    if (hdc)
    {
        CRect rectClient;
        GetClientRect(&rectClient);
        DrawImage(hdc, rectClient);
        return 1;
    }
    return 0;
}

void CMyPictureStatic::OnPaint()
{
    // Standard painting (called when Aero is OFF or not subclassed)
    CPaintDC dc(this);
    CRect rectClient;
    GetClientRect(&rectClient);

    if (m_pBitmap)
    {
        DrawImage(dc.GetSafeHdc(), rectClient);
    }
    else
    {
        Default();
    }
}