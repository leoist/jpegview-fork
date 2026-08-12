#include "StdAfx.h"
#include "EXIFDisplay.h"
#include "Helpers.h"
#include "HelpersGUI.h"
#include "NLS.h"
#include <math.h>

#define MAX_WIDTH 400
#define PREFIX_GAP 10

static bool IsFontFaceInstalled(HDC hDC, LPCTSTR szFaceName) {
	LOGFONT lf = { 0 };
	lf.lfCharSet = DEFAULT_CHARSET;
	_tcsncpy_s(lf.lfFaceName, LF_FACESIZE, szFaceName, _TRUNCATE);
	HFONT hTestFont = ::CreateFontIndirect(&lf);
	if (hTestFont == NULL) return false;
	HGDIOBJ hOldFont = ::SelectObject(hDC, hTestFont);
	TCHAR szFace[LF_FACESIZE] = _T("");
	::GetTextFace(hDC, LF_FACESIZE, szFace);
	::SelectObject(hDC, hOldFont);
	::DeleteObject(hTestFont);
	return _tcsicmp(szFace, szFaceName) == 0;
}

static HFONT CreateModernGUIFont(CDC& dc, float fSizePoints, int nWeight) {
	int nHeight = -(int)(0.5f + fSizePoints * ::GetDeviceCaps(dc, LOGPIXELSY) / 72);
	// Prefer a proportional font with proper CJK support (monospace fonts lack Chinese glyphs
	// and render fallback characters squashed). Fall back gracefully if not installed.
	LPCTSTR szFace = _T("Segoe UI");
	if (IsFontFaceInstalled(dc, _T("Segoe UI"))) {
		szFace = _T("Segoe UI");
	} else if (IsFontFaceInstalled(dc, _T("Microsoft YaHei UI"))) {
		szFace = _T("Microsoft YaHei UI");
	} else if (IsFontFaceInstalled(dc, _T("Arial"))) {
		szFace = _T("Arial");
	}
	return ::CreateFont(nHeight, 0, 0, 0, nWeight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, szFace);
}

static LPTSTR CopyStrAlloc(LPCTSTR str) {
	if (str == NULL) {
		return NULL;
	}
	int nLen = (int)_tcslen(str);
	TCHAR* pNewStr = new TCHAR[nLen + 1];
	_tcscpy_s(pNewStr, nLen + 1, str);
	return pNewStr;
}

CEXIFDisplay::CEXIFDisplay(HWND hWnd, INotifiyMouseCapture* pNotifyMouseCapture) : CPanel(hWnd, pNotifyMouseCapture, false, true) {
	m_nGap = (int)(m_fDPIScale * 20);
	m_nTab1 = 0;
	m_nLineHeight = 0;
	m_nTitleHeight = 0;
	m_pos = CPoint(0, 0);
	m_size = CSize(0, 0);
	m_sPrefix = NULL;
	m_sTitle = NULL;
	m_sComment = NULL;
	m_nCommentHeight = 0;
	m_hTitleFont = 0;
	m_hBodyFont = 0;

	CURLCtrl* pLinkLocation = AddURL(ID_urlLocation, _T(""), _T(""), false);
	pLinkLocation->SetShow(false, false);
}

CEXIFDisplay::~CEXIFDisplay() {
	ClearTexts();
	if (m_hTitleFont != 0) {
		::DeleteObject(m_hTitleFont);
	}
	if (m_hBodyFont != 0) {
		::DeleteObject(m_hBodyFont);
	}
}

void CEXIFDisplay::ClearTexts() {
	delete[] m_sPrefix;
	m_sPrefix = NULL;
	delete[] m_sTitle;
	m_sTitle = NULL;
	delete[] m_sComment;
	m_sComment = NULL;
	m_nCommentHeight = 0;
	m_nPrefixLength = 0;
	m_nTitleWidth = 0;
	std::list<TextLine>::iterator iter;
	for (iter = m_lines.begin( ); iter != m_lines.end( ); iter++ ) {
		delete[] iter->Desc;
		delete[] iter->Value;
	}
	m_lines.clear();

	CUICtrl* pLinkLocation = GetControl(CEXIFDisplay::ID_urlLocation);
	pLinkLocation->SetShow(false, false);

	RequestRepositioning();
}

void CEXIFDisplay::AddTitle(LPCTSTR sTitle) {
	delete[] m_sTitle;
	m_sTitle = CopyStrAlloc(sTitle);
}

void CEXIFDisplay::AddPrefix(LPCTSTR sPrefix) {
	delete[] m_sPrefix;
	m_sPrefix = CopyStrAlloc(sPrefix);
}

void CEXIFDisplay::SetComment(LPCTSTR sComment) {
	delete[] m_sComment;
	CString s(sComment);
	s.TrimLeft();
	s.TrimRight();
	m_sComment = (s.GetLength() == 0) ? NULL : CopyStrAlloc(s);
}

void CEXIFDisplay::SetGPSLocation(LPCTSTR sLocation, LPCTSTR sURL) {
	CURLCtrl* pLinkLocation = GetControl<CURLCtrl*>(CEXIFDisplay::ID_urlLocation);
	pLinkLocation->SetText(sLocation);
	pLinkLocation->SetURL(sURL);
	pLinkLocation->SetShow(true, false);
}

void CEXIFDisplay::AddLine(LPCTSTR sDescription, LPCTSTR sValue, bool valueIsURL) {
	m_lines.push_back(TextLine(CopyStrAlloc(sDescription), CopyStrAlloc(sValue), valueIsURL));
}

void CEXIFDisplay::AddLine(LPCTSTR sDescription, double dValue, int nDigits) {
	TCHAR buffFormat[8];
	_stprintf_s(buffFormat, 8, _T("%%.%df"), nDigits);
	TCHAR buff[32];
	_stprintf_s(buff, 32, buffFormat, dValue);
	AddLine(sDescription, buff);
}

void CEXIFDisplay::AddLine(LPCTSTR sDescription, int nValue){
	TCHAR buff[32];
	_stprintf_s(buff, 32, _T("%d"), nValue);
	AddLine(sDescription, buff);
}

void CEXIFDisplay::AddLine(LPCTSTR sDescription, const SYSTEMTIME &time) {
	CString sTime = Helpers::SystemTimeToString(time);
	AddLine(sDescription, sTime);
}

void CEXIFDisplay::AddLine(LPCTSTR sDescription, const FILETIME &time) {
	SYSTEMTIME systemTime;
	::FileTimeToSystemTime(&time, &systemTime);
	TIME_ZONE_INFORMATION tzi;
	::GetTimeZoneInformation(&tzi);
	::SystemTimeToTzSpecificLocalTime(&tzi, &systemTime, &systemTime);
	AddLine(sDescription, systemTime);
}

void CEXIFDisplay::AddLine(LPCTSTR sDescription, const Rational &number) {
	if (number.Denominator == 1) {
		AddLine(sDescription, number.Numerator);
	} else if (number.Numerator > 9) {
		TCHAR buff[32];
		if (number.Numerator * 3 < number.Denominator) {
			_stprintf_s(buff, 32, _T("1/%d"), number.Denominator / number.Numerator);
		} else {
			_stprintf_s(buff, 32, _T("%.2f"), double(number.Numerator) / number.Denominator);
		}
		AddLine(sDescription, buff);
	} else {
		TCHAR buff[32];
		_stprintf_s(buff, 32, _T("%d/%d"), number.Numerator, number.Denominator);
		AddLine(sDescription, buff);
	}
}

CRect CEXIFDisplay::PanelRect() {
	if (m_nLineHeight == 0) {
		CDC dc(::GetDC(m_hWnd));
		if (m_hBodyFont == 0) {
			m_hBodyFont = CreateModernGUIFont(dc, 12.0f, FW_NORMAL);
		}
		::SelectObject(dc, m_hBodyFont);

		m_nLineHeight = 0;
		m_nTitleHeight = 0;
		m_nPrefixLength = 0;
		m_nTitleWidth = 0;
		int nHeaderLength = 0;
		int nMaxLength1 = 0, nMaxLength2 = 0;
		CSize size;
		// The header (prefix + title) is drawn as the first row with the same font as the body
		if (m_sPrefix != NULL) {
			::GetTextExtentPoint32(dc, m_sPrefix, (int)_tcslen(m_sPrefix), &size);
			m_nLineHeight = max(m_nLineHeight, size.cy);
			m_nPrefixLength = size.cx;
			nHeaderLength = size.cx;
		}
		if (m_sTitle != NULL) {
			int nGap = HelpersGUI::ScaleToScreen(PREFIX_GAP);
			m_nPrefixLength += nGap;
			::GetTextExtentPoint32(dc, m_sTitle, (int)_tcslen(m_sTitle), &size);
			m_nLineHeight = max(m_nLineHeight, size.cy);
			m_nTitleWidth = size.cx;
			nHeaderLength += nGap + size.cx;
		}

		std::list<TextLine>::iterator iter;
		for (iter = m_lines.begin( ); iter != m_lines.end( ); iter++ ) {
			if (iter->Desc != NULL) {
				::GetTextExtentPoint32(dc, iter->Desc, (int)_tcslen(iter->Desc), &size);
				m_nLineHeight = max(m_nLineHeight, size.cy);
				nMaxLength1 = max(nMaxLength1, size.cx);
			}
			if (iter->Value != NULL) {
				::GetTextExtentPoint32(dc, iter->Value, (int)_tcslen(iter->Value), &size);
				m_nLineHeight = max(m_nLineHeight, size.cy);
				nMaxLength2 = max(nMaxLength2, size.cx);
			}
		}
		// Extra vertical breathing room between lines
		m_nLineHeight += HelpersGUI::ScaleToScreen(8);
		// The header occupies one line (only if there is a header to draw)
		m_nTitleHeight = (m_sPrefix != NULL || m_sTitle != NULL) ? m_nLineHeight : 0;

		int nBodyWidth = max(nHeaderLength, nMaxLength1 + m_nGap + nMaxLength2);
		int nNeededWidthNoBorders = nBodyWidth;

		m_size = CSize(nNeededWidthNoBorders + m_nGap*2,
			m_nTitleHeight + (int)m_lines.size()*m_nLineHeight + m_nGap * 2);

		if (m_sComment != NULL) {
			CRect rectComment(0, 0, m_size.cx - m_nGap*2, HelpersGUI::ScaleToScreen(200));
			::DrawText(dc, m_sComment, (int)_tcslen(m_sComment), &rectComment, DT_CALCRECT | DT_NOPREFIX | DT_WORDBREAK | DT_WORD_ELLIPSIS);
			m_nCommentHeight = min(2 * m_nLineHeight, rectComment.Height());
			m_size.cy += (m_nGap >> 1) + m_nCommentHeight;
		}

		m_nTab1 = nMaxLength1 + m_nGap;
	}
	return CRect(m_pos, m_size);
}


void CEXIFDisplay::RequestRepositioning() {
	m_nLineHeight = 0;
}

void CEXIFDisplay::OnPaint(CDC & dc, const CPoint& offset) {
	CURLCtrl* pLinkLocation = GetControl<CURLCtrl*>(CEXIFDisplay::ID_urlLocation);
	bool isLinkLocationShown = pLinkLocation->IsShown();
	pLinkLocation->SetShow(false, false);

	int nX = m_pos.x + offset.x;
	int nY = m_pos.y + offset.y;

	// Theme-aware frosted-glass backdrop (matches the system light/dark app mode) so the
	// text is always readable on top of the image.
	PaintBackdrop(dc, nX, nY);

	CPanel::OnPaint(dc, offset);

	// Match the reference ImageViewer InfoPanel palette (soft label / bright value)
	bool bDark = Helpers::IsSystemDarkMode();
	COLORREF colLabel = bDark ? RGB(180, 180, 210) : RGB(75, 75, 115);
	COLORREF colValue = bDark ? RGB(242, 242, 246) : RGB(15, 15, 20);

	::SetBkMode(dc, TRANSPARENT);

	int nRunningY = nY + m_nGap;

	// Header row (prefix + title) drawn with the same font as the body
	if (m_hBodyFont != 0) {
		::SelectObject(dc, m_hBodyFont);
	}
	if (m_sPrefix != NULL) {
		::SetTextColor(dc, colLabel);
		::TextOut(dc, nX + m_nGap, nRunningY, m_sPrefix, (int)_tcslen(m_sPrefix));
	}
	if (m_sTitle != NULL) {
		::SetTextColor(dc, colValue);
		::TextOut(dc, nX + m_nGap + m_nPrefixLength, nRunningY, m_sTitle, (int)_tcslen(m_sTitle));
	}
	if (m_sPrefix != NULL || m_sTitle != NULL) {
		nRunningY += m_nTitleHeight;
	}

	if (m_sComment != NULL) {
		::SetTextColor(dc, colLabel);
		CRect rectComment(nX + m_nGap, nRunningY, nX + m_size.cx - m_nGap, nRunningY + m_nCommentHeight);
		::DrawText(dc, m_sComment, (int)_tcslen(m_sComment), &rectComment, DT_NOPREFIX | DT_WORDBREAK | DT_WORD_ELLIPSIS);
		nRunningY += m_nCommentHeight;
		nRunningY += m_nGap >> 1;
	}

	std::list<TextLine>::iterator iter;
	for (iter = m_lines.begin( ); iter != m_lines.end( ); iter++ ) {
		::SetTextColor(dc, colLabel);
		if (iter->Desc != NULL) {
			::TextOut(dc, nX + m_nGap, nRunningY, iter->Desc, (int)_tcslen(iter->Desc));
		}
		if (iter->Value != NULL) {
			if (iter->ValueIsURL) {
				pLinkLocation->SetShow(isLinkLocationShown, false);
				pLinkLocation->SetPosition(CRect(CPoint(nX + m_nGap + m_nTab1 - offset.x, nRunningY - offset.y), pLinkLocation->GetMinSize()));
				if (isLinkLocationShown) pLinkLocation->OnPaint(dc, offset);
				::SetTextColor(dc, colValue);
				::SelectObject(dc, m_hBodyFont);
			} else {
				::SetTextColor(dc, colValue);
				::TextOut(dc, nX + m_nGap + m_nTab1, nRunningY, iter->Value, (int)_tcslen(iter->Value));
			}
		}
		nRunningY += m_nLineHeight;
	}
}

void CEXIFDisplay::PaintBackdrop(CDC & dc, int nX, int nY) {
	int nW = m_size.cx, nH = m_size.cy;
	if (nW <= 0 || nH <= 0) return;

	// Follow the Windows app mode: light mode uses a bright frosted-glass backdrop with dark
	// text; dark mode keeps the dark glass. Matches the reference ImageViewer InfoPanel.
	bool bDark = Helpers::IsSystemDarkMode();
	COLORREF colorBackdrop = bDark ? RGB(17, 17, 17) : RGB(240, 240, 240);
	float fAlpha = 0.85f;

	CDC memDCPanel;
	memDCPanel.CreateCompatibleDC(dc);
	CBitmap bitmapPanel;
	bitmapPanel.CreateCompatibleBitmap(dc, nW, nH);
	memDCPanel.SelectBitmap(bitmapPanel);
	memDCPanel.FillSolidRect(0, 0, nW, nH, colorBackdrop);

	BLENDFUNCTION blendFunc{ 0 };
	blendFunc.BlendOp = AC_SRC_OVER;
	blendFunc.SourceConstantAlpha = (unsigned char)(fAlpha * 255 + 0.5f);
	blendFunc.AlphaFormat = 0;

	// Rounded corners, matching the reference app
	int nCornerRadius = CornerRadius();
	HRGN hRgn = ::CreateRoundRectRgn(nX, nY, nX + nW + 1, nY + nH + 1, max(1, nCornerRadius * 2), max(1, nCornerRadius * 2));
	int nSavedDC = dc.SaveDC();
	dc.SelectClipRgn(hRgn);
	dc.AlphaBlend(nX, nY, nW, nH, memDCPanel, 0, 0, nW, nH, blendFunc);
	dc.SelectClipRgn(NULL);
	dc.RestoreDC(nSavedDC);
	::DeleteObject(hRgn);

	memDCPanel.SelectBitmap(NULL);
	bitmapPanel.DeleteObject();
}

void CEXIFDisplay::RepositionAll() {
	CRect panelRect = PanelRect();
}


