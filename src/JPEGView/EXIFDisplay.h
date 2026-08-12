#pragma once

#include "EXIFReader.h"
#include "Panel.h"

// Displays EXIF information on the screen (used when F2 is pressed)
class CEXIFDisplay : public CPanel
{
public:
	// IDs of the controls on this panel
	enum {
		ID_urlLocation
	};
public:
	CEXIFDisplay(HWND hWnd, INotifiyMouseCapture* pNotifyMouseCapture);
	~CEXIFDisplay();

	// Methods to create the image and EXIF data information lines
	void ClearTexts();
	void AddPrefix(LPCTSTR sPrefix);
	void AddTitle(LPCTSTR sTitle);
	void SetComment(LPCTSTR sComment);
	void SetGPSLocation(LPCTSTR sLocation, LPCTSTR sURL);
	void AddLine(LPCTSTR sDescription, LPCTSTR sValue, bool valueIsURL = false);
	void AddLine(LPCTSTR sDescription, double dValue, int nDigits);
	void AddLine(LPCTSTR sDescription, int nValue);
	void AddLine(LPCTSTR sDescription, const SYSTEMTIME &time); // time is in local time
	void AddLine(LPCTSTR sDescription, const FILETIME &time); // file time is in UTC
	void AddLine(LPCTSTR sDescription, const Rational &number);

	void SetPosition(CPoint pos) { m_pos = pos; RepositionAll(); }
	virtual CRect PanelRect();
	virtual void RequestRepositioning();
	virtual void OnPaint(CDC & dc, const CPoint& offset);

	// Rounded background matching the reference ImageViewer app
	virtual int CornerRadius() { return (int)(m_fDPIScale * 6); }

protected:
	virtual void RepositionAll();

private:

	struct TextLine {
		TextLine(LPCTSTR desc, LPCTSTR value, bool valueIsURL = false) {
			Desc = desc;
			Value = value;
			ValueIsURL = valueIsURL;
		}

		LPCTSTR Desc;
		LPCTSTR Value;
		bool ValueIsURL;
	};

	int m_nGap;
	int m_nTab1;
	int m_nLineHeight;
	int m_nTitleWidth;
	int m_nTitleHeight;
	int m_nPrefixLength;
	CPoint m_pos;
	CSize m_size;
	HFONT m_hTitleFont;
	HFONT m_hBodyFont;
	TCHAR* m_sPrefix;
	TCHAR* m_sTitle;
	TCHAR* m_sComment;
	int m_nCommentHeight; 
	std::list<TextLine> m_lines;
	bool m_titleIsSingleLine;

	void PaintBackdrop(CDC & dc, int nX, int nY);
};
