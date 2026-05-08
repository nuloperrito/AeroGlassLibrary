#pragma once

class CMyPictureStatic : public CStatic
{
    DECLARE_DYNAMIC(CMyPictureStatic)
public:
    CMyPictureStatic();
    virtual ~CMyPictureStatic();
    void SetBitmap(Gdiplus::Bitmap* pBitmap);

protected:
    Gdiplus::Bitmap* m_pBitmap;
    void DrawImage(HDC hdc, const CRect& rect);
    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnPaint();
    afx_msg LRESULT OnPrintClient(WPARAM wParam, LPARAM lParam);
};