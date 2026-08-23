#include "StdAfx.h"
#include "PanelController.h"
#include "resource.h"
#include "MainDlg.h"
#include "PanelMgr.h"

CPanelController::CPanelController(CMainDlg* pMainDlg, bool bIsModal) { 
	m_pMainDlg = pMainDlg;
	m_bIsModal = bIsModal;
	m_pPanel = NULL;
}

void CPanelController::MouseCapturedOrReleased(bool bCaptured, CUICtrl* pCtrl) {
	m_pMainDlg->GetPanelMgr()->SetCapturedPanelController(bCaptured ? this : NULL);
}

bool CPanelController::OnMouseLButton(EMouseEvent eMouseEvent, int nX, int nY) { 
	return m_pPanel->OnMouseLButton(eMouseEvent, nX, nY); 
}

bool CPanelController::OnMouseMove(int nX, int nY) {
	return m_pPanel->OnMouseMove(nX, nY);
}

bool CPanelController::MouseCursorCaptured() {
	return m_pPanel->MouseCursorCaptured();
}

void CPanelController::OnPaintPanel(CDC & dc, const CPoint& offset)  { 
	m_pPanel->OnPaint(dc, offset); 
}

void CPanelController::InvalidateMainDlg() { 
	// Do not erase the background: WM_PAINT always repaints the full client
	// area, so erasing here only causes a one-frame flash of solid background
	// color before the panel becomes visible.
	m_pMainDlg->Invalidate(FALSE); 
}

CJPEGImage* CPanelController::CurrentImage() { 
	return m_pMainDlg->GetCurrentImage(); 
}