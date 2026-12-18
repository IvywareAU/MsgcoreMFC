// Copyright © 2026 Ivyware Pty Ltd, Khrustal & Mann
//              MELBOURNE, VICTORIA, AUSTRALIA, 3000
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
// implied. See the License for the specific language governing
// permissions and limitations under the License.
//
// ControlBridgeSuite.cpp
//
// The window-bound surface: functions that take a live control.
//
// Until this suite, nothing here could be tested, because exercising a control
// needs a window. What makes it possible without a visible desktop:
//
//   * main() calls AfxWinInit, so MFC's window machinery is initialised.
//   * ControlHost creates a top-level window WITHOUT WS_VISIBLE, and the
//     controls under test are its children. Nothing is ever shown.
//   * Get/set calls on a control owned by this thread are SendMessage calls,
//     which run the control's window procedure directly. No message loop is
//     needed for them.
//   * Where a test does need posted messages, it pumps them itself with
//     PeekMessage (PumpPending below).
//
// The "harness" cases come first and test exactly those four claims. If they
// fail on a machine, every later case here is meaningless there, so they are
// what to read first in a failing run.
//
// This harness is stage 1 of MsgcoreMFC/FixMe.md (phase 0) and shares its
// question with TargetcoreMFC/UiBinding.md, step 1.

#include <afx.h>
#include <afxwin.h>
#include <afxcmn.h>
#include <afxext.h>            // CReBar
#include <afxpriv.h>           // CDockBar, CMiniDockFrameWnd

#include <algorithm>
#include <string>
#include <vector>

#include "TestFramework.h"

#include "../CComboBox_Ext.h"
#include "../CListCtrl_Ext.h"
#include "../CEdit_Ext.h"
#include "../CStatic_Ext.h"
#include "../CProgressCtrl_Ext.h"
#include "../CButton_Ext.h"
#include "../CListBox_Ext.h"
#include "../CTreeCtrl_Ext.h"
#include "../CTabCtrl_Ext.h"
#include "../CRangeCtrl_Ext.h"
#include "../CDateCtrl_Ext.h"
#include "../CRichEditCtrl_Ext.h"
#include "../CHotKeyCtrl_Ext.h"
#include "../CIPAddressCtrl_Ext.h"
#include "../CHeaderCtrl_Ext.h"
#include "../CStatusBarCtrl_Ext.h"
#include "../CToolBarCtrl_Ext.h"
#include "../CReBarCtrl_Ext.h"
#include "../CFrameWnd_Ext.h"
#include "../CControl_Body.h"       // internal readers, used to inspect bodies

// ---------------------------------------------------------------------------
// Harness
// ---------------------------------------------------------------------------

// A hidden top-level window that parents the controls under test.
class ControlHost
{
public:
    ControlHost()
    {
        LPCTSTR lpszClass = AfxRegisterWndClass ( 0 );
        m_oWnd.CreateEx ( 0, lpszClass, _T("ControlBridgeSuite")
                        , WS_POPUP | WS_CLIPCHILDREN       // no WS_VISIBLE
                        , CRect(0, 0, 400, 300), nullptr, 0 );
    }
   ~ControlHost()
    {
        if ( m_oWnd.GetSafeHwnd() )
          m_oWnd.DestroyWindow ( );
    }
    bool  IsReady ( ) const { return m_oWnd.GetSafeHwnd() != nullptr; }
    CWnd* Parent  ( )       { return &m_oWnd; }

private:
    CWnd m_oWnd;
};

// Removes and dispatches everything posted to this thread. Returns the count.
static int PumpPending()
{
    int nCount = 0;
    MSG oMsg;
    while ( ::PeekMessage(&oMsg, nullptr, 0, 0, PM_REMOVE) )
    {
      ::TranslateMessage ( &oMsg );
      ::DispatchMessage  ( &oMsg );
      ++nCount;
    }
    return nCount;
}

static void Harness_Cases()
{
    TF_CASE("harness: MFC is initialised for windows (AfxWinInit ran)")
    {
        TF_CHECK(AfxGetApp() != nullptr);
        TF_CHECK(AfxGetInstanceHandle() != nullptr);
        TF_CHECK(AfxGetApp()->m_nThreadID == ::GetCurrentThreadId());
    }

    TF_CASE("harness: common controls 6 are loaded (SuiteMain's manifest dependency)")
    {
        // PBM_GETSTATE exists only from version 6: a version 5 bar answers 0
        ControlHost   oHost;
        CProgressCtrl oBar;
        TF_CHECK(oBar.Create ( WS_CHILD, CRect(0, 0, 100, 20), oHost.Parent(), 1001 ) != FALSE);
        TF_CHECK_EQ((int)oBar.SendMessage ( PBM_GETSTATE ), (int)PBST_NORMAL);
    }

    TF_CASE("harness: a hidden top-level window can be created and is never shown")
    {
        ControlHost oHost;
        TF_CHECK(oHost.IsReady());
        TF_CHECK(oHost.IsReady() && !oHost.Parent()->IsWindowVisible());
    }

    TF_CASE("harness: a combo box works as a hidden child, without a message loop")
    {
        ControlHost oHost;
        CComboBox   oCombo;
        TF_CHECK(oHost.IsReady());
        TF_CHECK(oCombo.Create ( WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST
                               , CRect(0, 0, 200, 200), oHost.Parent(), 1001 ));
        TF_CHECK_EQ(oCombo.AddString(_T("alpha")), 0);
        TF_CHECK_EQ(oCombo.AddString(_T("beta")), 1);
        TF_CHECK_EQ(oCombo.GetCount(), 2);
        oCombo.SetCurSel ( 1 );
        TF_CHECK_EQ(oCombo.GetCurSel(), 1);
        CString strText;
        oCombo.GetLBText ( 1, strText );
        TF_CHECK(strText == _T("beta"));
        TF_CHECK(!oCombo.IsWindowVisible());
    }

    TF_CASE("harness: a report-view list control works as a hidden child")
    {
        ControlHost oHost;
        CListCtrl   oList;
        TF_CHECK(oHost.IsReady());
        TF_CHECK(oList.Create ( WS_CHILD | LVS_REPORT
                              , CRect(0, 0, 300, 200), oHost.Parent(), 1002 ));
        TF_CHECK_EQ(oList.InsertColumn(0, _T("Name"),  LVCFMT_LEFT, 120), 0);
        TF_CHECK_EQ(oList.InsertColumn(1, _T("Value"), LVCFMT_LEFT,  80), 1);
        TF_CHECK_EQ(oList.GetHeaderCtrl()->GetItemCount(), 2);
        TF_CHECK(oList.SetColumnWidth(1, 95));
        TF_CHECK_EQ(oList.GetColumnWidth(1), 95);
        TF_CHECK_EQ(oList.InsertItem(0, _T("row")), 0);
        TF_CHECK_EQ(oList.GetItemCount(), 1);
    }

    TF_CASE("harness: a message posted to a hidden window is delivered by PumpPending")
    {
        ControlHost oHost;
        TF_CHECK(oHost.IsReady());
        PumpPending ( );                       // drain creation traffic
        TF_CHECK(oHost.Parent()->PostMessage(WM_NULL, 0, 0));
        TF_CHECK(PumpPending() >= 1);
    }
}

// ---------------------------------------------------------------------------
// Body helpers shared by the save/restore pair cases
// ---------------------------------------------------------------------------

// A byte-level picture of a body: its printed tree plus its size. Used by the
// "input untouched" cases, and checked by the first pair case to really see a
// change deep in a body, so a blind image cannot make those cases pass.
static std::string BodyImage ( const P3PmsgItem& oItem )
{
    WCHAR szDir[MAX_PATH], szPath[MAX_PATH];
    if ( !::GetTempPathW ( MAX_PATH, szDir ) ||
         !::GetTempFileNameW ( szDir, L"cbs", 0, szPath ) )
      return "<no temp file>";
    std::string strImage;
    FILE *fd = nullptr;
    if ( _wfopen_s ( &fd, szPath, L"w+b" ) == 0 && fd )
    {
      const_cast<P3PmsgItem&>(oItem).Print ( fd, 0, 1 );
      long nSize = ftell ( fd );
      rewind ( fd );
      if ( nSize > 0 )
      {
        strImage.resize ( (size_t)nSize );
        strImage.resize ( fread ( strImage.data(), 1, strImage.size(), fd ) );
      }
      fclose ( fd );
    }
    ::DeleteFileW ( szPath );
    char szSize[32];
    sprintf_s ( szSize, "|%u", (unsigned)oItem.Sizeof() );
    return strImage + szSize;
}

static void SetAttrInt ( P3PmsgItem& oItem, LPCWSTR lpszName, int nValue )
{
    oItem.r_Attr().DeclareItem ( lpszName, P3PmsgData((INT32)nValue), true );
}

// ---------------------------------------------------------------------------
// CComboBox_Serialise / CComboBox_Deserialise
// ---------------------------------------------------------------------------

struct ComboState
{
    std::vector<CString>   vText;
    std::vector<DWORD_PTR> vData;
    int                    nCurSel = -1;
    bool operator == ( const ComboState& o ) const
    { return vText == o.vText && vData == o.vData && nCurSel == o.nCurSel; }
};

static ComboState ComboSnapshot ( CComboBox& oCombo )
{
    ComboState oState;
    for ( int i = 0; i < oCombo.GetCount(); i++ )
    {
      CString strText;
      oCombo.GetLBText ( i, strText );
      oState.vText.push_back ( strText );
      oState.vData.push_back ( oCombo.GetItemData(i) );
    }
    oState.nCurSel = oCombo.GetCurSel ( );
    return oState;
}

static bool MakeCombo ( CComboBox& oCombo, ControlHost& oHost, UINT nID )
{
    return oCombo.Create ( WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST
                         , CRect(0, 0, 200, 200), oHost.Parent(), nID ) != FALSE;
}

// The reference content: three entries, one with item data above 32 bits in
// a 64-bit build, and the middle one selected.
static void FillCombo ( CComboBox& oCombo )
{
    const DWORD_PTR dwWide = sizeof(DWORD_PTR) == 8 ? (DWORD_PTR)0x123456789AULL : 0xFEDCBA98u;
    CComboBox_InsertStringData ( oCombo, _T("alpha"), 10 );
    CComboBox_InsertStringData ( oCombo, _T("beta"),  dwWide );
    CComboBox_InsertStringData ( oCombo, _T("gamma"), 0 );
    oCombo.SetCurSel ( 1 );
}

static void ComboPair_Cases()
{
    TF_CASE("combo pair: the body image sees a change deep in a body")
    {
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        oBody.r_Desc() += P3PmsgItem ( L"alpha", P3PmsgData((INT32)1) );
        SetAttrInt ( oBody, L"CurSel", 0 );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(strBefore.size() > 8);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        SetAttrInt ( oBody, L"CurSel", -1 );
        TF_CHECK(BodyImage(oBody) != strBefore);
    }

    TF_CASE("combo pair: round trip (serialise, then deserialise into a new control)")
    {
        ControlHost oHost;
        CComboBox   oFrom, oTo;
        TF_CHECK(MakeCombo(oFrom, oHost, 1101) && MakeCombo(oTo, oHost, 1102));
        FillCombo ( oFrom );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        TF_CHECK_EQ(CComboBox_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 3);
        TF_CHECK(ComboSnapshot(oTo) == ComboSnapshot(oFrom));
    }

    TF_CASE("combo pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CComboBox   oFrom, oTo;
        TF_CHECK(MakeCombo(oFrom, oHost, 1101) && MakeCombo(oTo, oHost, 1102));
        FillCombo ( oFrom );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        CComboBox_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 3);
        const ComboState oOnce = ComboSnapshot ( oTo );
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 3);
        TF_CHECK(ComboSnapshot(oTo) == oOnce);
        TF_CHECK_EQ(oTo.GetCount(), 3);
        // Serialising into the same item again replaces it, selection included
        oFrom.SetCurSel ( 2 );
        TF_CHECK_EQ(CComboBox_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 3);
        TF_CHECK_EQ(oTo.GetCurSel(), 2);
    }

    TF_CASE("combo pair: replace (existing content is gone; an empty body clears)")
    {
        ControlHost oHost;
        CComboBox   oFrom, oTo, oEmpty;
        TF_CHECK(MakeCombo(oFrom, oHost, 1101) && MakeCombo(oTo, oHost, 1102)
              && MakeCombo(oEmpty, oHost, 1103));
        FillCombo ( oFrom );
        for ( int i = 0; i < 5; i++ )
          CComboBox_InsertStringData ( oTo, _T("old"), 1000 + i );
        oTo.SetCurSel ( 4 );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        CComboBox_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 3);
        TF_CHECK(ComboSnapshot(oTo) == ComboSnapshot(oFrom));

        P3PmsgItem oBodyEmpty ( L"Combo", P3PmsgData() );
        TF_CHECK_EQ(CComboBox_Serialise(oEmpty, oBodyEmpty), 0);
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBodyEmpty), 0);
        TF_CHECK_EQ(oTo.GetCount(), 0);
        TF_CHECK_EQ(oTo.GetCurSel(), -1);

        // An empty control serialised over a body that had entries empties it
        P3PmsgItem oBodyReused ( L"Combo", P3PmsgData() );
        TF_CHECK_EQ(CComboBox_Serialise(oFrom, oBodyReused), 3);
        TF_CHECK_EQ(CComboBox_Serialise(oEmpty, oBodyReused), 0);
        CComboBox_InsertStringData ( oTo, _T("old"), 1 );
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBodyReused), 0);
        TF_CHECK_EQ(oTo.GetCount(), 0);
    }

    TF_CASE("combo pair: rejection (newer @v, bad types, bad selection leave the control unchanged)")
    {
        ControlHost oHost;
        CComboBox   oFrom, oTo;
        TF_CHECK(MakeCombo(oFrom, oHost, 1101) && MakeCombo(oTo, oHost, 1102));
        FillCombo ( oFrom );
        CComboBox_InsertStringData ( oTo, _T("keep"), 7 );
        oTo.SetCurSel ( 0 );
        const ComboState oKept = ComboSnapshot ( oTo );

        // A newer layout version
        {
          P3PmsgItem oBody ( L"Combo", P3PmsgData() );
          CComboBox_Serialise ( oFrom, oBody );
          SetAttrInt ( oBody, L"v", 2 );
          TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), -1);
          TF_CHECK(ComboSnapshot(oTo) == oKept);
        }
        // A version that never existed
        {
          P3PmsgItem oBody ( L"Combo", P3PmsgData() );
          CComboBox_Serialise ( oFrom, oBody );
          SetAttrInt ( oBody, L"v", 0 );
          TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), -1);
          TF_CHECK(ComboSnapshot(oTo) == oKept);
        }
        // Selection past the last entry
        {
          P3PmsgItem oBody ( L"Combo", P3PmsgData() );
          CComboBox_Serialise ( oFrom, oBody );
          SetAttrInt ( oBody, L"CurSel", 3 );
          TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), -1);
          TF_CHECK(ComboSnapshot(oTo) == oKept);
        }
        // Selection of the wrong type
        {
          P3PmsgItem oBody ( L"Combo", P3PmsgData() );
          CComboBox_Serialise ( oFrom, oBody );
          oBody.r_Attr().DeclareItem ( L"CurSel", P3PmsgData(L"1"), true );
          TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), -1);
          TF_CHECK(ComboSnapshot(oTo) == oKept);
        }
        // Item data of the wrong type, in the LAST entry, so the earlier
        // entries are proven not to have been applied first
        {
          P3PmsgItem oBody ( L"Combo", P3PmsgData() );
          oBody.r_Desc() += P3PmsgItem ( L"one", P3PmsgData((INT32)1) );
          oBody.r_Desc() += P3PmsgItem ( L"two", P3PmsgData(2.5) );
          TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), -1);
          TF_CHECK(ComboSnapshot(oTo) == oKept);
        }
        // A body written before layouts were versioned (no @v) is still read
        {
          P3PmsgItem oBody ( L"Combo", P3PmsgData() );
          oBody.r_Desc() += P3PmsgItem ( L"legacy", P3PmsgData((INT32)5) );
          TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 1);
          TF_CHECK_EQ(oTo.GetCount(), 1);
          TF_CHECK_EQ(oTo.GetItemData(0), (DWORD_PTR)5);
          TF_CHECK_EQ(oTo.GetCurSel(), -1);
        }
    }

    TF_CASE("combo pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost oHost;
        CComboBox   oFrom, oTo;
        TF_CHECK(MakeCombo(oFrom, oHost, 1101) && MakeCombo(oTo, oHost, 1102));
        FillCombo ( oFrom );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        CComboBox_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 3);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);

        // A body with no CurSel: the old code declared one into it
        P3PmsgItem oBare ( L"Combo", P3PmsgData() );
        oBare.r_Desc() += P3PmsgItem ( L"only", P3PmsgData((INT32)1) );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBare), 1);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed());
    }
}

// ---------------------------------------------------------------------------
// CListCtrl_Serialise / CListCtrl_Deserialise
// ---------------------------------------------------------------------------

struct ListState
{
    std::vector<CString>   vColText;
    std::vector<int>       vColWidth, vColFmt, vOrder;
    std::vector<CString>   vCells;       // row by row, every column
    std::vector<DWORD_PTR> vData;
    std::vector<int>       vSelected;
    int                    nFocus = -1;
    bool operator == ( const ListState& o ) const
    {
        return vColText == o.vColText && vColWidth == o.vColWidth &&
               vColFmt  == o.vColFmt  && vOrder    == o.vOrder    &&
               vCells   == o.vCells   && vData     == o.vData     &&
               vSelected == o.vSelected && nFocus == o.nFocus;
    }
};

static ListState ListSnapshot ( CListCtrl& oList )
{
    ListState oState;
    const int nCols = oList.GetHeaderCtrl()->GetItemCount();
    for ( int c = 0; c < nCols; c++ )
    {
      TCHAR    szText[256] = { 0 };
      LVCOLUMN oColumn     = { 0 };
      oColumn.mask       = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
      oColumn.pszText    = szText;
      oColumn.cchTextMax = ARRAYSIZE(szText);
      oList.GetColumn ( c, &oColumn );
      oState.vColText.push_back ( szText );
      oState.vColWidth.push_back ( oColumn.cx );
      oState.vColFmt.push_back ( oColumn.fmt & LVCFMT_JUSTIFYMASK );
    }
    oState.vOrder.resize ( nCols );
    if ( nCols )
      oList.GetColumnOrderArray ( oState.vOrder.data(), nCols );
    for ( int r = 0; r < oList.GetItemCount(); r++ )
    {
      for ( int c = 0; c < (nCols ? nCols : 1); c++ )
        oState.vCells.push_back ( oList.GetItemText(r, c) );
      oState.vData.push_back ( oList.GetItemData(r) );
      if ( oList.GetItemState(r, LVIS_SELECTED) & LVIS_SELECTED )
        oState.vSelected.push_back ( r );
    }
    oState.nFocus = oList.GetNextItem ( -1, LVNI_FOCUSED );
    return oState;
}

static bool MakeList ( CListCtrl& oList, ControlHost& oHost, UINT nID )
{
    return oList.Create ( WS_CHILD | LVS_REPORT | LVS_SHOWSELALWAYS
                        , CRect(0, 0, 300, 200), oHost.Parent(), nID ) != FALSE;
}

// The reference content: three columns with three alignments, reordered on
// screen; three rows, the second with an empty cell; two rows selected and
// the last one focused.
static void FillList ( CListCtrl& oList )
{
    oList.InsertColumn ( 0, _T("Name"),  LVCFMT_LEFT,   120 );
    oList.InsertColumn ( 1, _T("Value"), LVCFMT_RIGHT,   80 );
    oList.InsertColumn ( 2, _T("Note"),  LVCFMT_CENTER,  60 );
    int iaOrder[3] = { 2, 0, 1 };
    oList.SetColumnOrderArray ( 3, iaOrder );
    const TCHAR *aRows[3][3] = { { _T("r0"), _T("v0"), _T("n0") }
                               , { _T("r1"), _T("v1"), _T("")   }
                               , { _T("r2"), _T("v2"), _T("n2") } };
    for ( int r = 0; r < 3; r++ )
    {
      oList.InsertItem ( LVIF_TEXT | LVIF_PARAM, r, aRows[r][0], 0, 0, 0, 100 * (r+1) );
      oList.SetItemText ( r, 1, aRows[r][1] );
      oList.SetItemText ( r, 2, aRows[r][2] );
    }
    oList.SetItemState ( 1, LVIS_SELECTED, LVIS_SELECTED );
    oList.SetItemState ( 2, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED );
}

// Finds a child item by name, for the cases that break one field of a body
static P3PmsgItem ChildOf ( P3PmsgItem& oItem, LPCWSTR lpszName )
{
    return P3PmsgItem ( oItem.r_Desc().SelectObject ( lpszName ) );
}

static void ListPair_Cases()
{
    TF_CASE("list pair: round trip (columns, order, rows, item data, selection, focus)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1201) && MakeList(oTo, oHost, 1202));
        FillList ( oFrom );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListCtrl_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 3);
        const ListState oWant = ListSnapshot ( oFrom );
        const ListState oGot  = ListSnapshot ( oTo );
        TF_CHECK(oGot.vColText  == oWant.vColText);
        TF_CHECK(oGot.vColWidth == oWant.vColWidth);
        TF_CHECK(oGot.vColFmt   == oWant.vColFmt);
        TF_CHECK(oGot.vOrder    == oWant.vOrder);
        TF_CHECK(oGot.vCells    == oWant.vCells);
        TF_CHECK(oGot.vData     == oWant.vData);
        TF_CHECK(oGot.vSelected == oWant.vSelected);
        TF_CHECK_EQ(oGot.nFocus, 2);
        TF_CHECK(oGot == oWant);
    }

    TF_CASE("list pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1201) && MakeList(oTo, oHost, 1202));
        FillList ( oFrom );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        CListCtrl_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 3);
        const ListState oOnce = ListSnapshot ( oTo );
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(ListSnapshot(oTo) == oOnce);
        TF_CHECK_EQ(oTo.GetHeaderCtrl()->GetItemCount(), 3);
        TF_CHECK_EQ(oTo.GetItemCount(), 3);
        // Serialising into the same item again replaces its rows
        oFrom.DeleteItem ( 0 );
        TF_CHECK_EQ(CListCtrl_Serialise(oFrom, oBody), 2);
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 2);
        TF_CHECK(ListSnapshot(oTo) == ListSnapshot(oFrom));
    }

    TF_CASE("list pair: replace (existing columns and rows are gone; no rows clears rows)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo, oColsOnly;
        TF_CHECK(MakeList(oFrom, oHost, 1201) && MakeList(oTo, oHost, 1202)
              && MakeList(oColsOnly, oHost, 1203));
        FillList ( oFrom );
        oTo.InsertColumn ( 0, _T("Old A"), LVCFMT_LEFT, 40 );
        oTo.InsertColumn ( 1, _T("Old B"), LVCFMT_LEFT, 40 );
        for ( int r = 0; r < 5; r++ )
          oTo.InsertItem ( r, _T("old") );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        CListCtrl_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(ListSnapshot(oTo) == ListSnapshot(oFrom));

        oColsOnly.InsertColumn ( 0, _T("Only"), LVCFMT_LEFT, 90 );
        P3PmsgItem oBodyNoRows ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListCtrl_Serialise(oColsOnly, oBodyNoRows), 0);
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBodyNoRows), 0);
        TF_CHECK_EQ(oTo.GetItemCount(), 0);
        TF_CHECK_EQ(oTo.GetHeaderCtrl()->GetItemCount(), 1);
        TF_CHECK(ListSnapshot(oTo) == ListSnapshot(oColsOnly));
    }

    TF_CASE("list pair: rejection (newer @v, bad sizes, types and ranges leave the control unchanged)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1201) && MakeList(oTo, oHost, 1202));
        FillList ( oFrom );
        oTo.InsertColumn ( 0, _T("Keep"), LVCFMT_LEFT, 70 );
        oTo.InsertItem ( 0, _T("kept") );
        oTo.SetItemData ( 0, 9 );
        const ListState oKept = ListSnapshot ( oTo );

        // Each sub-case breaks ONE field of a good body. It first proves the
        // break reached the body (the image changed), so a mutation that went
        // to a copy cannot pass as a rejection.
        auto Check = [&]( const char *pszWhat, P3PmsgItem& oBody, const std::string& strGood )
        {
            const bool bChanged = BodyImage ( oBody ) != strGood;
            const int  nResult  = CListCtrl_Deserialise ( oTo, oBody );
            const bool bKept    = ListSnapshot ( oTo ) == oKept;
            if ( !bChanged || nResult != -1 || !bKept )
              printf ( "      list rejection [%s]: body changed=%d result=%d control kept=%d\n"
                     , pszWhat, (int)bChanged, nResult, (int)bKept );
            TF_CHECK(bChanged);
            TF_CHECK_EQ(nResult, -1);
            TF_CHECK(bKept);
        };
        auto Good = [&]( P3PmsgItem& oBody ) { CListCtrl_Serialise ( oFrom, oBody ); return BodyImage ( oBody ); };

        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          SetAttrInt ( b, L"v", 2 );
          Check ( "newer @v", b, g ); }
        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          SetAttrInt ( b, L"Focus", 3 );
          Check ( "focus past the last row", b, g ); }
        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          P3PmsgItem oCols = ChildOf ( b, L"Columns" );
          P3PmsgCurs oCurs ( oCols.r_Desc() ); oCurs.Goto ( 1 );
          oCurs.r_item().r_data() = P3PmsgData((INT32)40000);
          Check ( "column too wide", b, g ); }
        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          P3PmsgItem oCols = ChildOf ( b, L"Columns" );
          P3PmsgCurs oCurs ( oCols.r_Desc() ); oCurs.Goto ( 2 );
          SetAttrInt ( oCurs.r_item(), L"pos", 1 );                     // column 0 is already at 1
          Check ( "two columns at one position", b, g ); }
        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          P3PmsgItem oCols = ChildOf ( b, L"Columns" );
          P3PmsgCurs oCurs ( oCols.r_Desc() ); oCurs.Goto ( 0 );
          SetAttrInt ( oCurs.r_item(), L"fmt", 0x400 );
          Check ( "format is not an alignment", b, g ); }
        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          P3PmsgItem oRows = ChildOf ( b, L"Rows" );
          P3PmsgCurs oCurs ( oRows.r_Desc() ); oCurs.Goto ( 2 );
          oCurs.r_item().r_Desc() += P3PmsgItem ( L"extra", P3PmsgData() );
          Check ( "more cells than columns", b, g ); }
        { P3PmsgItem b ( L"List", P3PmsgData() ); const std::string g = Good ( b );
          P3PmsgItem oRows = ChildOf ( b, L"Rows" );
          P3PmsgCurs oCurs ( oRows.r_Desc() ); oCurs.Goto ( 2 );
          oCurs.r_item().r_data() = P3PmsgData(L"not data");
          Check ( "item data of the wrong type", b, g ); }
    }

    TF_CASE("list pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1201) && MakeList(oTo, oHost, 1202));
        FillList ( oFrom );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        CListCtrl_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        // A rejected body is not touched either
        SetAttrInt ( oBody, L"v", 2 );
        const std::string strRejected = BodyImage ( oBody );
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), -1);
        TF_CHECK_EQ(BodyImage(oBody), strRejected);
    }

    TF_CASE("list pair: a single-selection list refuses two selected rows, and takes one (R8, F3)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1201) &&
                 oTo.Create ( WS_CHILD | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL
                            , CRect(0, 0, 300, 200), oHost.Parent(), 1202 ) != FALSE);
        FillList ( oFrom );                                 // rows 1 and 2 selected
        oTo.InsertColumn ( 0, _T("before"), LVCFMT_LEFT, 40 );
        oTo.InsertItem ( 0, _T("before") );
        const ListState oBefore = ListSnapshot ( oTo );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListCtrl_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), -1);
        TF_CHECK(ListSnapshot(oTo) == oBefore);
        // One selected row is what such a list shows
        oFrom.SetItemState ( 1, 0, LVIS_SELECTED );
        P3PmsgItem oOne ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListCtrl_Serialise(oFrom, oOne), 3);
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oOne), 3);
        TF_CHECK(ListSnapshot(oTo).vSelected == std::vector<int>{ 2 });
    }
}

// ---------------------------------------------------------------------------
// CListCtrl_SerialiseHeader / CListCtrl_DeserialiseHeader
// ---------------------------------------------------------------------------

static std::vector<int> Widths ( CListCtrl& oList )
{
    std::vector<int> v;
    for ( int c = 0; c < oList.GetHeaderCtrl()->GetItemCount(); c++ )
      v.push_back ( oList.GetColumnWidth(c) );
    return v;
}

static void ThreeColumns ( CListCtrl& oList, int a, int b, int c )
{
    oList.InsertColumn ( 0, _T("A"), LVCFMT_LEFT, a );
    oList.InsertColumn ( 1, _T("B"), LVCFMT_LEFT, b );
    oList.InsertColumn ( 2, _T("C"), LVCFMT_LEFT, c );
}

static void HeaderPair_Cases()
{
    TF_CASE("header pair: round trip (widths)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1301) && MakeList(oTo, oHost, 1302));
        ThreeColumns ( oFrom, 110, 70, 35 );
        ThreeColumns ( oTo,    20, 20, 20 );
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        TF_CHECK(CListCtrl_SerialiseHeader(oFrom, oBody));
        TF_CHECK(CListCtrl_DeserialiseHeader(oTo, oBody));
        TF_CHECK(Widths(oTo) == Widths(oFrom));
    }

    TF_CASE("header pair: idempotence")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1301) && MakeList(oTo, oHost, 1302));
        ThreeColumns ( oFrom, 110, 70, 35 );
        ThreeColumns ( oTo,    20, 20, 20 );
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        CListCtrl_SerialiseHeader ( oFrom, oBody );
        TF_CHECK(CListCtrl_DeserialiseHeader(oTo, oBody));
        const std::vector<int> vOnce = Widths ( oTo );
        TF_CHECK(CListCtrl_DeserialiseHeader(oTo, oBody));
        TF_CHECK(Widths(oTo) == vOnce);
    }

    TF_CASE("header pair: replace (every width the body names is set; extra columns keep theirs)")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1301) && MakeList(oTo, oHost, 1302));
        oFrom.InsertColumn ( 0, _T("A"), LVCFMT_LEFT, 90 );
        oFrom.InsertColumn ( 1, _T("B"), LVCFMT_LEFT, 45 );
        ThreeColumns ( oTo, 20, 20, 33 );
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        CListCtrl_SerialiseHeader ( oFrom, oBody );
        TF_CHECK(CListCtrl_DeserialiseHeader(oTo, oBody));
        TF_CHECK(Widths(oTo) == (std::vector<int>{ 90, 45, 33 }));
    }

    TF_CASE("header pair: rejection (truncated blob, wrong type, newer @v, bad width)")
    {
        ControlHost oHost;
        CListCtrl   oTo;
        TF_CHECK(MakeList(oTo, oHost, 1302));
        ThreeColumns ( oTo, 20, 21, 22 );
        const std::vector<int> vKept = Widths ( oTo );

        { int ia[3] = { 3, 50, 60 };                         // count 3, two widths stored
          P3PmsgItem b ( L"Header", P3PmsgData((void*)ia, sizeof(ia)) );
          TF_CHECK(!CListCtrl_DeserialiseHeader(oTo, b));
          TF_CHECK(Widths(oTo) == vKept); }
        { int ia[2] = { 1, 50 };                             // not a whole number of ints
          P3PmsgItem b ( L"Header", P3PmsgData((void*)ia, sizeof(ia) - 1) );
          TF_CHECK(!CListCtrl_DeserialiseHeader(oTo, b));
          TF_CHECK(Widths(oTo) == vKept); }
        { P3PmsgItem b ( L"Header", P3PmsgData((INT32)3) );  // not a blob
          TF_CHECK(!CListCtrl_DeserialiseHeader(oTo, b));
          TF_CHECK(Widths(oTo) == vKept); }
        { int ia[3] = { 2, 50, -1 };                         // negative width, last
          P3PmsgItem b ( L"Header", P3PmsgData((void*)ia, sizeof(ia)) );
          TF_CHECK(!CListCtrl_DeserialiseHeader(oTo, b));
          TF_CHECK(Widths(oTo) == vKept); }
        { int ia[3] = { 2, 50, 60 };                         // newer layout
          P3PmsgItem b ( L"Header", P3PmsgData((void*)ia, sizeof(ia)) );
          SetAttrInt ( b, L"v", 2 );
          TF_CHECK(!CListCtrl_DeserialiseHeader(oTo, b));
          TF_CHECK(Widths(oTo) == vKept); }
        { int ia[3] = { 2, 50, 60 };                         // unversioned: still read
          P3PmsgItem b ( L"Header", P3PmsgData((void*)ia, sizeof(ia)) );
          TF_CHECK(CListCtrl_DeserialiseHeader(oTo, b));
          TF_CHECK(Widths(oTo) == (std::vector<int>{ 50, 60, 22 })); }
    }

    TF_CASE("header pair: input untouched")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1301) && MakeList(oTo, oHost, 1302));
        ThreeColumns ( oFrom, 110, 70, 35 );
        ThreeColumns ( oTo,    20, 20, 20 );
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        CListCtrl_SerialiseHeader ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(CListCtrl_DeserialiseHeader(oTo, oBody));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
    }
}

// ---------------------------------------------------------------------------
// CEdit_Serialise / CEdit_Deserialise
// ---------------------------------------------------------------------------

struct EditState
{
    CString strText;
    int     nStart = 0, nEnd = 0;
    bool    bReadOnly = false;
    bool operator == ( const EditState& o ) const
    { return strText == o.strText && nStart == o.nStart && nEnd == o.nEnd && bReadOnly == o.bReadOnly; }
};

static EditState EditSnapshot ( CEdit& oEdit )
{
    EditState oState;
    oEdit.GetWindowText ( oState.strText );
    oEdit.GetSel ( oState.nStart, oState.nEnd );
    oState.bReadOnly = ( oEdit.GetStyle() & ES_READONLY ) != 0;
    return oState;
}

static bool MakeEdit ( CEdit& oEdit, ControlHost& oHost, UINT nID, DWORD dwExtra = 0 )
{
    return oEdit.Create ( WS_CHILD | ES_AUTOHSCROLL | dwExtra
                        , CRect(0, 0, 200, 24), oHost.Parent(), nID ) != FALSE;
}

// The reference content: text with a character outside the BMP, a selection
// in the middle, and read-only on
static void FillEdit ( CEdit& oEdit )
{
    oEdit.SetWindowText ( L"Gr\u00fc\u00dfe \U0001F600 hub" );
    oEdit.SetSel ( 3, 8, TRUE );
    oEdit.SetReadOnly ( TRUE );
}

static void EditPair_Cases()
{
    TF_CASE("edit pair: round trip (text, selection, read-only)")
    {
        ControlHost oHost;
        CEdit       oFrom, oTo;
        TF_CHECK(MakeEdit(oFrom, oHost, 1301) && MakeEdit(oTo, oHost, 1302));
        FillEdit ( oFrom );
        P3PmsgItem oBody ( L"Edit", P3PmsgData() );
        const int nLength = CEdit_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(nLength, oFrom.GetWindowTextLength());
        TF_CHECK_EQ(CEdit_Deserialise(oTo, oBody), nLength);
        TF_CHECK(EditSnapshot(oTo) == EditSnapshot(oFrom));
        TF_CHECK(EditSnapshot(oTo).bReadOnly);

        // Multi-line text keeps its line breaks
        CEdit oMultiFrom, oMultiTo;
        TF_CHECK(MakeEdit(oMultiFrom, oHost, 1303, ES_MULTILINE) && MakeEdit(oMultiTo, oHost, 1304, ES_MULTILINE));
        oMultiFrom.SetWindowText ( L"one\r\ntwo\r\nthree" );
        P3PmsgItem oMulti ( L"Edit", P3PmsgData() );
        TF_CHECK_EQ(CEdit_Serialise(oMultiFrom, oMulti), 15);     // CR LF counts two
        TF_CHECK_EQ(CEdit_Deserialise(oMultiTo, oMulti), 15);
        TF_CHECK_EQ(oMultiTo.GetLineCount(), 3);
    }

    TF_CASE("edit pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CEdit       oFrom, oTo;
        TF_CHECK(MakeEdit(oFrom, oHost, 1301) && MakeEdit(oTo, oHost, 1302));
        FillEdit ( oFrom );
        P3PmsgItem oBody ( L"Edit", P3PmsgData() );
        CEdit_Serialise ( oFrom, oBody );
        TF_CHECK(CEdit_Deserialise(oTo, oBody) > 0);
        const EditState oOnce = EditSnapshot ( oTo );
        TF_CHECK(CEdit_Deserialise(oTo, oBody) > 0);
        TF_CHECK(EditSnapshot(oTo) == oOnce);
        // Serialising into the same item again replaces text and selection
        oFrom.SetReadOnly ( FALSE );
        oFrom.SetWindowText ( L"short" );
        oFrom.SetSel ( 1, 2, TRUE );
        TF_CHECK_EQ(CEdit_Serialise(oFrom, oBody), 5);
        TF_CHECK_EQ(CEdit_Deserialise(oTo, oBody), 5);
        TF_CHECK(EditSnapshot(oTo) == EditSnapshot(oFrom));
        TF_CHECK_EQ(CControl_ChildCount(oBody), 1);       // one Text, not two
    }

    TF_CASE("edit pair: replace (text, selection and read-only all follow the body; no Text clears)")
    {
        ControlHost oHost;
        CEdit       oFrom, oTo;
        TF_CHECK(MakeEdit(oFrom, oHost, 1301) && MakeEdit(oTo, oHost, 1302));
        oFrom.SetWindowText ( L"new" );
        oFrom.SetSel ( 0, 0, TRUE );
        oTo.SetWindowText ( L"a much longer old text" );
        oTo.SetSel ( 2, 10, TRUE );
        oTo.SetReadOnly ( TRUE );
        P3PmsgItem oBody ( L"Edit", P3PmsgData() );
        CEdit_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CEdit_Deserialise(oTo, oBody), 3);
        TF_CHECK(EditSnapshot(oTo) == EditSnapshot(oFrom));
        TF_CHECK(!EditSnapshot(oTo).bReadOnly);

        // A body with nothing in it: empty text, no selection, writable
        oTo.SetWindowText ( L"old" );
        oTo.SetReadOnly ( TRUE );
        P3PmsgItem oBare ( L"Edit", P3PmsgData() );
        TF_CHECK_EQ(CEdit_Deserialise(oTo, oBare), 0);
        TF_CHECK_EQ(oTo.GetWindowTextLength(), 0);
        TF_CHECK(!EditSnapshot(oTo).bReadOnly);
    }

    TF_CASE("edit pair: rejection (newer @v, bad types, selection, read-only, over-long text)")
    {
        ControlHost oHost;
        CEdit       oFrom, oTo;
        TF_CHECK(MakeEdit(oFrom, oHost, 1301) && MakeEdit(oTo, oHost, 1302));
        FillEdit ( oFrom );
        oTo.SetWindowText ( L"keep me" );
        oTo.SetSel ( 1, 4, TRUE );
        const EditState oKept = EditSnapshot ( oTo );
        auto Fresh = [&]( P3PmsgItem& oBody ) { CEdit_Serialise ( oFrom, oBody ); };

        { P3PmsgItem b ( L"Edit", P3PmsgData() ); Fresh ( b ); SetAttrInt ( b, L"v", 2 );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        { P3PmsgItem b ( L"Edit", P3PmsgData() ); Fresh ( b ); SetAttrInt ( b, L"SelEnd", 999 );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        { P3PmsgItem b ( L"Edit", P3PmsgData() ); Fresh ( b ); SetAttrInt ( b, L"Sel", -1 );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        { P3PmsgItem b ( L"Edit", P3PmsgData() ); Fresh ( b ); SetAttrInt ( b, L"Sel", 6 ); SetAttrInt ( b, L"SelEnd", 5 );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        { P3PmsgItem b ( L"Edit", P3PmsgData() ); Fresh ( b ); SetAttrInt ( b, L"ReadOnly", 2 );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        { P3PmsgItem b ( L"Edit", P3PmsgData() ); Fresh ( b );
          b.r_Attr().DeclareItem ( L"Sel", P3PmsgData(L"0"), true );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        // Text of the wrong type
        { P3PmsgItem b ( L"Edit", P3PmsgData() );
          b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((INT32)42) );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1); TF_CHECK(EditSnapshot(oTo) == oKept); }
        // Text longer than this control accepts
        {
          oTo.SetLimitText ( 8 );
          P3PmsgItem b ( L"Edit", P3PmsgData() );
          b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"nine char") );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, b), -1);
          TF_CHECK(EditSnapshot(oTo) == oKept);
          P3PmsgItem c ( L"Edit", P3PmsgData() );
          c.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"eight ch") );
          TF_CHECK_EQ(CEdit_Deserialise(oTo, c), 8);          // at the limit is fine
        }
    }

    TF_CASE("edit pair: input untouched; a password field is never serialised")
    {
        ControlHost oHost;
        CEdit       oFrom, oTo, oSecret;
        TF_CHECK(MakeEdit(oFrom, oHost, 1301) && MakeEdit(oTo, oHost, 1302)
              && MakeEdit(oSecret, oHost, 1303, ES_PASSWORD));
        FillEdit ( oFrom );
        P3PmsgItem oBody ( L"Edit", P3PmsgData() );
        CEdit_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(CEdit_Deserialise(oTo, oBody) > 0);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);

        // A bare body is read without anything being declared in it
        P3PmsgItem oBare ( L"Edit", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CEdit_Deserialise(oTo, oBare), 0);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed());
        TF_CHECK(!oBare.IsDescendant());

        // The password: refused, and the body it was offered stays as it was
        oSecret.SetWindowText ( L"hunter2" );
        P3PmsgItem oLeak ( L"Edit", P3PmsgData() );
        const std::string strLeak = BodyImage ( oLeak );
        TF_CHECK_EQ(CEdit_Serialise(oSecret, oLeak), -1);
        TF_CHECK_EQ(BodyImage(oLeak), strLeak);
        // Writing INTO a password field is allowed
        TF_CHECK(CEdit_Deserialise(oSecret, oBody) > 0);
    }
}

// ---------------------------------------------------------------------------
// CStatic_Serialise / CStatic_Deserialise
// ---------------------------------------------------------------------------

// The system's own images (hResources NULL), so the suite needs no resources
constexpr int kIconInfo    = 32516;     // OIC_INFORMATION
constexpr int kIconWarning = 32515;     // OIC_WARNING
constexpr int kBmpClose    = 32754;     // OBM_CLOSE
constexpr int kBmpCheck    = 32760;     // OBM_CHECK

struct StaticState
{
    CString strText;
    HANDLE  hImage = nullptr;
    bool operator == ( const StaticState& o ) const
    { return strText == o.strText && hImage == o.hImage; }
};

static StaticState StaticSnapshot ( CStatic& oStatic )
{
    StaticState oState;
    oStatic.GetWindowText ( oState.strText );
    switch ( oStatic.GetStyle() & SS_TYPEMASK )
    {
      case SS_ICON:   oState.hImage = (HANDLE)oStatic.SendMessage ( STM_GETIMAGE, IMAGE_ICON );   break;
      case SS_BITMAP: oState.hImage = (HANDLE)oStatic.SendMessage ( STM_GETIMAGE, IMAGE_BITMAP ); break;
    }
    return oState;
}

static bool MakeStatic ( CStatic& oStatic, ControlHost& oHost, UINT nID, DWORD dwType = SS_LEFT )
{
    return oStatic.Create ( _T(""), WS_CHILD | dwType, CRect(0, 0, 200, 40), oHost.Parent(), nID ) != FALSE;
}

// A body that sets an image by ID, as a hub would write it
static P3PmsgItem ImageBody ( int nKind, int nId )
{
    P3PmsgItem oBody ( L"Static", P3PmsgData() );
    SetAttrInt ( oBody, L"Image", nKind );
    if ( nKind != CStatic_ImageNone )
      SetAttrInt ( oBody, L"ImageId", nId );
    return oBody;
}

static bool HasAttr ( const P3PmsgItem& oItem, LPCWSTR lpszName )
{
    int  nValue   = 0;
    bool bPresent = false;
    return CControl_ReadAttrInt ( oItem, lpszName, nValue, bPresent ) && bPresent;
}

static int AttrInt ( const P3PmsgItem& oItem, LPCWSTR lpszName )
{
    int  nValue   = -12345;
    bool bPresent = false;
    CControl_ReadAttrInt ( oItem, lpszName, nValue, bPresent );
    return nValue;
}

static void StaticPair_Cases()
{
    TF_CASE("static pair: round trip (text; an icon and a bitmap by resource ID)")
    {
        ControlHost oHost;
        CStatic     oFrom, oTo;
        TF_CHECK(MakeStatic(oFrom, oHost, 1401) && MakeStatic(oTo, oHost, 1402));
        oFrom.SetWindowText ( L"Gr\u00fc\u00dfe \U0001F600 hub" );
        P3PmsgItem oBody ( L"Static", P3PmsgData() );
        const int nLength = CStatic_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(nLength, oFrom.GetWindowTextLength());
        TF_CHECK(!HasAttr(oBody, L"Image"));                // a text label carries no image
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oBody, nullptr), nLength);
        TF_CHECK(StaticSnapshot(oTo) == StaticSnapshot(oFrom));

        // Icon: set by ID, serialised back with that ID, applied to another
        CStatic oIconFrom, oIconTo;
        TF_CHECK(MakeStatic(oIconFrom, oHost, 1403, SS_ICON) && MakeStatic(oIconTo, oHost, 1404, SS_ICON));
        TF_CHECK_EQ(CStatic_Deserialise(oIconFrom, ImageBody(CStatic_ImageIcon, kIconInfo), nullptr), 0);
        TF_CHECK(StaticSnapshot(oIconFrom).hImage != nullptr);
        P3PmsgItem oIcon ( L"Static", P3PmsgData() );
        TF_CHECK_EQ(CStatic_Serialise(oIconFrom, oIcon), 0);
        TF_CHECK_EQ(AttrInt(oIcon, L"Image"), CStatic_ImageIcon);
        TF_CHECK_EQ(AttrInt(oIcon, L"ImageId"), kIconInfo);
        TF_CHECK_EQ(CControl_ChildCount(oIcon), 0);         // no Text for an image control
        TF_CHECK_EQ(CStatic_Deserialise(oIconTo, oIcon, nullptr), 0);
        TF_CHECK(StaticSnapshot(oIconTo) == StaticSnapshot(oIconFrom));   // shared: the same handle

        // Bitmap
        CStatic oBmpFrom, oBmpTo;
        TF_CHECK(MakeStatic(oBmpFrom, oHost, 1405, SS_BITMAP) && MakeStatic(oBmpTo, oHost, 1406, SS_BITMAP));
        TF_CHECK_EQ(CStatic_Deserialise(oBmpFrom, ImageBody(CStatic_ImageBitmap, kBmpClose), nullptr), 0);
        TF_CHECK(StaticSnapshot(oBmpFrom).hImage != nullptr);
        P3PmsgItem oBmp ( L"Static", P3PmsgData() );
        CStatic_Serialise ( oBmpFrom, oBmp );
        TF_CHECK_EQ(AttrInt(oBmp, L"Image"), CStatic_ImageBitmap);
        TF_CHECK_EQ(AttrInt(oBmp, L"ImageId"), kBmpClose);
        TF_CHECK_EQ(CStatic_Deserialise(oBmpTo, oBmp, nullptr), 0);
        TF_CHECK(StaticSnapshot(oBmpTo).hImage != nullptr);
    }

    TF_CASE("static pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CStatic     oFrom, oTo, oIcon;
        TF_CHECK(MakeStatic(oFrom, oHost, 1401) && MakeStatic(oTo, oHost, 1402)
              && MakeStatic(oIcon, oHost, 1403, SS_ICON));
        oFrom.SetWindowText ( L"status: ready" );
        P3PmsgItem oBody ( L"Static", P3PmsgData() );
        CStatic_Serialise ( oFrom, oBody );
        TF_CHECK(CStatic_Deserialise(oTo, oBody, nullptr) > 0);
        const StaticState oOnce = StaticSnapshot ( oTo );
        TF_CHECK(CStatic_Deserialise(oTo, oBody, nullptr) > 0);
        TF_CHECK(StaticSnapshot(oTo) == oOnce);
        // Serialising into the same item again replaces the text
        oFrom.SetWindowText ( L"busy" );
        TF_CHECK_EQ(CStatic_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oBody, nullptr), 4);
        TF_CHECK(StaticSnapshot(oTo) == StaticSnapshot(oFrom));
        TF_CHECK_EQ(CControl_ChildCount(oBody), 1);       // one Text, not two

        // The same image twice: the same handle shown, and nothing leaked
        // into the properties (the recorded ID still serialises)
        const P3PmsgItem oImg = ImageBody ( CStatic_ImageIcon, kIconWarning );
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, oImg, nullptr), 0);
        const StaticState oIconOnce = StaticSnapshot ( oIcon );
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, oImg, nullptr), 0);
        TF_CHECK(StaticSnapshot(oIcon) == oIconOnce);
        P3PmsgItem oBack ( L"Static", P3PmsgData() );
        CStatic_Serialise ( oIcon, oBack );
        TF_CHECK_EQ(AttrInt(oBack, L"ImageId"), kIconWarning);
    }

    TF_CASE("static pair: replace (text follows the body; Image 0 clears; no Image keeps the program's)")
    {
        ControlHost oHost;
        CStatic     oTo, oIcon;
        TF_CHECK(MakeStatic(oTo, oHost, 1402) && MakeStatic(oIcon, oHost, 1403, SS_ICON));
        oTo.SetWindowText ( L"a much longer old label" );
        P3PmsgItem oBody ( L"Static", P3PmsgData() );
        oBody.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"new") );
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oBody, nullptr), 3);
        TF_CHECK(StaticSnapshot(oTo).strText == L"new");
        // No Text clears the text
        P3PmsgItem oBare ( L"Static", P3PmsgData() );
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oBare, nullptr), 0);
        TF_CHECK_EQ(oTo.GetWindowTextLength(), 0);

        // An image from the body replaces the one before it
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, ImageBody(CStatic_ImageIcon, kIconInfo), nullptr), 0);
        const HANDLE hInfo = StaticSnapshot(oIcon).hImage;
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, ImageBody(CStatic_ImageIcon, kIconWarning), nullptr), 0);
        TF_CHECK(StaticSnapshot(oIcon).hImage != nullptr && StaticSnapshot(oIcon).hImage != hInfo);
        // Image 0 clears it, and serialises back as 0
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, ImageBody(CStatic_ImageNone, 0), nullptr), 0);
        TF_CHECK(StaticSnapshot(oIcon).hImage == nullptr);
        P3PmsgItem oNone ( L"Static", P3PmsgData() );
        CStatic_Serialise ( oIcon, oNone );
        TF_CHECK(HasAttr(oNone, L"Image"));
        TF_CHECK_EQ(AttrInt(oNone, L"Image"), CStatic_ImageNone);

        // The program sets its own icon: no ID is known, so none is written,
        // and a body with no Image leaves the program's icon alone
        const HICON hOwn = (HICON)::LoadImageW ( nullptr, MAKEINTRESOURCEW(kIconInfo), IMAGE_ICON
                                               , 0, 0, LR_SHARED | LR_DEFAULTSIZE );
        oIcon.SetIcon ( hOwn );
        P3PmsgItem oOwn ( L"Static", P3PmsgData() );
        CStatic_Serialise ( oIcon, oOwn );
        TF_CHECK(!HasAttr(oOwn, L"Image"));
        TF_CHECK(!HasAttr(oOwn, L"ImageId"));
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, oBare, nullptr), 0);
        TF_CHECK(StaticSnapshot(oIcon).hImage == (HANDLE)hOwn);
        // and an item that once carried an image loses it when re-serialised
        CStatic_Serialise ( oIcon, oNone );
        TF_CHECK(!HasAttr(oNone, L"Image"));
    }

    TF_CASE("static pair: rejection (newer @v, bad types, kinds, IDs, missing image, text on an image)")
    {
        ControlHost oHost;
        CStatic     oTo, oIcon, oBmp;
        TF_CHECK(MakeStatic(oTo, oHost, 1402) && MakeStatic(oIcon, oHost, 1403, SS_ICON)
              && MakeStatic(oBmp, oHost, 1404, SS_BITMAP));
        oTo.SetWindowText ( L"keep me" );
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, ImageBody(CStatic_ImageIcon, kIconInfo), nullptr), 0);
        TF_CHECK_EQ(CStatic_Deserialise(oBmp,  ImageBody(CStatic_ImageBitmap, kBmpCheck), nullptr), 0);
        const StaticState oKept = StaticSnapshot ( oTo ), oIconKept = StaticSnapshot ( oIcon )
                        , oBmpKept = StaticSnapshot ( oBmp );
        auto Reject = [&]( CStatic& oCtrl, const P3PmsgItem& b, const StaticState& oWas )
        {
            TF_CHECK_EQ(CStatic_Deserialise(oCtrl, b, nullptr), -1);
            TF_CHECK(StaticSnapshot(oCtrl) == oWas);
        };

        { P3PmsgItem b ( L"Static", P3PmsgData() ); b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"x") );
          SetAttrInt ( b, L"v", 2 ); Reject ( oTo, b, oKept ); }
        { P3PmsgItem b ( L"Static", P3PmsgData() ); b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((INT32)42) );
          Reject ( oTo, b, oKept ); }
        { CString strLong ( L'x', CStatic_DeserialiseMaxChars + 1 );
          P3PmsgItem b ( L"Static", P3PmsgData() ); b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((LPCWSTR)strLong) );
          Reject ( oTo, b, oKept ); }
        // Kinds: unknown, and one the control cannot show (both ways)
        Reject ( oIcon, ImageBody ( 3, kIconInfo ), oIconKept );
        Reject ( oIcon, ImageBody ( -1, kIconInfo ), oIconKept );
        Reject ( oIcon, ImageBody ( CStatic_ImageBitmap, kBmpClose ), oIconKept );
        Reject ( oBmp,  ImageBody ( CStatic_ImageIcon, kIconInfo ), oBmpKept );
        Reject ( oTo,   ImageBody ( CStatic_ImageIcon, kIconInfo ), oKept );
        // IDs: missing, out of range, wrong type
        { P3PmsgItem b ( L"Static", P3PmsgData() ); SetAttrInt ( b, L"Image", CStatic_ImageIcon );
          Reject ( oIcon, b, oIconKept ); }
        Reject ( oIcon, ImageBody ( CStatic_ImageIcon, 0 ),      oIconKept );
        Reject ( oIcon, ImageBody ( CStatic_ImageIcon, 0x10000 ), oIconKept );
        Reject ( oIcon, ImageBody ( CStatic_ImageIcon, -5 ),     oIconKept );
        { P3PmsgItem b ( L"Static", P3PmsgData() ); SetAttrInt ( b, L"Image", CStatic_ImageIcon );
          b.r_Attr().DeclareItem ( L"ImageId", P3PmsgData(L"32516"), true );
          Reject ( oIcon, b, oIconKept ); }
        { P3PmsgItem b ( L"Static", P3PmsgData() ); b.r_Attr().DeclareItem ( L"Image", P3PmsgData(L"1"), true );
          Reject ( oIcon, b, oIconKept ); }
        // An ID with no such resource
        Reject ( oIcon, ImageBody ( CStatic_ImageIcon, 1 ), oIconKept );
        Reject ( oBmp,  ImageBody ( CStatic_ImageBitmap, 1 ), oBmpKept );
        // Text for an image control (Windows would read it as a resource name)
        { P3PmsgItem b = ImageBody ( CStatic_ImageIcon, kIconWarning );
          b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"#32515") );
          Reject ( oIcon, b, oIconKept ); }
        // After all that, the recorded image still serialises
        P3PmsgItem oBack ( L"Static", P3PmsgData() );
        CStatic_Serialise ( oIcon, oBack );
        TF_CHECK_EQ(AttrInt(oBack, L"ImageId"), kIconInfo);
        // Text at the limit is fine
        CString strMax ( L'x', CStatic_DeserialiseMaxChars );
        P3PmsgItem oMax ( L"Static", P3PmsgData() );
        oMax.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((LPCWSTR)strMax) );
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oMax, nullptr), CStatic_DeserialiseMaxChars);
    }

    TF_CASE("static pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost oHost;
        CStatic     oTo, oIcon;
        TF_CHECK(MakeStatic(oTo, oHost, 1402) && MakeStatic(oIcon, oHost, 1403, SS_ICON));
        P3PmsgItem oBody ( L"Static", P3PmsgData() );
        oBody.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"label") );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oBody, nullptr), 5);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);

        const P3PmsgItem oImg = ImageBody ( CStatic_ImageIcon, kIconInfo );
        const std::string strImg = BodyImage ( oImg );
        TF_CHECK_EQ(CStatic_Deserialise(oIcon, oImg, nullptr), 0);
        TF_CHECK_EQ(BodyImage(oImg), strImg);

        // A bare body is read without anything being declared in it
        P3PmsgItem oBare ( L"Static", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CStatic_Deserialise(oTo, oBare, nullptr), 0);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed());
        TF_CHECK(!oBare.IsDescendant());
    }
}

// ---------------------------------------------------------------------------
// CProgressCtrl_Serialise / CProgressCtrl_Deserialise
// ---------------------------------------------------------------------------

struct ProgressState
{
    int  nLower = 0, nUpper = 0, nPos = 0, nState = 0;
    bool bMarquee = false;
    bool operator == ( const ProgressState& o ) const
    { return nLower == o.nLower && nUpper == o.nUpper && nPos == o.nPos
          && nState == o.nState && bMarquee == o.bMarquee; }
};

static ProgressState ProgressSnapshot ( CProgressCtrl& oBar )
{
    ProgressState oState;
    oBar.GetRange ( oState.nLower, oState.nUpper );
    oState.nPos     = oBar.GetPos ( );
    oState.nState   = (int)oBar.SendMessage ( PBM_GETSTATE );
    oState.bMarquee = ( oBar.GetStyle() & PBS_MARQUEE ) != 0;
    return oState;
}

static bool MakeProgress ( CProgressCtrl& oBar, ControlHost& oHost, UINT nID )
{
    return oBar.Create ( WS_CHILD, CRect(0, 0, 200, 20), oHost.Parent(), nID ) != FALSE;
}

// The reference content: a negative range, a position inside it, paused
static void FillProgress ( CProgressCtrl& oBar )
{
    oBar.SetRange32 ( -50, 250 );
    oBar.SetPos ( 120 );
    oBar.SendMessage ( PBM_SETSTATE, PBST_PAUSED );
}

static void ProgressPair_Cases()
{
    TF_CASE("progress pair: round trip (range, position, state, marquee)")
    {
        ControlHost   oHost;
        CProgressCtrl oFrom, oTo;
        TF_CHECK(MakeProgress(oFrom, oHost, 1501) && MakeProgress(oTo, oHost, 1502));
        FillProgress ( oFrom );
        TF_CHECK_EQ(ProgressSnapshot(oFrom).nState, (int)PBST_PAUSED);    // the fill took
        P3PmsgItem oBody ( L"Progress", P3PmsgData() );
        TF_CHECK(CProgressCtrl_Serialise(oFrom, oBody));
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBody));
        TF_CHECK(ProgressSnapshot(oTo) == ProgressSnapshot(oFrom));
        TF_CHECK_EQ(ProgressSnapshot(oTo).nPos, 120);

        // A marquee: the style travels, and the position under it is kept
        oFrom.SendMessage ( PBM_SETSTATE, PBST_NORMAL );
        oFrom.ModifyStyle ( 0, PBS_MARQUEE );
        oFrom.SetMarquee ( TRUE, 0 );
        P3PmsgItem oMarquee ( L"Progress", P3PmsgData() );
        TF_CHECK(CProgressCtrl_Serialise(oFrom, oMarquee));
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oMarquee));
        TF_CHECK(ProgressSnapshot(oTo).bMarquee);
        TF_CHECK(ProgressSnapshot(oTo) == ProgressSnapshot(oFrom));

        // The position a body gives is kept under a marquee and written back,
        // though PBM_GETPOS answers 0 there (MsgcoreUiLayouts F6). The checks
        // above compared 0 with 0 and passed before the fix
        P3PmsgItem oKept ( L"Progress", P3PmsgData() );
        oKept.r_Attr().DeclareItem ( L"Pos",     P3PmsgData((INT32)30), true );
        oKept.r_Attr().DeclareItem ( L"Marquee", P3PmsgData((INT32)1),  true );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oKept));
        TF_CHECK_EQ(CProgressCtrl_GetPos(oTo), 30);
        P3PmsgItem oBack ( L"Progress", P3PmsgData() );
        TF_CHECK(CProgressCtrl_Serialise(oTo, oBack));
        int nPos = -1; bool bPresent = false;
        TF_CHECK(CControl_ReadAttrInt(oBack, L"Pos", nPos, bPresent) && bPresent);
        TF_CHECK_EQ(nPos, 30);
        // At Lower, so the kept value is not mistaken for none
        oKept.r_Attr().DeclareItem ( L"Pos", P3PmsgData((INT32)0), true );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oKept));
        TF_CHECK_EQ(CProgressCtrl_GetPos(oTo), 0);
        // And off again: the bar's own position
        oKept.r_Attr().DeclareItem ( L"Pos",     P3PmsgData((INT32)40), true );
        oKept.r_Attr().DeclareItem ( L"Marquee", P3PmsgData((INT32)0),  true );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oKept));
        TF_CHECK_EQ(CProgressCtrl_GetPos(oTo), 40);
        TF_CHECK_EQ(oTo.GetPos(), 40);
    }

    TF_CASE("progress pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost   oHost;
        CProgressCtrl oFrom, oTo;
        TF_CHECK(MakeProgress(oFrom, oHost, 1501) && MakeProgress(oTo, oHost, 1502));
        FillProgress ( oFrom );
        P3PmsgItem oBody ( L"Progress", P3PmsgData() );
        CProgressCtrl_Serialise ( oFrom, oBody );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBody));
        const ProgressState oOnce = ProgressSnapshot ( oTo );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBody));
        TF_CHECK(ProgressSnapshot(oTo) == oOnce);
        // Serialising into the same item again replaces every field
        oFrom.SetRange32 ( 0, 10 );
        oFrom.SetPos ( 7 );
        oFrom.SendMessage ( PBM_SETSTATE, PBST_ERROR );
        TF_CHECK(CProgressCtrl_Serialise(oFrom, oBody));
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBody));
        TF_CHECK(ProgressSnapshot(oTo) == ProgressSnapshot(oFrom));
        TF_CHECK_EQ((int)oBody.r_Attr().GetCount(), 6);   // v and five fields, not more
    }

    TF_CASE("progress pair: replace (every field follows the body; an empty body is 0 of 0..100)")
    {
        ControlHost   oHost;
        CProgressCtrl oTo;
        TF_CHECK(MakeProgress(oTo, oHost, 1502));
        FillProgress ( oTo );
        oTo.ModifyStyle ( 0, PBS_MARQUEE );
        oTo.SetMarquee ( TRUE, 0 );
        P3PmsgItem oBody ( L"Progress", P3PmsgData() );
        SetAttrInt ( oBody, L"Upper", 8 );
        SetAttrInt ( oBody, L"Pos",   3 );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBody));
        ProgressState oWant;
        oWant.nLower = 0; oWant.nUpper = 8; oWant.nPos = 3; oWant.nState = PBST_NORMAL; oWant.bMarquee = false;
        TF_CHECK(ProgressSnapshot(oTo) == oWant);           // marquee stopped, state back to normal

        P3PmsgItem oBare ( L"Progress", P3PmsgData() );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBare));
        oWant.nUpper = 100; oWant.nPos = 0;
        TF_CHECK(ProgressSnapshot(oTo) == oWant);
    }

    TF_CASE("progress pair: rejection (newer @v, bad types, range, position, state, marquee)")
    {
        ControlHost   oHost;
        CProgressCtrl oFrom, oTo;
        TF_CHECK(MakeProgress(oFrom, oHost, 1501) && MakeProgress(oTo, oHost, 1502));
        FillProgress ( oFrom );
        oTo.SetRange32 ( 10, 20 );
        oTo.SetPos ( 15 );
        oTo.SendMessage ( PBM_SETSTATE, PBST_ERROR );
        const ProgressState oKept = ProgressSnapshot ( oTo );
        auto Reject = [&]( const P3PmsgItem& b )
        {
            TF_CHECK(!CProgressCtrl_Deserialise(oTo, b));
            TF_CHECK(ProgressSnapshot(oTo) == oKept);
        };
        auto Fresh = [&]( LPCWSTR lpszName, int nValue )
        {
            P3PmsgItem b ( L"Progress", P3PmsgData() );
            CProgressCtrl_Serialise ( oFrom, b );
            SetAttrInt ( b, lpszName, nValue );
            return b;
        };
        Reject ( Fresh ( L"v", 2 ) );
        Reject ( Fresh ( L"Upper", -50 ) );          // Upper == Lower
        Reject ( Fresh ( L"Upper", -60 ) );          // Upper below Lower
        Reject ( Fresh ( L"Pos", 251 ) );
        Reject ( Fresh ( L"Pos", -51 ) );
        Reject ( Fresh ( L"State", 0 ) );
        Reject ( Fresh ( L"State", 4 ) );
        Reject ( Fresh ( L"Marquee", 2 ) );
        Reject ( Fresh ( L"Marquee", -1 ) );
        { P3PmsgItem b = Fresh ( L"Pos", 0 ); b.r_Attr().DeclareItem ( L"Pos", P3PmsgData(L"0"), true ); Reject ( b ); }
        { P3PmsgItem b = Fresh ( L"Pos", 0 ); b.r_Attr().DeclareItem ( L"Lower", P3PmsgData((INT64)1 << 40), true ); Reject ( b ); }
        // Absent Pos reads as Lower, so a range that starts above 0 is fine
        P3PmsgItem oNoPos ( L"Progress", P3PmsgData() );
        SetAttrInt ( oNoPos, L"Lower", 5 );
        SetAttrInt ( oNoPos, L"Upper", 9 );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oNoPos));
        TF_CHECK_EQ(oTo.GetPos(), 5);
    }

    TF_CASE("progress pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost   oHost;
        CProgressCtrl oFrom, oTo;
        TF_CHECK(MakeProgress(oFrom, oHost, 1501) && MakeProgress(oTo, oHost, 1502));
        FillProgress ( oFrom );
        P3PmsgItem oBody ( L"Progress", P3PmsgData() );
        CProgressCtrl_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBody));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);

        P3PmsgItem oBare ( L"Progress", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK(CProgressCtrl_Deserialise(oTo, oBare));
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed());
        TF_CHECK(!oBare.IsDescendant());
    }
}

// ---------------------------------------------------------------------------
// CButton_Serialise / CButton_Deserialise, and the radio group pair
// ---------------------------------------------------------------------------

static bool MakeButton ( CButton& oButton, ControlHost& oHost, UINT nID, DWORD dwType, DWORD dwExtra = 0 )
{
    return oButton.Create ( _T("b"), WS_CHILD | dwType | dwExtra, CRect(0, 0, 100, 20)
                          , oHost.Parent(), nID ) != FALSE;
}

static void ButtonPair_Cases()
{
    TF_CASE("button pair: round trip (two-state, three-state, radio)")
    {
        ControlHost oHost;
        CButton     oFrom, oTo, oTri, oTriTo, oRadio, oRadioTo;
        TF_CHECK(MakeButton(oFrom, oHost, 1601, BS_AUTOCHECKBOX) && MakeButton(oTo, oHost, 1602, BS_CHECKBOX));
        oFrom.SetCheck ( BST_CHECKED );
        P3PmsgItem oBody ( L"Button", P3PmsgData() );
        TF_CHECK_EQ(CButton_Serialise(oFrom, oBody), (int)BST_CHECKED);
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBody), (int)BST_CHECKED);
        TF_CHECK_EQ(oTo.GetCheck(), (int)BST_CHECKED);

        TF_CHECK(MakeButton(oTri, oHost, 1603, BS_AUTO3STATE) && MakeButton(oTriTo, oHost, 1604, BS_3STATE));
        oTri.SetCheck ( BST_INDETERMINATE );
        P3PmsgItem oTriBody ( L"Button", P3PmsgData() );
        TF_CHECK_EQ(CButton_Serialise(oTri, oTriBody), (int)BST_INDETERMINATE);
        TF_CHECK_EQ(CButton_Deserialise(oTriTo, oTriBody), (int)BST_INDETERMINATE);
        TF_CHECK_EQ(oTriTo.GetCheck(), (int)BST_INDETERMINATE);

        TF_CHECK(MakeButton(oRadio, oHost, 1605, BS_AUTORADIOBUTTON, WS_GROUP)
              && MakeButton(oRadioTo, oHost, 1606, BS_RADIOBUTTON, WS_GROUP));
        oRadio.SetCheck ( BST_CHECKED );
        P3PmsgItem oRadioBody ( L"Button", P3PmsgData() );
        TF_CHECK_EQ(CButton_Serialise(oRadio, oRadioBody), (int)BST_CHECKED);
        TF_CHECK_EQ(CButton_Deserialise(oRadioTo, oRadioBody), (int)BST_CHECKED);
        TF_CHECK_EQ(oRadioTo.GetCheck(), (int)BST_CHECKED);
    }

    TF_CASE("button pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CButton     oFrom, oTo;
        TF_CHECK(MakeButton(oFrom, oHost, 1601, BS_AUTO3STATE) && MakeButton(oTo, oHost, 1602, BS_AUTO3STATE));
        oFrom.SetCheck ( BST_INDETERMINATE );
        P3PmsgItem oBody ( L"Button", P3PmsgData() );
        CButton_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBody), (int)BST_INDETERMINATE);
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBody), (int)BST_INDETERMINATE);
        TF_CHECK_EQ(oTo.GetCheck(), (int)BST_INDETERMINATE);
        oFrom.SetCheck ( BST_UNCHECKED );
        TF_CHECK_EQ(CButton_Serialise(oFrom, oBody), (int)BST_UNCHECKED);   // replaces Check
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBody), (int)BST_UNCHECKED);
        TF_CHECK_EQ((int)oBody.r_Attr().GetCount(), 2);                     // v and Check
    }

    TF_CASE("button pair: replace (the body's state wins; an empty body unchecks)")
    {
        ControlHost oHost;
        CButton     oTo;
        TF_CHECK(MakeButton(oTo, oHost, 1602, BS_AUTO3STATE));
        oTo.SetCheck ( BST_INDETERMINATE );
        P3PmsgItem oBody ( L"Button", P3PmsgData() );
        SetAttrInt ( oBody, L"Check", BST_CHECKED );
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBody), (int)BST_CHECKED);
        TF_CHECK_EQ(oTo.GetCheck(), (int)BST_CHECKED);
        P3PmsgItem oBare ( L"Button", P3PmsgData() );
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBare), (int)BST_UNCHECKED);
        TF_CHECK_EQ(oTo.GetCheck(), (int)BST_UNCHECKED);
    }

    TF_CASE("button pair: rejection (newer @v, bad type and value, indeterminate on two-state, push buttons)")
    {
        ControlHost oHost;
        CButton     oTo, oTri, oPush, oGroup;
        TF_CHECK(MakeButton(oTo, oHost, 1602, BS_AUTOCHECKBOX) && MakeButton(oTri, oHost, 1603, BS_AUTO3STATE)
              && MakeButton(oPush, oHost, 1604, BS_PUSHBUTTON) && MakeButton(oGroup, oHost, 1605, BS_GROUPBOX));
        oTo.SetCheck ( BST_CHECKED );
        oTri.SetCheck ( BST_INDETERMINATE );
        auto Body = []( LPCWSTR lpszName, int nValue )
        {
            P3PmsgItem b ( L"Button", P3PmsgData() );
            SetAttrInt ( b, lpszName, nValue );
            return b;
        };
        TF_CHECK_EQ(CButton_Deserialise(oTo, Body(L"v", 2)), -1);
        TF_CHECK_EQ(CButton_Deserialise(oTo, Body(L"Check", 3)), -1);
        TF_CHECK_EQ(CButton_Deserialise(oTo, Body(L"Check", -1)), -1);
        TF_CHECK_EQ(CButton_Deserialise(oTo, Body(L"Check", BST_INDETERMINATE)), -1);   // two-state
        { P3PmsgItem b ( L"Button", P3PmsgData() ); b.r_Attr().DeclareItem ( L"Check", P3PmsgData(L"1"), true );
          TF_CHECK_EQ(CButton_Deserialise(oTo, b), -1); }
        TF_CHECK_EQ(oTo.GetCheck(), (int)BST_CHECKED);
        TF_CHECK_EQ(CButton_Deserialise(oTri, Body(L"Check", 4)), -1);
        TF_CHECK_EQ(oTri.GetCheck(), (int)BST_INDETERMINATE);
        // No check state: refused both ways, nothing written
        P3PmsgItem oPushBody ( L"Button", P3PmsgData() );
        TF_CHECK_EQ(CButton_Serialise(oPush, oPushBody), -1);
        TF_CHECK(!oPushBody.IsAttributed());
        TF_CHECK_EQ(CButton_Deserialise(oPush, Body(L"Check", 1)), -1);
        TF_CHECK_EQ(CButton_Serialise(oGroup, oPushBody), -1);
        TF_CHECK_EQ(CButton_Deserialise(oGroup, Body(L"Check", 1)), -1);
    }

    TF_CASE("button pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost oHost;
        CButton     oFrom, oTo;
        TF_CHECK(MakeButton(oFrom, oHost, 1601, BS_AUTO3STATE) && MakeButton(oTo, oHost, 1602, BS_AUTO3STATE));
        oFrom.SetCheck ( BST_INDETERMINATE );
        P3PmsgItem oBody ( L"Button", P3PmsgData() );
        CButton_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(CButton_Deserialise(oTo, oBody) >= 0);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        P3PmsgItem oBare ( L"Button", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CButton_Deserialise(oTo, oBare), 0);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed());
    }
}

// Four radio buttons, IDs nFirst..nFirst+3, the first starting the group
static bool MakeRadios ( CButton (&aRadios)[4], ControlHost& oHost, UINT nFirst )
{
    bool bOk = true;
    for ( int i = 0; i < 4; i++ )
      bOk = MakeButton ( aRadios[i], oHost, nFirst + i, BS_AUTORADIOBUTTON, i == 0 ? WS_GROUP : 0 ) && bOk;
    return bOk;
}

static int CheckedIndex ( CButton (&aRadios)[4] )
{
    int nSel = -1, nChecked = 0;
    for ( int i = 0; i < 4; i++ )
      if ( aRadios[i].GetCheck() == BST_CHECKED ) { nSel = i; ++nChecked; }
    return nChecked > 1 ? -2 : nSel;      // -2: more than one, which must never happen
}

static void RadioGroup_Cases()
{
    TF_CASE("radio group: round trip (the checked index travels)")
    {
        ControlHost oHost;
        CButton     aFrom[4], aTo[4];
        TF_CHECK(MakeRadios(aFrom, oHost, 1700) && MakeRadios(aTo, oHost, 1710));
        aFrom[2].SetCheck ( BST_CHECKED );
        P3PmsgItem oBody ( L"Group", P3PmsgData() );
        TF_CHECK(CButton_SerialiseRadioGroup(*oHost.Parent(), 1700, 1703, oBody));
        TF_CHECK_EQ(AttrInt(oBody, L"Count"), 4);
        TF_CHECK_EQ(AttrInt(oBody, L"Sel"), 2);
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK_EQ(CheckedIndex(aTo), 2);
    }

    TF_CASE("radio group: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CButton     aFrom[4], aTo[4];
        TF_CHECK(MakeRadios(aFrom, oHost, 1700) && MakeRadios(aTo, oHost, 1710));
        aFrom[1].SetCheck ( BST_CHECKED );
        P3PmsgItem oBody ( L"Group", P3PmsgData() );
        CButton_SerialiseRadioGroup ( *oHost.Parent(), 1700, 1703, oBody );
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK_EQ(CheckedIndex(aTo), 1);
        aFrom[1].SetCheck ( BST_UNCHECKED );
        aFrom[3].SetCheck ( BST_CHECKED );
        TF_CHECK(CButton_SerialiseRadioGroup(*oHost.Parent(), 1700, 1703, oBody));   // replaces Sel
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK_EQ(CheckedIndex(aTo), 3);
        TF_CHECK_EQ((int)oBody.r_Attr().GetCount(), 3);                               // v, Count, Sel
    }

    TF_CASE("radio group: replace (the old check is cleared; Sel -1 and an empty body clear all)")
    {
        ControlHost oHost;
        CButton     aTo[4];
        TF_CHECK(MakeRadios(aTo, oHost, 1710));
        aTo[0].SetCheck ( BST_CHECKED );
        aTo[3].SetCheck ( BST_CHECKED );       // a broken group: two checked
        P3PmsgItem oBody ( L"Group", P3PmsgData() );
        SetAttrInt ( oBody, L"Sel", 1 );
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK_EQ(CheckedIndex(aTo), 1);
        SetAttrInt ( oBody, L"Sel", -1 );
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK_EQ(CheckedIndex(aTo), -1);
        aTo[2].SetCheck ( BST_CHECKED );
        P3PmsgItem oBare ( L"Group", P3PmsgData() );
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBare));
        TF_CHECK_EQ(CheckedIndex(aTo), -1);
    }

    TF_CASE("radio group: rejection (newer @v, Count mismatch, bad Sel, IDs that are not a radio group)")
    {
        ControlHost oHost;
        CButton     aTo[4], oCheck;
        TF_CHECK(MakeRadios(aTo, oHost, 1710) && MakeButton(oCheck, oHost, 1714, BS_AUTOCHECKBOX));
        aTo[2].SetCheck ( BST_CHECKED );
        CWnd& oParent = *oHost.Parent ( );
        auto Body = []( LPCWSTR lpszName, int nValue )
        {
            P3PmsgItem b ( L"Group", P3PmsgData() );
            SetAttrInt ( b, lpszName, nValue );
            return b;
        };
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1713, Body(L"v", 2)));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1713, Body(L"Count", 3)));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1713, Body(L"Count", 5)));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1713, Body(L"Sel", 4)));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1713, Body(L"Sel", -2)));
        { P3PmsgItem b ( L"Group", P3PmsgData() ); b.r_Attr().DeclareItem ( L"Sel", P3PmsgData(L"1"), true );
          TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1713, b)); }
        TF_CHECK_EQ(CheckedIndex(aTo), 2);
        // IDs that are not a group: a check box in the range, a missing ID,
        // first after last, and a range over the limit
        const P3PmsgItem oGood = Body ( L"Sel", 0 );
        P3PmsgItem oOut ( L"Group", P3PmsgData() );
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1714, oGood));
        TF_CHECK(!CButton_SerialiseRadioGroup(oParent, 1710, 1714, oOut));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1715, oGood));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1713, 1710, oGood));
        TF_CHECK(!CButton_DeserialiseRadioGroup(oParent, 1710, 1710 + CButton_RadioGroupMax, oGood));
        TF_CHECK(!oOut.IsAttributed());
        TF_CHECK_EQ(CheckedIndex(aTo), 2);
        // A group of one is still a group
        TF_CHECK(CButton_DeserialiseRadioGroup(oParent, 1711, 1711, Body(L"Sel", 0)));
        TF_CHECK_EQ(aTo[1].GetCheck(), (int)BST_CHECKED);
    }

    TF_CASE("radio group: input untouched (the body is identical after deserialise)")
    {
        ControlHost oHost;
        CButton     aFrom[4], aTo[4];
        TF_CHECK(MakeRadios(aFrom, oHost, 1700) && MakeRadios(aTo, oHost, 1710));
        aFrom[3].SetCheck ( BST_CHECKED );
        P3PmsgItem oBody ( L"Group", P3PmsgData() );
        CButton_SerialiseRadioGroup ( *oHost.Parent(), 1700, 1703, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBody));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        P3PmsgItem oBare ( L"Group", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK(CButton_DeserialiseRadioGroup(*oHost.Parent(), 1710, 1713, oBare));
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed());
    }
}

// ---------------------------------------------------------------------------
// CListBox_Serialise / CListBox_Deserialise, plain and check list boxes
// ---------------------------------------------------------------------------

struct ListBoxState
{
    std::vector<CString>   vText;
    std::vector<DWORD_PTR> vData;
    std::vector<int>       vSel, vCheck, vEnabled;
    int                    nCaret = -1;
    bool operator == ( const ListBoxState& o ) const
    {
        return vText == o.vText && vData == o.vData && vSel == o.vSel &&
               vCheck == o.vCheck && vEnabled == o.vEnabled && nCaret == o.nCaret;
    }
};

static ListBoxState ListBoxSnapshot ( CListBox& oList )
{
    ListBoxState   oState;
    CCheckListBox *pCheck = DYNAMIC_DOWNCAST ( CCheckListBox, &oList );
    for ( int i = 0; i < oList.GetCount(); i++ )
    {
      CString strText;
      oList.GetText ( i, strText );
      oState.vText.push_back ( strText );
      oState.vData.push_back ( oList.GetItemData(i) );
      oState.vSel.push_back ( oList.GetSel(i) > 0 );
      if ( pCheck )
      {
        oState.vCheck.push_back ( pCheck->GetCheck(i) );
        oState.vEnabled.push_back ( pCheck->IsEnabled(i) != FALSE );
      }
    }
    if ( oList.GetStyle() & ( LBS_MULTIPLESEL | LBS_EXTENDEDSEL ) )
      oState.nCaret = oList.GetCaretIndex ( );
    return oState;
}

static bool MakeListBox ( CListBox& oList, ControlHost& oHost, UINT nID, DWORD dwExtra = 0 )
{
    return oList.Create ( WS_CHILD | WS_VSCROLL | LBS_NOTIFY | dwExtra
                        , CRect(0, 0, 200, 100), oHost.Parent(), nID ) != FALSE;
}

// The style goes in before Create, as CCheckListBox's own users do it
static bool MakeCheckList ( CCheckListBox& oList, ControlHost& oHost, UINT nID, UINT nCheckStyle, DWORD dwExtra = 0 )
{
    oList.SetCheckStyle ( nCheckStyle );
    return oList.Create ( WS_CHILD | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS | dwExtra
                        , CRect(0, 0, 200, 100), oHost.Parent(), nID ) != FALSE;
}

// Not in alphabetical order, with a duplicate and an empty text, and one
// item data above 32 bits in a 64-bit build
static void FillListBox ( CListBox& oList )
{
    const DWORD_PTR dwWide = sizeof(DWORD_PTR) == 8 ? (DWORD_PTR)0x123456789AULL : 0xFEDCBA98u;
    static const LPCTSTR   aText[] = { _T("pear"), _T("apple"), _T(""), _T("pear") };
    const        DWORD_PTR aData[] = { 10, dwWide, 0, 13 };
    for ( int i = 0; i < 4; i++ )
      oList.SetItemData ( oList.InsertString ( -1, aText[i] ), aData[i] );
}

static void FillCheckList ( CCheckListBox& oList )
{
    FillListBox ( oList );
    oList.SetCheck ( 0, BST_CHECKED );
    oList.SetCheck ( 3, BST_INDETERMINATE );
    oList.Enable ( 2, FALSE );
}

// MFC asserts when an owner-drawn box has no class of its own to draw it
class OwnerDrawnListBox : public CListBox
{
public:
    virtual void MeasureItem ( LPMEASUREITEMSTRUCT ) override { }
    virtual void DrawItem    ( LPDRAWITEMSTRUCT )    override { }
};

static void ListBoxPair_Cases()
{
    TF_CASE("list box pair: round trip (single, multiple and extended selection, sorted receiver)")
    {
        ControlHost oHost;
        CListBox    oFrom, oTo, oSorted;
        TF_CHECK(MakeListBox(oFrom, oHost, 1801) && MakeListBox(oTo, oHost, 1802)
              && MakeListBox(oSorted, oHost, 1803, LBS_SORT));
        FillListBox ( oFrom );
        oFrom.SetCurSel ( 1 );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListBox_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(AttrInt(oBody, L"CurSel"), 1);
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        TF_CHECK(ListBoxSnapshot(oTo) == ListBoxSnapshot(oFrom));
        TF_CHECK_EQ(oTo.GetCurSel(), 1);
        TF_CHECK_EQ(CListBox_Deserialise(oSorted, oBody), 4);      // the body's order, not A to Z
        TF_CHECK(ListBoxSnapshot(oSorted) == ListBoxSnapshot(oFrom));

        for ( DWORD dwStyle : { LBS_MULTIPLESEL, LBS_EXTENDEDSEL } )
        {
          CListBox oMany, oManyTo;
          TF_CHECK(MakeListBox(oMany, oHost, 1804, dwStyle) && MakeListBox(oManyTo, oHost, 1805, dwStyle));
          FillListBox ( oMany );
          oMany.SetSel ( 0 );
          oMany.SetSel ( 3 );
          oMany.SetCaretIndex ( 2 );
          P3PmsgItem oManyBody ( L"List", P3PmsgData() );
          TF_CHECK_EQ(CListBox_Serialise(oMany, oManyBody), 4);
          TF_CHECK_EQ(AttrInt(oManyBody, L"CurSel"), -1);
          TF_CHECK_EQ(AttrInt(oManyBody, L"Caret"), 2);
          TF_CHECK_EQ(CListBox_Deserialise(oManyTo, oManyBody), 4);
          TF_CHECK_EQ(oManyTo.GetSelCount(), 2);
          TF_CHECK(ListBoxSnapshot(oManyTo) == ListBoxSnapshot(oMany));
        }
    }

    TF_CASE("list box pair: a combo box body is a valid list box body")
    {
        ControlHost oHost;
        CComboBox   oCombo;
        CListBox    oTo, oMany;
        TF_CHECK(MakeCombo(oCombo, oHost, 1806) && MakeListBox(oTo, oHost, 1802)
              && MakeListBox(oMany, oHost, 1804, LBS_MULTIPLESEL));
        FillCombo ( oCombo );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        CComboBox_Serialise ( oCombo, oBody );
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 3);
        TF_CHECK_EQ(oTo.GetCurSel(), 1);
        TF_CHECK_EQ(oTo.GetItemData(1), oCombo.GetItemData(1));
        TF_CHECK_EQ(CListBox_Deserialise(oMany, oBody), 3);
        TF_CHECK_EQ(oMany.GetSelCount(), 1);
        TF_CHECK(oMany.GetSel(1) > 0);
    }

    TF_CASE("list box pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CListBox    oFrom, oTo;
        TF_CHECK(MakeListBox(oFrom, oHost, 1801, LBS_EXTENDEDSEL) && MakeListBox(oTo, oHost, 1802, LBS_EXTENDEDSEL));
        FillListBox ( oFrom );
        oFrom.SetSel ( 1 );
        oFrom.SetSel ( 2 );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        CListBox_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        const ListBoxState oOnce = ListBoxSnapshot ( oTo );
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        TF_CHECK(ListBoxSnapshot(oTo) == oOnce);
        // Serialising into the same item again replaces it, selection included
        oFrom.SetSel ( 1, FALSE );
        oFrom.DeleteString ( 3 );
        TF_CHECK_EQ(CListBox_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 3);
        TF_CHECK(ListBoxSnapshot(oTo) == ListBoxSnapshot(oFrom));
        TF_CHECK_EQ((int)oBody.r_Attr().GetCount(), 3);            // v, CurSel, Caret
    }

    TF_CASE("list box pair: replace (existing content is gone; an empty body clears)")
    {
        ControlHost oHost;
        CListBox    oFrom, oTo, oMany, oEmpty;
        TF_CHECK(MakeListBox(oFrom, oHost, 1801) && MakeListBox(oTo, oHost, 1802)
              && MakeListBox(oMany, oHost, 1803, LBS_MULTIPLESEL) && MakeListBox(oEmpty, oHost, 1804));
        FillListBox ( oFrom );                                     // nothing selected
        for ( int i = 0; i < 6; i++ )
        {
          oTo.AddString ( _T("old") );
          oMany.AddString ( _T("old") );
          oMany.SetSel ( i );
        }
        oTo.SetCurSel ( 2 );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListBox_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        TF_CHECK(ListBoxSnapshot(oTo) == ListBoxSnapshot(oFrom));
        TF_CHECK_EQ(oTo.GetCurSel(), -1);
        TF_CHECK_EQ(CListBox_Deserialise(oMany, oBody), 4);
        TF_CHECK_EQ(oMany.GetSelCount(), 0);

        P3PmsgItem oBodyEmpty ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListBox_Serialise(oEmpty, oBodyEmpty), 0);
        TF_CHECK_EQ(AttrInt(oBodyEmpty, L"Caret"), -1);
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBodyEmpty), 0);
        TF_CHECK_EQ(oTo.GetCount(), 0);
        TF_CHECK_EQ(CListBox_Deserialise(oMany, oBodyEmpty), 0);
        TF_CHECK_EQ(oMany.GetCount(), 0);
    }

    TF_CASE("list box pair: rejection (newer @v, bad types, what the box cannot show)")
    {
        ControlHost oHost;
        CListBox    oTo, oMany, oNoSel;
        OwnerDrawnListBox oData;
        TF_CHECK(MakeListBox(oTo, oHost, 1802) && MakeListBox(oMany, oHost, 1803, LBS_MULTIPLESEL)
              && MakeListBox(oNoSel, oHost, 1804, LBS_NOSEL)
              && MakeListBox(oData, oHost, 1805, LBS_OWNERDRAWFIXED));
        FillListBox ( oTo );
        oTo.SetCurSel ( 3 );
        FillListBox ( oMany );
        oMany.SetSel ( 2 );
        FillListBox ( oNoSel );
        const ListBoxState oKept = ListBoxSnapshot ( oTo ), oKeptMany = ListBoxSnapshot ( oMany )
                         , oKeptNoSel = ListBoxSnapshot ( oNoSel );

        // Two entries; the attribute goes on the body, or on the LAST entry,
        // so the first is proven not to have been applied
        auto Body = []( LPCWSTR lpszAttr, const P3PmsgData& oValue, bool bOnEntry )
        {
            P3PmsgItem b ( L"List", P3PmsgData() );
            P3PmsgItem e ( L"two", P3PmsgData((INT32)2) );
            if ( bOnEntry )
              e.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            b.r_Desc() += P3PmsgItem ( L"one", P3PmsgData((INT32)1) );
            b.r_Desc() += e;
            if ( !bOnEntry )
              b.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            return b;
        };
        const P3PmsgData oOne ( (INT32)1 ), oTwo ( (INT32)2 ), oZero ( (INT32)0 ), oText ( L"1" );
        auto Refused = [&]( const P3PmsgItem& b )
        {
            return CListBox_Deserialise(oTo, b)   == -1 && ListBoxSnapshot(oTo)   == oKept &&
                   CListBox_Deserialise(oMany, b) == -1 && ListBoxSnapshot(oMany) == oKeptMany;
        };
        TF_CHECK(Refused(Body(L"v",      oTwo,  false)));
        TF_CHECK(Refused(Body(L"v",      oZero, false)));
        TF_CHECK(Refused(Body(L"CurSel", oTwo,  false)));          // past the last entry
        TF_CHECK(Refused(Body(L"CurSel", P3PmsgData((INT32)-2), false)));
        TF_CHECK(Refused(Body(L"CurSel", oText, false)));
        TF_CHECK(Refused(Body(L"Caret",  oTwo,  false)));
        TF_CHECK(Refused(Body(L"Caret",  oText, false)));
        TF_CHECK(Refused(Body(L"sel",    oText, true)));
        TF_CHECK(Refused(Body(L"chk",    oText, true)));
        TF_CHECK(Refused(Body(L"chk",    oOne,  true)));           // no check boxes here
        TF_CHECK(Refused(Body(L"dis",    oOne,  true)));
        {
          P3PmsgItem b ( L"List", P3PmsgData() );                  // item data of the wrong type
          b.r_Desc() += P3PmsgItem ( L"one", P3PmsgData((INT32)1) );
          b.r_Desc() += P3PmsgItem ( L"two", P3PmsgData(2.5) );
          TF_CHECK(Refused(b));
        }

        // Two selected: refused by a single-selection box, shown by the other
        {
          P3PmsgItem b = Body ( L"sel", oOne, true );
          TF_CHECK_EQ(CListBox_Deserialise(oNoSel, b), -1);        // even one is too many
          SetAttrInt ( b, L"CurSel", 0 );
          TF_CHECK_EQ(CListBox_Deserialise(oTo, b), -1);
          TF_CHECK(ListBoxSnapshot(oTo) == oKept);
          TF_CHECK_EQ(CListBox_Deserialise(oMany, b), 2);
          TF_CHECK_EQ(oMany.GetSelCount(), 2);
        }
        TF_CHECK(ListBoxSnapshot(oNoSel) == oKeptNoSel);
        TF_CHECK_EQ(CListBox_Deserialise(oNoSel, Body(L"CurSel", P3PmsgData((INT32)-1), false)), 2);

        // sel and CurSel naming the same entry is one selection
        {
          P3PmsgItem b = Body ( L"sel", oOne, true );
          SetAttrInt ( b, L"CurSel", 1 );
          TF_CHECK_EQ(CListBox_Deserialise(oTo, b), 2);
          TF_CHECK_EQ(oTo.GetCurSel(), 1);
        }

        // Entries that are the program's own data: refused both ways
        P3PmsgItem oOut ( L"List", P3PmsgData() );
        oData.AddString ( reinterpret_cast<LPCTSTR>( (DWORD_PTR)0x1234 ) );   // data, not text
        TF_CHECK_EQ(CListBox_Serialise(oData, oOut), -1);
        TF_CHECK(!oOut.IsAttributed());
        TF_CHECK_EQ(CListBox_Deserialise(oData, Body(L"v", oOne, false)), -1);
        TF_CHECK_EQ(oData.GetCount(), 1);
    }

    TF_CASE("list box pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost   oHost;
        CCheckListBox oFrom, oTo;
        TF_CHECK(MakeCheckList(oFrom, oHost, 1801, BS_AUTO3STATE, LBS_MULTIPLESEL)
              && MakeCheckList(oTo, oHost, 1802, BS_AUTO3STATE, LBS_MULTIPLESEL));
        FillCheckList ( oFrom );
        oFrom.SetSel ( 1 );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        CListBox_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        P3PmsgItem oBare ( L"List", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBare), 0);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed() && !oBare.IsDescendant());
    }

    TF_CASE("check list pair: round trip, idempotence and replace (checks, disabled entries, item data)")
    {
        ControlHost   oHost;
        CCheckListBox oFrom, oTo;
        TF_CHECK(MakeCheckList(oFrom, oHost, 1811, BS_AUTO3STATE) && MakeCheckList(oTo, oHost, 1812, BS_3STATE));
        FillCheckList ( oFrom );
        oFrom.SetCurSel ( 1 );
        for ( int i = 0; i < 4; i++ )                              // the opposite of what is coming
        {
          oTo.AddString ( _T("old") );
          oTo.SetCheck ( i, BST_CHECKED );
          oTo.Enable ( i, i == 2 );
        }
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListBox_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        const ListBoxState oOnce = ListBoxSnapshot ( oTo );
        TF_CHECK(oOnce == ListBoxSnapshot(oFrom));
        TF_CHECK_EQ(oTo.GetCheck(0), (int)BST_CHECKED);
        TF_CHECK_EQ(oTo.GetCheck(1), (int)BST_UNCHECKED);
        TF_CHECK_EQ(oTo.GetCheck(3), (int)BST_INDETERMINATE);
        TF_CHECK(!oTo.IsEnabled(2) && oTo.IsEnabled(3));
        TF_CHECK_EQ(oTo.GetItemData(3), (DWORD_PTR)13);            // not MFC's check record
        TF_CHECK_EQ(CListBox_Deserialise(oTo, oBody), 4);
        TF_CHECK(ListBoxSnapshot(oTo) == oOnce);
    }

    TF_CASE("check list pair: rejection (chk out of range, indeterminate on two-state, checks on a plain box)")
    {
        ControlHost   oHost;
        CCheckListBox oTri, oTwo;
        CListBox      oPlain;
        TF_CHECK(MakeCheckList(oTri, oHost, 1811, BS_AUTO3STATE) && MakeCheckList(oTwo, oHost, 1812, BS_AUTOCHECKBOX)
              && MakeListBox(oPlain, oHost, 1813));
        FillCheckList ( oTri );
        FillListBox ( oTwo );
        oTwo.SetCheck ( 1, BST_CHECKED );
        oTwo.Enable ( 0, FALSE );
        const ListBoxState oKeptTri = ListBoxSnapshot ( oTri ), oKeptTwo = ListBoxSnapshot ( oTwo );
        auto Body = []( int nCheck )
        {
            P3PmsgItem b ( L"List", P3PmsgData() );
            P3PmsgItem e ( L"one", P3PmsgData((INT32)1) );
            SetAttrInt ( e, L"chk", nCheck );
            b.r_Desc() += e;
            return b;
        };
        TF_CHECK_EQ(CListBox_Deserialise(oTri, Body(3)), -1);
        TF_CHECK_EQ(CListBox_Deserialise(oTri, Body(-1)), -1);
        TF_CHECK(ListBoxSnapshot(oTri) == oKeptTri);
        TF_CHECK_EQ(CListBox_Deserialise(oTwo, Body(BST_INDETERMINATE)), -1);
        TF_CHECK(ListBoxSnapshot(oTwo) == oKeptTwo);
        P3PmsgItem oChecks ( L"List", P3PmsgData() );
        CListBox_Serialise ( oTri, oChecks );
        TF_CHECK_EQ(CListBox_Deserialise(oPlain, oChecks), -1);
        TF_CHECK_EQ(oPlain.GetCount(), 0);
        TF_CHECK_EQ(CListBox_Deserialise(oPlain, Body(0)), 1);     // unchecked is showable
        // The other way round: a plain body in a check list is all unchecked
        P3PmsgItem oPlainBody ( L"List", P3PmsgData() );
        CListBox_Serialise ( oPlain, oPlainBody );
        TF_CHECK_EQ(CListBox_Deserialise(oTwo, oPlainBody), 1);
        TF_CHECK_EQ(oTwo.GetCheck(0), (int)BST_UNCHECKED);
        TF_CHECK(oTwo.IsEnabled(0));
    }
}

// ---------------------------------------------------------------------------
// CTreeCtrl_Serialise / CTreeCtrl_Deserialise
// ---------------------------------------------------------------------------

// One line per item, at every level: everything the layout carries, read
// back from the control, with whether the item is showing (in an open branch)
static std::vector<CString> TreeSnapshot ( CTreeCtrl& oTree )
{
    std::vector<CString> vLines;
    std::vector<std::pair<HTREEITEM, int>> vStack;
    for ( HTREEITEM h = oTree.GetRootItem(); h || !vStack.empty(); )
    {
      if ( !h )
      {
        h = oTree.GetNextSiblingItem ( vStack.back().first );
        vStack.pop_back ( );
        continue;
      }
      bool bShowing = true;
      for ( HTREEITEM hUp = oTree.GetParentItem(h); hUp; hUp = oTree.GetParentItem(hUp) )
        if ( !( oTree.GetItemState(hUp, TVIS_EXPANDED) & TVIS_EXPANDED ) )
          bShowing = false;
      CRect oRect;                         // the control's own view of it must agree
      if ( ( oTree.GetItemRect(h, &oRect, FALSE) != FALSE ) != bShowing )
        vLines.push_back ( _T("the control does not agree on what is showing") );
      TVITEM oItem = { };
      oItem.mask   = TVIF_HANDLE | TVIF_CHILDREN;
      oItem.hItem  = h;
      oTree.GetItem ( &oItem );
      CString str;
      str.Format ( _T("%d|%s|%llu|%d|%d|%d|%d|%d"), (int)vStack.size(), (LPCTSTR)oTree.GetItemText(h)
                 , (unsigned long long)oTree.GetItemData(h), bShowing ? 1 : 0
                 , ( oTree.GetItemState(h, TVIS_EXPANDED) & TVIS_EXPANDED ) ? 1 : 0
                 , oTree.GetSelectedItem() == h ? 1 : 0
                 , (int)( oTree.GetItemState(h, TVIS_STATEIMAGEMASK) >> 12 ), oItem.cChildren ? 1 : 0 );
      vLines.push_back ( str );
      vStack.push_back ( { h, 0 } );
      h = oTree.GetChildItem ( h );
    }
    return vLines;
}

// TVS_CHECKBOXES goes in after Create: the documented way, which makes the
// control build its check box images
static bool MakeTree ( CTreeCtrl& oTree, ControlHost& oHost, UINT nID, DWORD dwExtra = 0, CWnd *pParent = nullptr )
{
    if ( !oTree.Create ( WS_CHILD | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | ( dwExtra & ~TVS_CHECKBOXES )
                       , CRect(0, 0, 200, 200), pParent ? pParent : oHost.Parent(), nID ) )
      return false;
    return !( dwExtra & TVS_CHECKBOXES ) || oTree.ModifyStyle ( 0, TVS_CHECKBOXES );
}

struct TreeItems { HTREEITEM hB, hA, hA1, hA2, hA2x, hLazy; };

static HTREEITEM AddTreeItem ( CTreeCtrl& oTree, LPCTSTR lpszText, DWORD_PTR dwData, HTREEITEM hParent = TVI_ROOT )
{
    HTREEITEM h = oTree.InsertItem ( lpszText, hParent, TVI_LAST );
    oTree.SetItemData ( h, dwData );
    return h;
}

// Not in alphabetical order, with a duplicate and an empty text, one item
// data above 32 bits in a 64-bit build, an open branch holding a closed one,
// and an item whose children have not been loaded
static TreeItems FillTree ( CTreeCtrl& oTree )
{
    const DWORD_PTR dwWide = sizeof(DWORD_PTR) == 8 ? (DWORD_PTR)0x123456789AULL : 0xFEDCBA98u;
    TreeItems t;
    t.hB    = AddTreeItem ( oTree, _T("b"), 10 );
    t.hA    = AddTreeItem ( oTree, _T("a"), dwWide );
    t.hA1   = AddTreeItem ( oTree, _T("b"), 0,  t.hA );
    t.hA2   = AddTreeItem ( oTree, _T(""),  12, t.hA );
    t.hA2x  = AddTreeItem ( oTree, _T("deep"), 13, t.hA2 );
    t.hLazy = AddTreeItem ( oTree, _T("later"), 14 );
    TVITEM oItem    = { };
    oItem.mask      = TVIF_HANDLE | TVIF_CHILDREN;
    oItem.hItem     = t.hLazy;
    oItem.cChildren = 1;
    oTree.SetItem ( &oItem );
    oTree.Expand ( t.hA, TVE_EXPAND );
    return t;
}

// A parent that counts what the tree tells it, and can refuse a selection
class TreeParent : public CWnd
{
public:
    int  m_nExpanding = 0, m_nSelChanged = 0;
    bool m_bRefuse    = false;
protected:
    virtual BOOL OnNotify ( WPARAM, LPARAM lParam, LRESULT *pResult ) override
    {
        const UINT nCode = reinterpret_cast<NMHDR *>( lParam )->code;
        if ( nCode == TVN_ITEMEXPANDING )
          ++m_nExpanding;
        if ( nCode == TVN_SELCHANGED )
          ++m_nSelChanged;
        *pResult = nCode == TVN_SELCHANGING && m_bRefuse;
        return TRUE;
    }
};

static void TreePair_Cases()
{
    TF_CASE("tree pair: round trip (structure, data, open branches, selection, unloaded children)")
    {
        ControlHost oHost;
        CTreeCtrl   oFrom, oTo;
        TF_CHECK(MakeTree(oFrom, oHost, 1901) && MakeTree(oTo, oHost, 1902));
        const TreeItems t = FillTree ( oFrom );
        oFrom.SelectItem ( t.hA1 );
        P3PmsgItem oBody ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oFrom, oBody), 6);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 3);                // the roots only
        TF_CHECK_EQ(AttrInt(oBody, L"v"), CTreeCtrl_LayoutVersion);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 6);
        TF_CHECK_EQ((int)oTo.GetCount(), 6);
        const std::vector<CString> vTo = TreeSnapshot ( oTo );
        TF_CHECK(vTo == TreeSnapshot(oFrom));
        // Spelled out, so that the two snapshots cannot be wrong alike
        TF_CHECK_EQ((int)vTo.size(), 6);
        TF_CHECK(vTo.size() == 6 && vTo[0] == _T("0|b|10|1|0|0|0|0"));
        TF_CHECK(vTo.size() == 6 && vTo[2] == _T("1|b|0|1|0|1|0|0"));      // selected, showing
        TF_CHECK(vTo.size() == 6 && vTo[3] == _T("1||12|1|0|0|0|1"));      // a closed branch
        TF_CHECK(vTo.size() == 6 && vTo[4] == _T("2|deep|13|0|0|0|0|0"));  // and what it hides
        TF_CHECK(vTo.size() == 6 && vTo[5] == _T("0|later|14|1|0|0|0|1")); // still has its button
    }

    TF_CASE("tree pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CTreeCtrl   oFrom, oTo;
        TF_CHECK(MakeTree(oFrom, oHost, 1901) && MakeTree(oTo, oHost, 1902));
        const TreeItems t = FillTree ( oFrom );
        oFrom.SelectItem ( t.hB );
        P3PmsgItem oBody ( L"Tree", P3PmsgData() );
        CTreeCtrl_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 6);
        const std::vector<CString> vOnce = TreeSnapshot ( oTo );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 6);
        TF_CHECK(TreeSnapshot(oTo) == vOnce);
        // Serialising into the same item again replaces it
        oFrom.DeleteItem ( t.hA2 );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 4);
        TF_CHECK(TreeSnapshot(oTo) == TreeSnapshot(oFrom));
        TF_CHECK_EQ((int)oBody.r_Attr().GetCount(), 1);            // v
    }

    TF_CASE("tree pair: replace (existing content is gone; an empty body clears)")
    {
        ControlHost oHost;
        CTreeCtrl   oFrom, oTo, oEmpty;
        TF_CHECK(MakeTree(oFrom, oHost, 1901) && MakeTree(oTo, oHost, 1902) && MakeTree(oEmpty, oHost, 1903));
        FillTree ( oFrom );                                        // nothing selected
        HTREEITEM hOld = AddTreeItem ( oTo, _T("old"), 1 );
        oTo.SelectItem ( AddTreeItem ( oTo, _T("old"), 2, hOld ) );
        P3PmsgItem oBody ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oFrom, oBody), 6);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 6);
        TF_CHECK(TreeSnapshot(oTo) == TreeSnapshot(oFrom));
        TF_CHECK(oTo.GetSelectedItem() == nullptr);

        P3PmsgItem oBodyEmpty ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oEmpty, oBodyEmpty), 0);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBodyEmpty), 0);
        TF_CHECK_EQ((int)oTo.GetCount(), 0);
    }

    TF_CASE("tree pair: rejection (newer @v, bad types at depth, two selected, checks on a plain tree)")
    {
        ControlHost oHost;
        CTreeCtrl   oTo;
        TF_CHECK(MakeTree(oTo, oHost, 1902));
        const TreeItems t = FillTree ( oTo );
        oTo.SelectItem ( t.hA1 );
        const std::vector<CString> vKept = TreeSnapshot ( oTo );

        // root > child; the attribute goes on the body, or on the CHILD
        auto Body = []( LPCWSTR lpszAttr, const P3PmsgData& oValue, bool bOnItem, const P3PmsgData& oData )
        {
            P3PmsgItem b ( L"Tree", P3PmsgData() ), r ( L"root", P3PmsgData((INT32)1) ), c ( L"child", oData );
            if ( bOnItem )
              c.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            r.r_Desc() += c;
            b.r_Desc() += r;
            if ( !bOnItem )
              b.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            return b;
        };
        const P3PmsgData oOne ( (INT32)1 ), oZero ( (INT32)0 ), oText ( L"1" );
        auto Refused = [&]( const P3PmsgItem& b )
        {
            return CTreeCtrl_Deserialise ( oTo, b ) == -1 && TreeSnapshot ( oTo ) == vKept &&
                   oTo.GetSelectedItem() == t.hA1;                 // the very same items: never touched
        };
        TF_CHECK(Refused(Body(L"v",    P3PmsgData((INT32)2), false, oOne)));
        TF_CHECK(Refused(Body(L"v",    oZero, false, oOne)));
        TF_CHECK(Refused(Body(L"exp",  oText, true,  oOne)));
        TF_CHECK(Refused(Body(L"sel",  oText, true,  oOne)));
        TF_CHECK(Refused(Body(L"chk",  oText, true,  oOne)));
        TF_CHECK(Refused(Body(L"more", oText, true,  oOne)));
        TF_CHECK(Refused(Body(L"chk",  oOne,  true,  oOne)));      // no check boxes here
        TF_CHECK(Refused(Body(L"chk",  P3PmsgData((INT32)-1), true, oOne)));
        TF_CHECK(Refused(Body(L"exp",  oOne,  true,  P3PmsgData(2.5))));   // item data of the wrong type
        {
          P3PmsgItem b = Body ( L"sel", oOne, true, oOne );        // a second selected item
          P3PmsgItem e ( L"two", P3PmsgData((INT32)2) );
          SetAttrInt ( e, L"sel", 1 );
          b.r_Desc() += e;
          TF_CHECK(Refused(b));
        }
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, Body(L"chk", oZero, true, oOne)), 2);
    }

    TF_CASE("tree pair: input untouched (the body is identical after deserialise)")
    {
        ControlHost oHost;
        CTreeCtrl   oFrom, oTo;
        TF_CHECK(MakeTree(oFrom, oHost, 1901) && MakeTree(oTo, oHost, 1902));
        oFrom.SelectItem ( FillTree ( oFrom ).hA1 );
        P3PmsgItem oBody ( L"Tree", P3PmsgData() );
        CTreeCtrl_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 6);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        P3PmsgItem oBare ( L"Tree", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBare), 0);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed() && !oBare.IsDescendant());
    }

    TF_CASE("tree pair: check boxes (ticked, no box, out of range, and a box the layout has no value for)")
    {
        ControlHost oHost;
        CTreeCtrl   oFrom, oTo, oPlain;
        TF_CHECK(MakeTree(oFrom, oHost, 1901, TVS_CHECKBOXES) && MakeTree(oTo, oHost, 1902, TVS_CHECKBOXES)
              && MakeTree(oPlain, oHost, 1903));
        const TreeItems t = FillTree ( oFrom );
        oFrom.SetCheck ( t.hA2x );
        oFrom.SetItemState ( t.hB, INDEXTOSTATEIMAGEMASK(0), TVIS_STATEIMAGEMASK );
        P3PmsgItem oBody ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oFrom, oBody), 6);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), 6);
        const std::vector<CString> vKept = TreeSnapshot ( oTo );
        TF_CHECK(vKept == TreeSnapshot(oFrom));
        TF_CHECK(vKept.size() == 6 && vKept[0] == _T("0|b|10|1|0|0|0|0"));        // no box
        TF_CHECK(vKept.size() == 6 && vKept[2] == _T("1|b|0|1|0|0|1|0"));         // unchecked
        TF_CHECK(vKept.size() == 6 && vKept[4] == _T("2|deep|13|0|0|0|2|0"));     // checked
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oPlain, oBody), -1);
        TF_CHECK_EQ((int)oPlain.GetCount(), 0);
        for ( int nCheck : { -2, 2 } )
        {
          P3PmsgItem b ( L"Tree", P3PmsgData() ), e ( L"one", P3PmsgData((INT32)1) );
          SetAttrInt ( e, L"chk", nCheck );
          b.r_Desc() += e;
          TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, b), -1);
        }
        TF_CHECK(TreeSnapshot(oTo) == vKept);
        // A plain body in a check box tree is all unchecked
        FillTree ( oPlain );
        P3PmsgItem oPlainBody ( L"Tree", P3PmsgData() );
        CTreeCtrl_Serialise ( oPlain, oPlainBody );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oPlainBody), 6);
        TF_CHECK(!oTo.GetCheck(oTo.GetRootItem()));
        TF_CHECK_EQ((int)( oTo.GetItemState(oTo.GetRootItem(), TVIS_STATEIMAGEMASK) >> 12 ), 1);
        // A third state (TVS_EX_PARTIALCHECKBOXES) is not guessed at
        oFrom.SetItemState ( t.hA1, INDEXTOSTATEIMAGEMASK(3), TVIS_STATEIMAGEMASK );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oFrom, oBody), -1);
    }

    TF_CASE("tree pair: the program's parent (nothing to load, a hidden selection, a refused one)")
    {
        ControlHost oHost;
        TreeParent  oParent;
        CTreeCtrl   oTo;
        TF_CHECK(oParent.CreateEx ( 0, AfxRegisterWndClass(0), _T(""), WS_CHILD, CRect(0, 0, 300, 300)
                                  , oHost.Parent(), 1904 ) != FALSE);
        TF_CHECK(MakeTree(oTo, oHost, 1905, 0, &oParent));
        // Selected two levels down, and no branch above it says exp
        P3PmsgItem b ( L"Tree", P3PmsgData() ), r ( L"r", P3PmsgData((INT32)1) ), m ( L"m", P3PmsgData((INT32)2) )
                 , c ( L"c", P3PmsgData((INT32)3) ), other ( L"other", P3PmsgData((INT32)4) )
                 , hidden ( L"hidden", P3PmsgData((INT32)5) );
        SetAttrInt ( c, L"sel", 1 );
        other.r_Desc() += hidden;
        m.r_Desc() += c;
        r.r_Desc() += other;
        r.r_Desc() += m;
        b.r_Desc() += r;
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, b), 5);
        TF_CHECK(oTo.GetItemText(oTo.GetSelectedItem()) == _T("c"));
        const std::vector<CString> v = TreeSnapshot ( oTo );
        TF_CHECK(v.size() == 5 && v[0] == _T("0|r|1|1|1|0|0|1"));
        TF_CHECK(v.size() == 5 && v[1] == _T("1|other|4|1|0|0|0|1"));  // not above it: stays closed
        TF_CHECK(v.size() == 5 && v[3] == _T("1|m|2|1|1|0|0|1"));
        TF_CHECK(v.size() == 5 && v[4] == _T("2|c|3|1|0|1|0|0"));
        TF_CHECK_EQ(oParent.m_nExpanding, 0);                      // so nothing is loaded twice
        TF_CHECK_EQ(oParent.m_nSelChanged, 1);

        // The parent will not have the new selection: the old contents return
        oTo.SelectItem ( nullptr );
        const std::vector<CString> vKept = TreeSnapshot ( oTo );
        oParent.m_bRefuse = true;
        P3PmsgItem b2 ( L"Tree", P3PmsgData() ), e ( L"new", P3PmsgData((INT32)9) );
        SetAttrInt ( e, L"sel", 1 );
        b2.r_Desc() += e;
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, b2), -1);
        TF_CHECK(TreeSnapshot(oTo) == vKept);
    }

    TF_CASE("tree pair: the limits (64 levels and 65,535 items pass, one more of either does not)")
    {
        ControlHost oHost;
        CTreeCtrl   oDeep, oTo, oMany;
        TF_CHECK(MakeTree(oDeep, oHost, 1901) && MakeTree(oTo, oHost, 1902) && MakeTree(oMany, oHost, 1903));
        HTREEITEM h = TVI_ROOT;
        for ( int i = 0; i < CTreeCtrl_SerialiseMaxDepth; i++ )
          h = AddTreeItem ( oDeep, _T("d"), i, h );
        P3PmsgItem oBody ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oDeep, oBody), CTreeCtrl_SerialiseMaxDepth);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBody), CTreeCtrl_SerialiseMaxDepth);
        TF_CHECK(TreeSnapshot(oTo) == TreeSnapshot(oDeep));
        const std::vector<CString> vKept = TreeSnapshot ( oTo );
        P3PmsgItem oTooDeep ( L"Tree", P3PmsgData() ), oRoot ( L"root", P3PmsgData() );
        oRoot.r_Desc() = oBody.r_Desc();                           // the same chain, one level down
        oTooDeep.r_Desc() += oRoot;
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oTooDeep), -1);
        TF_CHECK(TreeSnapshot(oTo) == vKept);
        AddTreeItem ( oDeep, _T("d"), 64, h );
        P3PmsgItem oOut ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oDeep, oOut), -1);
        TF_CHECK(!oOut.IsAttributed() && !oOut.IsDescendant());

        // 255 branches of 256, and the branches themselves: 65,535
        oMany.SetRedraw ( FALSE );
        for ( int i = 0; i < 255; i++ )
        {
          const HTREEITEM hBranch = AddTreeItem ( oMany, _T("branch"), i );
          for ( int j = 0; j < 256; j++ )
            oMany.InsertItem ( _T("leaf"), hBranch, TVI_FIRST );
        }
        const ULONGLONG nStart = ::GetTickCount64 ( );
        P3PmsgItem oBig ( L"Tree", P3PmsgData() );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oMany, oBig), CTreeCtrl_SerialiseMax);
        const ULONGLONG nWritten = ::GetTickCount64 ( );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBig), CTreeCtrl_SerialiseMax);
        printf ( "    65,535 items: written in %llu ms, read and applied in %llu ms\n"
               , nWritten - nStart, ::GetTickCount64 ( ) - nWritten );
        TF_CHECK_EQ((int)oTo.GetCount(), CTreeCtrl_SerialiseMax);
        oBig.r_Desc() += P3PmsgItem ( L"one more", P3PmsgData((INT32)1) );
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTo, oBig), -1);
        TF_CHECK_EQ((int)oTo.GetCount(), CTreeCtrl_SerialiseMax);
        AddTreeItem ( oMany, _T("one more"), 1 );
        TF_CHECK_EQ(CTreeCtrl_Serialise(oMany, oOut), -1);
    }
}

// ---------------------------------------------------------------------------
// CTabCtrl_Serialise / CTabCtrl_Deserialise
// ---------------------------------------------------------------------------

static CString TabText ( CTabCtrl& oTab, int nIndex )
{
    std::vector<TCHAR> vText ( 32768 );
    TCITEM oItem     = { };
    oItem.mask       = TCIF_TEXT;
    oItem.pszText    = vText.data ( );
    oItem.cchTextMax = (int)vText.size ( );
    return oTab.GetItem ( nIndex, &oItem ) ? CString ( oItem.pszText ) : CString ( _T("<none>") );
}

static TCITEM TabItem ( CTabCtrl& oTab, int nIndex )
{
    TCITEM oItem = { };
    oItem.mask   = TCIF_PARAM | TCIF_IMAGE;
    oTab.GetItem ( nIndex, &oItem );
    return oItem;
}

// One line per tab, then the current one
static std::vector<CString> TabSnapshot ( CTabCtrl& oTab )
{
    std::vector<CString> vLines;
    CString str;
    for ( int i = 0; i < oTab.GetItemCount(); i++ )
    {
      str.Format ( _T("|%llu"), (unsigned long long)(DWORD_PTR)TabItem ( oTab, i ).lParam );
      vLines.push_back ( TabText ( oTab, i ) + str );
    }
    str.Format ( _T("current %d"), oTab.GetCurSel ( ) );
    vLines.push_back ( str );
    return vLines;
}

static bool MakeTabs ( CTabCtrl& oTab, ControlHost& oHost, UINT nID, DWORD dwExtra = 0, CWnd *pParent = nullptr )
{
    return oTab.Create ( WS_CHILD | dwExtra, CRect(0, 0, 300, 100)
                       , pParent ? pParent : oHost.Parent(), nID ) != FALSE;
}

static void AddTab ( CTabCtrl& oTab, LPCTSTR lpszText, DWORD_PTR dwData, int nImage = -1 )
{
    oTab.InsertItem ( TCIF_TEXT | TCIF_PARAM | TCIF_IMAGE, oTab.GetItemCount(), lpszText, nImage, (LPARAM)dwData );
}

// A duplicate, an empty text, and one item data above 32 bits in a 64-bit build
static void FillTabs ( CTabCtrl& oTab )
{
    const DWORD_PTR dwWide = sizeof(DWORD_PTR) == 8 ? (DWORD_PTR)0x123456789AULL : 0xFEDCBA98u;
    AddTab ( oTab, _T("General"), 10 );
    AddTab ( oTab, _T("Links"),   dwWide );
    AddTab ( oTab, _T(""),        0 );
    AddTab ( oTab, _T("General"), 13 );
}

// A parent that counts the tab changes it is told of
class TabParent : public CWnd
{
public:
    int m_nChange = 0;
protected:
    virtual BOOL OnNotify ( WPARAM, LPARAM lParam, LRESULT *pResult ) override
    {
        const UINT nCode = reinterpret_cast<NMHDR *>( lParam )->code;
        if ( nCode == TCN_SELCHANGE || nCode == TCN_SELCHANGING )
          ++m_nChange;
        *pResult = 0;
        return TRUE;
    }
};

static void TabPair_Cases()
{
    TF_CASE("tab pair: round trip (texts, item data, current tab, a long text, none current)")
    {
        ControlHost oHost;
        CTabCtrl    oFrom, oTo;
        TF_CHECK(MakeTabs(oFrom, oHost, 2001) && MakeTabs(oTo, oHost, 2002));
        FillTabs ( oFrom );
        oFrom.SetCurSel ( 2 );
        P3PmsgItem oBody ( L"Tabs", P3PmsgData() );
        TF_CHECK_EQ(CTabCtrl_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(AttrInt(oBody, L"CurSel"), 2);
        TF_CHECK_EQ(AttrInt(oBody, L"v"), CTabCtrl_LayoutVersion);
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        const std::vector<CString> vTo = TabSnapshot ( oTo );
        TF_CHECK(vTo == TabSnapshot(oFrom));
        TF_CHECK(vTo.size() == 5 && vTo[0] == _T("General|10") && vTo[2] == _T("|0")
              && vTo[3] == _T("General|13") && vTo[4] == _T("current 2"));

        // Longer than the first buffer the pair reads with
        const CString strLong ( _T('x'), 700 );
        AddTab ( oFrom, strLong, 14 );
        oFrom.SetCurSel ( -1 );
        TF_CHECK_EQ(CTabCtrl_Serialise(oFrom, oBody), 5);
        TF_CHECK_EQ(AttrInt(oBody, L"CurSel"), -1);
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 5);
        TF_CHECK(TabText(oTo, 4) == TabText(oFrom, 4));
        TF_CHECK_EQ(oTo.GetCurSel(), -1);
        TF_CHECK(TabSnapshot(oTo) == TabSnapshot(oFrom));
        printf ( "    a 700-character tab text is kept as %d characters\n", TabText(oFrom, 4).GetLength() );
    }

    TF_CASE("tab pair: idempotence (the same body twice gives the same state)")
    {
        ControlHost oHost;
        CTabCtrl    oFrom, oTo;
        TF_CHECK(MakeTabs(oFrom, oHost, 2001) && MakeTabs(oTo, oHost, 2002));
        FillTabs ( oFrom );
        oFrom.SetCurSel ( 1 );
        P3PmsgItem oBody ( L"Tabs", P3PmsgData() );
        CTabCtrl_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        const std::vector<CString> vOnce = TabSnapshot ( oTo );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        TF_CHECK(TabSnapshot(oTo) == vOnce);
        // Serialising into the same item again replaces it
        oFrom.DeleteItem ( 3 );
        TF_CHECK_EQ(CTabCtrl_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(TabSnapshot(oTo) == TabSnapshot(oFrom));
        TF_CHECK_EQ((int)oBody.r_Attr().GetCount(), 2);            // v, CurSel
    }

    TF_CASE("tab pair: replace (old tabs are gone, an empty body clears, the same tabs keep their images)")
    {
        ControlHost oHost;
        CTabCtrl    oFrom, oTo, oEmpty;
        TF_CHECK(MakeTabs(oFrom, oHost, 2001) && MakeTabs(oTo, oHost, 2002) && MakeTabs(oEmpty, oHost, 2003));
        FillTabs ( oFrom );
        oFrom.SetCurSel ( 3 );
        for ( int i = 0; i < 6; i++ )
          AddTab ( oTo, _T("old"), i, i );
        P3PmsgItem oBody ( L"Tabs", P3PmsgData() );
        CTabCtrl_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        TF_CHECK(TabSnapshot(oTo) == TabSnapshot(oFrom));
        TF_CHECK_EQ(TabItem(oTo, 1).iImage, -1);                   // new tabs: no image

        // Only the current tab differs: the tabs themselves are not rebuilt
        TCITEM oImage = { };
        oImage.mask   = TCIF_IMAGE;
        oImage.iImage = 5;
        oTo.SetItem ( 1, &oImage );
        SetAttrInt ( oBody, L"CurSel", 0 );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        TF_CHECK_EQ(oTo.GetCurSel(), 0);
        TF_CHECK_EQ(TabItem(oTo, 1).iImage, 5);
        // The same texts with other item data are other tabs
        oImage.mask   = TCIF_PARAM;
        oImage.lParam = 99;
        oFrom.SetItem ( 0, &oImage );
        CTabCtrl_Serialise ( oFrom, oBody );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        TF_CHECK(TabSnapshot(oTo) == TabSnapshot(oFrom));
        TF_CHECK_EQ(TabItem(oTo, 1).iImage, -1);

        P3PmsgItem oBodyEmpty ( L"Tabs", P3PmsgData() );
        TF_CHECK_EQ(CTabCtrl_Serialise(oEmpty, oBodyEmpty), 0);
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBodyEmpty), 0);
        TF_CHECK_EQ(oTo.GetItemCount(), 0);
        TF_CHECK_EQ(oTo.GetCurSel(), -1);
    }

    TF_CASE("tab pair: rejection (newer @v, bad types, CurSel out of range, too many tabs)")
    {
        ControlHost oHost;
        CTabCtrl    oTo;
        TF_CHECK(MakeTabs(oTo, oHost, 2002));
        FillTabs ( oTo );
        oTo.SetCurSel ( 1 );
        const std::vector<CString> vKept = TabSnapshot ( oTo );
        auto Body = []( LPCWSTR lpszAttr, const P3PmsgData& oValue, const P3PmsgData& oData )
        {
            P3PmsgItem b ( L"Tabs", P3PmsgData() );
            b.r_Desc() += P3PmsgItem ( L"one", P3PmsgData((INT32)1) );
            b.r_Desc() += P3PmsgItem ( L"two", oData );
            b.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            return b;
        };
        const P3PmsgData oOne ( (INT32)1 ), oText ( L"1" );
        auto Refused = [&]( const P3PmsgItem& b )
        {
            return CTabCtrl_Deserialise ( oTo, b ) == -1 && TabSnapshot ( oTo ) == vKept;
        };
        TF_CHECK(Refused(Body(L"v",      P3PmsgData((INT32)2),  oOne)));
        TF_CHECK(Refused(Body(L"v",      P3PmsgData((INT32)0),  oOne)));
        TF_CHECK(Refused(Body(L"CurSel", P3PmsgData((INT32)2),  oOne)));   // past the last tab
        TF_CHECK(Refused(Body(L"CurSel", P3PmsgData((INT32)-2), oOne)));
        TF_CHECK(Refused(Body(L"CurSel", oText,                 oOne)));
        TF_CHECK(Refused(Body(L"CurSel", oOne,                  P3PmsgData(2.5))));
        P3PmsgItem oMany ( L"Tabs", P3PmsgData() );
        for ( int i = 0; i < CTabCtrl_SerialiseMax; i++ )
          oMany.r_Desc() += P3PmsgItem ( L"t", P3PmsgData((INT32)i) );
        P3PmsgItem oTooMany ( oMany );
        oTooMany.r_Desc() += P3PmsgItem ( L"t", P3PmsgData((INT32)0) );
        TF_CHECK(Refused(oTooMany));
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oMany), CTabCtrl_SerialiseMax);
        AddTab ( oTo, _T("t"), 0 );
        P3PmsgItem oOut ( L"Tabs", P3PmsgData() );
        TF_CHECK_EQ(CTabCtrl_Serialise(oTo, oOut), -1);
        TF_CHECK(!oOut.IsAttributed() && !oOut.IsDescendant());
    }

    TF_CASE("tab pair: input untouched, and the parent is told nothing")
    {
        ControlHost oHost;
        TabParent   oParent;
        CTabCtrl    oFrom, oTo;
        TF_CHECK(oParent.CreateEx ( 0, AfxRegisterWndClass(0), _T(""), WS_CHILD, CRect(0, 0, 300, 300)
                                  , oHost.Parent(), 2004 ) != FALSE);
        TF_CHECK(MakeTabs(oFrom, oHost, 2001) && MakeTabs(oTo, oHost, 2002, 0, &oParent));
        FillTabs ( oFrom );
        oFrom.SetCurSel ( 2 );
        P3PmsgItem oBody ( L"Tabs", P3PmsgData() );
        CTabCtrl_Serialise ( oFrom, oBody );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBody), 4);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        TF_CHECK_EQ(oParent.m_nChange, 0);                         // what the header promises
        P3PmsgItem oBare ( L"Tabs", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTo, oBare), 0);
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed() && !oBare.IsDescendant());
    }
}

// ---------------------------------------------------------------------------
// Texts longer than a Msgcore name (63 characters), in every pair that has them
// ---------------------------------------------------------------------------

static void LongText_Cases()
{
    // 63 is the last that fits a name. Each text ends in a letter of its own,
    // so one cut short cannot pass for another
    static const int aLength[] = { 63, 64, 65, 700 };
    auto Text = []( int nLength, TCHAR chLast ) { return CString ( _T('x'), nLength - 1 ) + chLast; };

    TF_CASE("long texts: combo box, list box, tree and tab entries come back whole")
    {
        ControlHost oHost;
        CComboBox   oCombo, oCombo2;
        CListBox    oList,  oList2;
        CTreeCtrl   oTree,  oTree2;
        CTabCtrl    oTab,   oTab2;
        TF_CHECK(MakeCombo(oCombo, oHost, 2101) && MakeCombo(oCombo2, oHost, 2102)
              && MakeListBox(oList, oHost, 2103) && MakeListBox(oList2, oHost, 2104)
              && MakeTree(oTree, oHost, 2105) && MakeTree(oTree2, oHost, 2106)
              && MakeTabs(oTab, oHost, 2107) && MakeTabs(oTab2, oHost, 2108));
        HTREEITEM hParent = TVI_ROOT;
        for ( int n : aLength )
        {
          const CString str = Text ( n, _T('a') );
          oCombo.AddString ( str );
          oList.AddString ( str );
          hParent = AddTreeItem ( oTree, str, n, hParent );
          AddTab ( oTab, str, n );
        }
        P3PmsgItem b1 ( L"b", P3PmsgData() ), b2 ( L"b", P3PmsgData() ), b3 ( L"b", P3PmsgData() ), b4 ( L"b", P3PmsgData() );
        TF_CHECK_EQ(CComboBox_Serialise(oCombo, b1), 4);
        TF_CHECK_EQ(CListBox_Serialise(oList, b2), 4);
        TF_CHECK_EQ(CTreeCtrl_Serialise(oTree, b3), 4);
        TF_CHECK_EQ(CTabCtrl_Serialise(oTab, b4), 4);
        TF_CHECK_EQ(CComboBox_Deserialise(oCombo2, b1), 4);
        TF_CHECK_EQ(CListBox_Deserialise(oList2, b2), 4);
        TF_CHECK_EQ(CTreeCtrl_Deserialise(oTree2, b3), 4);
        TF_CHECK_EQ(CTabCtrl_Deserialise(oTab2, b4), 4);
        TF_CHECK(ComboSnapshot(oCombo2) == ComboSnapshot(oCombo));
        TF_CHECK(ListBoxSnapshot(oList2) == ListBoxSnapshot(oList));
        TF_CHECK(TreeSnapshot(oTree2) == TreeSnapshot(oTree));
        TF_CHECK(TabSnapshot(oTab2) == TabSnapshot(oTab));
        HTREEITEM h = oTree2.GetRootItem ( );
        for ( int i = 0; i < 4; i++ )
        {
          const CString str = Text ( aLength[i], _T('a') );
          CString strCombo, strList;
          oCombo2.GetLBText ( i, strCombo );
          oList2.GetText ( i, strList );
          TF_CHECK(strCombo == str && strList == str && TabText(oTab2, i) == str && oTree2.GetItemText(h) == str);
          h = oTree2.GetChildItem ( h );
        }
        // One that fits is written exactly as before: a name, nothing more
        P3PmsgCurs oCurs ( b1.r_Desc() );
        TF_CHECK(oCurs.Goto(0) && !oCurs.r_item().IsAttributed());
        TF_CHECK(oCurs.Goto(1) && oCurs.r_item().IsAttributed());
    }

    TF_CASE("long texts: list control headers, rows and cells come back whole")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(oFrom.Create ( WS_CHILD | LVS_REPORT, CRect(0, 0, 300, 200), oHost.Parent(), 2111 ) != FALSE);
        TF_CHECK(oTo.Create   ( WS_CHILD | LVS_REPORT, CRect(0, 0, 300, 200), oHost.Parent(), 2112 ) != FALSE);
        oFrom.InsertColumn ( 0, Text ( 64, _T('h') ), LVCFMT_LEFT, 50 );
        oFrom.InsertColumn ( 1, Text ( 200, _T('i') ), LVCFMT_LEFT, 50 );
        for ( int i = 0; i < 4; i++ )
        {
          oFrom.InsertItem ( i, Text ( aLength[i], _T('r') ) );
          oFrom.SetItemText ( i, 1, Text ( aLength[i], _T('c') ) );
        }
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        TF_CHECK_EQ(CListCtrl_Serialise(oFrom, oBody), 4);
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 4);
        for ( int i = 0; i < 4; i++ )
          TF_CHECK(oTo.GetItemText(i, 0) == Text(aLength[i], _T('r')) && oTo.GetItemText(i, 1) == Text(aLength[i], _T('c')));
        for ( int c = 0; c < 2; c++ )
        {
          TCHAR    szText[512] = { 0 };
          LVCOLUMN oColumn     = { 0 };
          oColumn.mask       = LVCF_TEXT;
          oColumn.pszText    = szText;
          oColumn.cchTextMax = 512;
          TF_CHECK(oTo.GetColumn(c, &oColumn) && CString(oColumn.pszText) == ( c ? Text(200, _T('i')) : Text(64, _T('h')) ));
        }
    }

    TF_CASE("long texts: the limit, a text of the wrong type, and a surrogate pair at the cut")
    {
        ControlHost oHost;
        CComboBox   oFrom, oTo;
        TF_CHECK(MakeCombo(oFrom, oHost, 2121) && MakeCombo(oTo, oHost, 2122));
        const CString strMost = Text ( CControl_TextMax, _T('z') );
        oFrom.AddString ( strMost );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        TF_CHECK_EQ(CComboBox_Serialise(oFrom, oBody), 1);
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 1);
        CString str;
        oTo.GetLBText ( 0, str );
        TF_CHECK(str == strMost);
        oFrom.AddString ( strMost + _T("z") );
        TF_CHECK_EQ(CComboBox_Serialise(oFrom, oBody), -1);        // refused, not thrown

        const ComboState oKept = ComboSnapshot ( oTo );
        P3PmsgItem b ( L"Combo", P3PmsgData() ), e ( L"one", P3PmsgData((INT32)1) );
        SetAttrInt ( e, L"text", 5 );
        b.r_Desc() += e;
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, b), -1);
        TF_CHECK(ComboSnapshot(oTo) == oKept);

        // Characters 63 and 64 are one symbol
        const CString strPair = CString ( _T('x'), 62 ) + L"\xD83D\xDE00" + _T("end");
        oFrom.ResetContent ( );
        oFrom.AddString ( strPair );
        TF_CHECK_EQ(CComboBox_Serialise(oFrom, oBody), 1);
        P3PmsgCurs oCurs ( oBody.r_Desc() );
        TF_CHECK(oCurs.Goto(0) && wcslen(oCurs.r_item().r_name().c_name()) == 62);
        TF_CHECK_EQ(CComboBox_Deserialise(oTo, oBody), 1);
        oTo.GetLBText ( 0, str );
        TF_CHECK(str == strPair);
    }
}

// ---------------------------------------------------------------------------
// The range pairs: CSliderCtrl, CSpinButtonCtrl, CScrollBar (CRangeCtrl_Ext)
// ---------------------------------------------------------------------------

// Lower, Upper, Pos, then Page and Line (slider), Base (spin) or Page (bar)
typedef std::vector<int> RangeState;
static RangeState RangeSnapshot ( CSliderCtrl& o )
{ return { o.GetRangeMin(), o.GetRangeMax(), o.GetPos(), o.GetPageSize(), o.GetLineSize() }; }
static RangeState RangeSnapshot ( CSpinButtonCtrl& o )
{
    int nLower = 0, nUpper = 0;
    o.GetRange32 ( nLower, nUpper );
    return { nLower, nUpper, o.GetPos32(), (int)o.GetBase() };
}
static RangeState RangeSnapshot ( CScrollBar& o )
{
    SCROLLINFO i = { sizeof(i) };
    o.GetScrollInfo ( &i );
    return { i.nMin, i.nMax, i.nPos, (int)i.nPage, ( o.GetStyle() & WS_VISIBLE ) ? 1 : 0 };
}
static void SetRange ( CSliderCtrl& o, int nLower, int nUpper, int nPos )
{ o.SetRangeMin ( nLower ); o.SetRangeMax ( nUpper ); o.SetPageSize ( 7 ); o.SetLineSize ( 3 ); o.SetPos ( nPos ); }
static void SetRange ( CSpinButtonCtrl& o, int nLower, int nUpper, int nPos )
{ o.SetRange32 ( nLower, nUpper ); o.SetBase ( nLower < 0 && nUpper >= 0 ? 10 : 16 ); o.SetPos32 ( nPos ); }
static void SetRange ( CScrollBar& o, int nLower, int nUpper, int nPos )
{
    SCROLLINFO i = { sizeof(i), SIF_ALL, nLower, nUpper, 7, nPos, 0 };
    o.SetScrollInfo ( &i );
}
static bool MakeRange ( CSliderCtrl& o, CWnd *pParent, UINT nID )
{ return o.Create ( WS_CHILD | WS_VISIBLE, CRect(0, 0, 200, 30), pParent, nID ) != FALSE; }
static bool MakeRange ( CSpinButtonCtrl& o, CWnd *pParent, UINT nID )
{ return o.Create ( WS_CHILD | WS_VISIBLE, CRect(0, 0, 20, 30), pParent, nID ) != FALSE; }
static bool MakeRange ( CScrollBar& o, CWnd *pParent, UINT nID )
{ return o.Create ( WS_CHILD | WS_VISIBLE | SBS_HORZ, CRect(0, 0, 200, 20), pParent, nID ) != FALSE; }
static BOOL SaveRange ( CSliderCtrl& o, P3PmsgItem& b )           { return CSliderCtrl_Serialise ( o, b ); }
static BOOL SaveRange ( CSpinButtonCtrl& o, P3PmsgItem& b )       { return CSpinButtonCtrl_Serialise ( o, b ); }
static BOOL SaveRange ( CScrollBar& o, P3PmsgItem& b )            { return CScrollBar_Serialise ( o, b ); }
static BOOL LoadRange ( CSliderCtrl& o, const P3PmsgItem& b )     { return CSliderCtrl_Deserialise ( o, b ); }
static BOOL LoadRange ( CSpinButtonCtrl& o, const P3PmsgItem& b ) { return CSpinButtonCtrl_Deserialise ( o, b ); }
static BOOL LoadRange ( CScrollBar& o, const P3PmsgItem& b )      { return CScrollBar_Deserialise ( o, b ); }

// Counts every scroll message and notification
class RangeParent : public CWnd
{
public:
    int m_nTold = 0;
protected:
    virtual LRESULT WindowProc ( UINT nMsg, WPARAM wParam, LPARAM lParam ) override
    {
        if ( nMsg == WM_HSCROLL || nMsg == WM_VSCROLL ||
             ( nMsg == WM_NOTIFY && reinterpret_cast<NMHDR *>( lParam )->code == UDN_DELTAPOS ) )
          ++m_nTold;
        return CWnd::WindowProc ( nMsg, wParam, lParam );
    }
};

// The five standard tests, the same for the three controls
template <class TCtrl>
static void RangeStandard ( const RangeState& oDefault )
{
    ControlHost oHost;
    RangeParent oParent;
    TCtrl       oFrom, oTo;
    TF_CHECK(oParent.CreateEx ( 0, AfxRegisterWndClass(0), _T(""), WS_CHILD, CRect(0, 0, 300, 300)
                              , oHost.Parent(), 2200 ) != FALSE);
    TF_CHECK(MakeRange(oFrom, oHost.Parent(), 2201) && MakeRange(oTo, &oParent, 2202));

    // Round trip and replace: each range lies wholly clear of the one before,
    // above or below, so a setter that clips to the old range shows. Past 16
    // bits too, where the old messages stop
    P3PmsgItem oBody ( L"Range", P3PmsgData() );
    static const int aRange[][3] = { { -50, 250, 120 }, { 100000, 900000, 654321 }, { -900000, -100000, -654321 }, { 5, 5 + 6, 5 } };
    for ( const auto& r : aRange )
    {
      SetRange ( oFrom, r[0], r[1], r[2] );
      TF_CHECK_EQ(RangeSnapshot(oFrom)[2], r[2]);                  // the fill took
      TF_CHECK(SaveRange(oFrom, oBody));
      TF_CHECK(LoadRange(oTo, oBody));
      TF_CHECK(RangeSnapshot(oTo) == RangeSnapshot(oFrom));
      TF_CHECK_EQ(RangeSnapshot(oTo)[0], r[0]);
      TF_CHECK_EQ(RangeSnapshot(oTo)[1], r[1]);
      TF_CHECK_EQ(RangeSnapshot(oTo)[2], r[2]);
      TF_CHECK_EQ(RangeSnapshot(oTo)[3], RangeSnapshot(oFrom)[3]);
    }
    // Idempotence
    const RangeState oOnce = RangeSnapshot ( oTo );
    TF_CHECK(LoadRange(oTo, oBody) && RangeSnapshot(oTo) == oOnce);

    // Rejection
    SetRange ( oFrom, 10, 90, 40 );
    SetRange ( oTo, 0, 50, 20 );
    const RangeState oKept = RangeSnapshot ( oTo );
    auto Refused = [&]( LPCWSTR lpszName, const P3PmsgData& oValue )
    {
        P3PmsgItem b ( L"Range", P3PmsgData() );
        SaveRange ( oFrom, b );
        b.r_Attr().DeclareItem ( lpszName, oValue, true );
        return !LoadRange ( oTo, b ) && RangeSnapshot ( oTo ) == oKept;
    };
    TF_CHECK(Refused(L"v",     P3PmsgData((INT32)2)));
    TF_CHECK(Refused(L"v",     P3PmsgData((INT32)0)));
    TF_CHECK(Refused(L"Pos",   P3PmsgData((INT32)91)));
    TF_CHECK(Refused(L"Pos",   P3PmsgData((INT32)9)));
    TF_CHECK(Refused(L"Pos",   P3PmsgData(L"40")));
    TF_CHECK(Refused(L"Upper", P3PmsgData((INT64)1 << 40)));
    TF_CHECK(Refused(L"Lower", P3PmsgData(2.5)));

    // Input untouched, an empty body gives the defaults, the parent is told nothing
    const std::string strBefore = BodyImage ( oBody );
    TF_CHECK(LoadRange(oTo, oBody));
    TF_CHECK_EQ(BodyImage(oBody), strBefore);
    P3PmsgItem oBare ( L"Range", P3PmsgData() );
    const std::string strBare = BodyImage ( oBare );
    TF_CHECK(LoadRange(oTo, oBare));
    TF_CHECK(RangeSnapshot(oTo) == oDefault);
    TF_CHECK_EQ(BodyImage(oBare), strBare);
    TF_CHECK(!oBare.IsAttributed() && !oBare.IsDescendant());
    TF_CHECK_EQ(oParent.m_nTold, 0);
}

static void RangePair_Cases()
{
    TF_CASE("slider pair: the five standard tests")
    {
        RangeStandard<CSliderCtrl> ( { 0, 100, 0, 20, 1 } );
    }
    TF_CASE("spin button pair: the five standard tests")
    {
        RangeStandard<CSpinButtonCtrl> ( { 0, 100, 0, 10 } );
    }
    TF_CASE("scroll bar pair: the five standard tests")
    {
        RangeStandard<CScrollBar> ( { 0, 100, 0, 0, 1 } );         // 1: still visible
    }

    TF_CASE("range pairs: what each control can and cannot show")
    {
        ControlHost     oHost;
        CSliderCtrl     oSlider;
        CSpinButtonCtrl oSpin;
        CScrollBar      oBar;
        TF_CHECK(MakeRange(oSlider, oHost.Parent(), 2211) && MakeRange(oSpin, oHost.Parent(), 2212)
              && MakeRange(oBar, oHost.Parent(), 2213));
        auto Body = []( std::initializer_list<std::pair<LPCWSTR, int>> vFields )
        {
            P3PmsgItem b ( L"Range", P3PmsgData() );
            for ( const auto& f : vFields )
              SetAttrInt ( b, f.first, f.second );
            return b;
        };
        // Upside down: only a spin button
        const P3PmsgItem oDown = Body ( { { L"Lower", 100 }, { L"Upper", 0 }, { L"Pos", 30 } } );
        TF_CHECK(!CSliderCtrl_Deserialise(oSlider, oDown) && !CScrollBar_Deserialise(oBar, oDown));
        TF_CHECK(CSpinButtonCtrl_Deserialise(oSpin, oDown));
        TF_CHECK(RangeSnapshot(oSpin) == RangeState({ 100, 0, 30, 10 }));
        P3PmsgItem oBack ( L"Range", P3PmsgData() );
        TF_CHECK(CSpinButtonCtrl_Serialise(oSpin, oBack) && AttrInt(oBack, L"Lower") == 100);
        // Wider than a slider or bar can measure
        const P3PmsgItem oWide = Body ( { { L"Lower", INT_MIN }, { L"Upper", INT_MAX }, { L"Pos", 0 } } );
        TF_CHECK(!CSliderCtrl_Deserialise(oSlider, oWide) && !CScrollBar_Deserialise(oBar, oWide));
        // An empty range
        const P3PmsgItem oNone = Body ( { { L"Upper", 0 } } );
        TF_CHECK(CSliderCtrl_Deserialise(oSlider, oNone) && CScrollBar_Deserialise(oBar, oNone));
        TF_CHECK_EQ(oSlider.GetRangeMax(), 0);
        // A page takes positions from the end of a scroll bar, not of a slider
        TF_CHECK(CScrollBar_Deserialise(oBar,   Body ( { { L"Page", 10 }, { L"Pos", 91 } } )));
        TF_CHECK_EQ(oBar.GetScrollPos(), 91);
        TF_CHECK(!CScrollBar_Deserialise(oBar,  Body ( { { L"Page", 10 }, { L"Pos", 92 } } )));
        TF_CHECK(!CScrollBar_Deserialise(oBar,  Body ( { { L"Page", 102 } } )));
        TF_CHECK(CScrollBar_Deserialise(oBar,   Body ( { { L"Page", 101 } } )));   // nothing to scroll
        TF_CHECK((oBar.GetStyle() & WS_VISIBLE) != 0);
        TF_CHECK(CSliderCtrl_Deserialise(oSlider, Body ( { { L"Page", 10 }, { L"Pos", 100 } } )));
        TF_CHECK(!CSliderCtrl_Deserialise(oSlider, Body ( { { L"Page", -1 } } )));
        TF_CHECK(!CSliderCtrl_Deserialise(oSlider, Body ( { { L"Line", -1 } } )));
        TF_CHECK(!CSpinButtonCtrl_Deserialise(oSpin, Body ( { { L"Base", 8 } } )));
        // Hexadecimal, across zero: Windows itself would move the position
        TF_CHECK(!CSpinButtonCtrl_Deserialise(oSpin, Body ( { { L"Lower", -50 }, { L"Pos", 20 }, { L"Base", 16 } } )));
        TF_CHECK(CSpinButtonCtrl_Deserialise(oSpin,  Body ( { { L"Lower", -50 }, { L"Pos", 20 } } )));
        oSpin.SetBase ( 16 );
        TF_CHECK(!CSpinButtonCtrl_Serialise(oSpin, oBack));
        // One layout: a slider's body moves a scroll bar and a spin button
        P3PmsgItem oShared ( L"Range", P3PmsgData() );
        SetRange ( oSlider, 10, 60, 33 );
        TF_CHECK(CSliderCtrl_Serialise(oSlider, oShared));
        TF_CHECK(CScrollBar_Deserialise(oBar, oShared) && oBar.GetScrollPos() == 33);
        TF_CHECK(CSpinButtonCtrl_Deserialise(oSpin, oShared) && oSpin.GetPos32() == 33);
    }

    TF_CASE("spin button pair: its buddy (text follows a restore; a text that is no number is not saved)")
    {
        ControlHost     oHost;
        CEdit           oEdit;
        CSpinButtonCtrl oSpin;
        TF_CHECK(oEdit.Create ( WS_CHILD, CRect(0, 0, 60, 24), oHost.Parent(), 2221 ) != FALSE);
        TF_CHECK(oSpin.Create ( WS_CHILD | UDS_SETBUDDYINT, CRect(60, 0, 80, 24), oHost.Parent(), 2222 ) != FALSE);
        oSpin.SetBuddy ( &oEdit );
        P3PmsgItem b ( L"Range", P3PmsgData() );
        SetAttrInt ( b, L"Pos", 42 );
        TF_CHECK(CSpinButtonCtrl_Deserialise(oSpin, b));
        CString str;
        oEdit.GetWindowText ( str );
        TF_CHECK(str == _T("42"));
        oEdit.SetWindowText ( _T("57") );                          // typed by the user
        P3PmsgItem oOut ( L"Range", P3PmsgData() );
        TF_CHECK(CSpinButtonCtrl_Serialise(oSpin, oOut));
        TF_CHECK_EQ(AttrInt(oOut, L"Pos"), 57);
        oEdit.SetWindowText ( _T("fifty") );
        P3PmsgItem oNothing ( L"Range", P3PmsgData() );
        TF_CHECK(!CSpinButtonCtrl_Serialise(oSpin, oNothing));
        TF_CHECK(!oNothing.IsAttributed());
    }
}

// ---------------------------------------------------------------------------
// The date pairs: CDateTimeCtrl, CMonthCalCtrl (CDateCtrl_Ext)
// ---------------------------------------------------------------------------

// Read straight from the controls: date, time, until, least and most with times
typedef std::vector<int> DateState;
static int DateOf ( const SYSTEMTIME& st ) { return st.wYear * 10000 + st.wMonth * 100 + st.wDay; }
static int TimeOf ( const SYSTEMTIME& st ) { return st.wHour * 10000 + st.wMinute * 100 + st.wSecond; }
static SYSTEMTIME MakeTime ( int nDate, int nTime = 0 )
{
    SYSTEMTIME st = { (WORD)( nDate / 10000 ), (WORD)( nDate / 100 % 100 ), 0, (WORD)( nDate % 100 )
                    , (WORD)( nTime / 10000 ), (WORD)( nTime / 100 % 100 ), (WORD)( nTime % 100 ), 0 };
    return st;
}
static DateState DateSnapshot ( CDateTimeCtrl& o )
{
    SYSTEMTIME  st = { }, r[2] = { };
    const DWORD dwState = DateTime_GetSystemtime ( o.m_hWnd, &st );
    const DWORD dwRange = DateTime_GetRange ( o.m_hWnd, r );
    return { dwState == GDT_VALID ? DateOf(st) : 0, dwState == GDT_VALID ? TimeOf(st) : 0
           , ( dwRange & GDTR_MIN ) ? DateOf(r[0]) : 0, ( dwRange & GDTR_MIN ) ? TimeOf(r[0]) : 0
           , ( dwRange & GDTR_MAX ) ? DateOf(r[1]) : 0, ( dwRange & GDTR_MAX ) ? TimeOf(r[1]) : 0 };
}
static DateState DateSnapshot ( CMonthCalCtrl& o )
{
    SYSTEMTIME s[2] = { }, r[2] = { };
    if ( o.GetStyle() & MCS_MULTISELECT )
      MonthCal_GetSelRange ( o.m_hWnd, s );
    else
    {
      MonthCal_GetCurSel ( o.m_hWnd, s );
      s[1] = s[0];
    }
    const DWORD dwRange = MonthCal_GetRange ( o.m_hWnd, r );
    return { DateOf(s[0]), DateOf(s[1]), ( dwRange & GDTR_MIN ) ? DateOf(r[0]) : 0, ( dwRange & GDTR_MAX ) ? DateOf(r[1]) : 0 };
}
static bool MakeDate ( CDateTimeCtrl& o, CWnd *pParent, UINT nID, DWORD dwExtra = 0 )
{ return o.Create ( WS_CHILD | dwExtra, CRect(0, 0, 200, 24), pParent, nID ) != FALSE; }
static bool MakeDate ( CMonthCalCtrl& o, CWnd *pParent, UINT nID, DWORD dwExtra = 0 )
{ return o.Create ( WS_CHILD | dwExtra, CRect(0, 0, 250, 200), pParent, nID ) != FALSE; }

static P3PmsgItem DateBody ( std::initializer_list<std::pair<LPCWSTR, int>> vFields )
{
    P3PmsgItem b ( L"Date", P3PmsgData() );
    for ( const auto& f : vFields )
      SetAttrInt ( b, f.first, f.second );
    return b;
}

static void DatePair_Cases()
{
    TF_CASE("date picker pair: round trip, idempotence and replace (date, time, limits, none)")
    {
        ControlHost   oHost;
        CDateTimeCtrl oFrom, oTo;
        TF_CHECK(MakeDate(oFrom, oHost.Parent(), 2301, DTS_SHOWNONE) && MakeDate(oTo, oHost.Parent(), 2302, DTS_SHOWNONE));
        SYSTEMTIME st = MakeTime ( 20261217, 143005 ), r[2] = { MakeTime ( 20260101, 80000 ), MakeTime ( 20271231, 170000 ) };
        DateTime_SetRange ( oFrom.m_hWnd, GDTR_MIN | GDTR_MAX, r );
        TF_CHECK(DateTime_SetSystemtime ( oFrom.m_hWnd, GDT_VALID, &st ) != 0);
        P3PmsgItem oBody ( L"Date", P3PmsgData() );
        TF_CHECK(CDateTimeCtrl_Serialise(oFrom, oBody));
        TF_CHECK_EQ(AttrInt(oBody, L"Date"), 20261217);
        TF_CHECK_EQ(AttrInt(oBody, L"Time"), 143005);
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, oBody));
        TF_CHECK(DateSnapshot(oTo) == DateState({ 20261217, 143005, 20260101, 80000, 20271231, 170000 }));
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, oBody));
        TF_CHECK(DateSnapshot(oTo) == DateSnapshot(oFrom));
        // Limits wholly clear of the old ones, then one limit, then none
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, DateBody ( { { L"Date", 19991231 }, { L"Least", 19990101 }, { L"Most", 20000101 } } )));
        TF_CHECK(DateSnapshot(oTo) == DateState({ 19991231, 0, 19990101, 0, 20000101, 0 }));
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, DateBody ( { { L"Date", 20300228 }, { L"Least", 20300101 } } )));
        TF_CHECK(DateSnapshot(oTo) == DateState({ 20300228, 0, 20300101, 0, 0, 0 }));
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, DateBody ( { { L"Date", 18000101 }, { L"Time", 235959 } } )));
        TF_CHECK(DateSnapshot(oTo) == DateState({ 18000101, 235959, 0, 0, 0, 0 }));
        // No date, into the same item, then out of it
        DateTime_SetSystemtime ( oFrom.m_hWnd, GDT_NONE, &st );
        TF_CHECK(CDateTimeCtrl_Serialise(oFrom, oBody));
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, oBody));
        TF_CHECK(DateSnapshot(oTo) == DateState({ 0, 0, 20260101, 80000, 20271231, 170000 }));
        TF_CHECK(CDateTimeCtrl_Deserialise(oTo, P3PmsgItem ( L"Date", P3PmsgData() )));
        TF_CHECK(DateSnapshot(oTo) == DateState({ 0, 0, 0, 0, 0, 0 }));
    }

    TF_CASE("month calendar pair: round trip, idempotence and replace (one day, several days, limits)")
    {
        ControlHost   oHost;
        CMonthCalCtrl oOne, oOneTo, oMany, oManyTo;
        TF_CHECK(MakeDate(oOne, oHost.Parent(), 2311) && MakeDate(oOneTo, oHost.Parent(), 2312)
              && MakeDate(oMany, oHost.Parent(), 2313, MCS_MULTISELECT) && MakeDate(oManyTo, oHost.Parent(), 2314, MCS_MULTISELECT));
        oMany.SetMaxSelCount ( 14 );
        oManyTo.SetMaxSelCount ( 10 );
        SYSTEMTIME st = MakeTime ( 20280229 ), r[2] = { MakeTime ( 20280101 ), MakeTime ( 20281231 ) };
        MonthCal_SetRange ( oOne.m_hWnd, GDTR_MIN | GDTR_MAX, r );
        TF_CHECK(MonthCal_SetCurSel ( oOne.m_hWnd, &st ) != 0);
        P3PmsgItem oBody ( L"Date", P3PmsgData() );
        TF_CHECK(CMonthCalCtrl_Serialise(oOne, oBody));
        TF_CHECK(CMonthCalCtrl_Deserialise(oOneTo, oBody) && CMonthCalCtrl_Deserialise(oOneTo, oBody));
        TF_CHECK(DateSnapshot(oOneTo) == DateState({ 20280229, 20280229, 20280101, 20281231 }));
        TF_CHECK(CMonthCalCtrl_Deserialise(oManyTo, oBody));
        TF_CHECK(DateSnapshot(oManyTo) == DateState({ 20280229, 20280229, 20280101, 20281231 }));
        // Ten days, over the end of a year: the most the other one takes
        SYSTEMTIME s[2] = { MakeTime ( 20261227 ), MakeTime ( 20270105 ) };
        TF_CHECK(MonthCal_SetSelRange ( oMany.m_hWnd, s ) != 0);
        TF_CHECK(CMonthCalCtrl_Serialise(oMany, oBody));
        TF_CHECK(CMonthCalCtrl_Deserialise(oManyTo, oBody));
        TF_CHECK(DateSnapshot(oManyTo) == DateState({ 20261227, 20270105, 0, 0 }));      // limits gone
        const DateState oKeptOne = DateSnapshot ( oOneTo ), oKeptMany = DateSnapshot ( oManyTo );
        TF_CHECK(!CMonthCalCtrl_Deserialise(oOneTo, oBody));                              // one day only
        s[1] = MakeTime ( 20270106 );
        MonthCal_SetSelRange ( oMany.m_hWnd, s );
        CMonthCalCtrl_Serialise ( oMany, oBody );
        TF_CHECK(!CMonthCalCtrl_Deserialise(oManyTo, oBody));                             // eleven
        TF_CHECK(!CMonthCalCtrl_Deserialise(oOneTo, P3PmsgItem ( L"Date", P3PmsgData() )));
        TF_CHECK(DateSnapshot(oOneTo) == oKeptOne && DateSnapshot(oManyTo) == oKeptMany);
    }

    TF_CASE("date pairs: rejection (newer @v, bad types, dates that do not exist, outside the limits)")
    {
        ControlHost   oHost;
        CDateTimeCtrl oPicker;
        CMonthCalCtrl oCalendar;
        TF_CHECK(MakeDate(oPicker, oHost.Parent(), 2321) && MakeDate(oCalendar, oHost.Parent(), 2322, MCS_MULTISELECT));
        const P3PmsgItem oGood = DateBody ( { { L"Date", 20260615 }, { L"Least", 20260601 }, { L"Most", 20260630 } } );
        TF_CHECK(CDateTimeCtrl_Deserialise(oPicker, oGood) && CMonthCalCtrl_Deserialise(oCalendar, oGood));
        const DateState oKeptP = DateSnapshot ( oPicker ), oKeptC = DateSnapshot ( oCalendar );
        auto Refused = [&]( const P3PmsgItem& b )
        {
            return !CDateTimeCtrl_Deserialise ( oPicker, b ) && DateSnapshot ( oPicker ) == oKeptP &&
                   !CMonthCalCtrl_Deserialise ( oCalendar, b ) && DateSnapshot ( oCalendar ) == oKeptC;
        };
        TF_CHECK(Refused(DateBody ( { { L"Date", 20260615 }, { L"v", 2 } } )));
        for ( int nDate : { 20260229, 20260431, 20261301, 20260001, 20260100, 17520913, 16010101, 100000101, -20260101, 5 } )
          TF_CHECK(Refused(DateBody ( { { L"Date", nDate } } )));
        TF_CHECK(Refused(DateBody ( { { L"Date", 20260615 }, { L"Least", 20260616 } } )));
        TF_CHECK(Refused(DateBody ( { { L"Date", 20260615 }, { L"Most", 20260614 } } )));
        TF_CHECK(Refused(DateBody ( { { L"Date", 20260615 }, { L"Most", 20260230 } } )));
        TF_CHECK(Refused(DateBody ( { } )));                       // no date, and neither can show none
        {
          P3PmsgItem b ( L"Date", P3PmsgData() );
          b.r_Attr().DeclareItem ( L"Date", P3PmsgData(L"20260615"), true );
          TF_CHECK(Refused(b));
        }
        for ( int nTime : { 240000, 126000, 120060, -1 } )
          TF_CHECK(!CDateTimeCtrl_Deserialise(oPicker, DateBody ( { { L"Date", 20260615 }, { L"Time", nTime } } )));
        TF_CHECK(!CDateTimeCtrl_Deserialise(oPicker, DateBody ( { { L"Date", 20260615 }, { L"Time", 120000 }
                                                                , { L"Most", 20260615 }, { L"MostTime", 115959 } } )));
        TF_CHECK(!CMonthCalCtrl_Deserialise(oCalendar, DateBody ( { { L"Date", 20260615 }, { L"Until", 20260614 } } )));
        TF_CHECK(DateSnapshot(oPicker) == oKeptP && DateSnapshot(oCalendar) == oKeptC);
        // The ends the controls do show
        for ( int nDate : { 17520914, 99991231 } )
        {
          TF_CHECK(CDateTimeCtrl_Deserialise(oPicker, DateBody ( { { L"Date", nDate } } )));
          TF_CHECK_EQ(DateSnapshot(oPicker)[0], nDate);
          TF_CHECK(CMonthCalCtrl_Deserialise(oCalendar, DateBody ( { { L"Date", nDate } } )));
          TF_CHECK_EQ(DateSnapshot(oCalendar)[0], nDate);
        }
    }

    TF_CASE("date pairs: input untouched, and one body serves both")
    {
        ControlHost   oHost;
        CDateTimeCtrl oPicker;
        CMonthCalCtrl oCalendar;
        TF_CHECK(MakeDate(oPicker, oHost.Parent(), 2331) && MakeDate(oCalendar, oHost.Parent(), 2332));
        const P3PmsgItem b = DateBody ( { { L"Date", 20261217 }, { L"Time", 91500 } } );
        const std::string strBefore = BodyImage ( b );
        TF_CHECK(CDateTimeCtrl_Deserialise(oPicker, b) && CMonthCalCtrl_Deserialise(oCalendar, b));
        TF_CHECK_EQ(BodyImage(b), strBefore);
        TF_CHECK_EQ(DateSnapshot(oCalendar)[0], 20261217);
        P3PmsgItem oOut ( L"Date", P3PmsgData() );
        TF_CHECK(CMonthCalCtrl_Serialise(oCalendar, oOut) && CDateTimeCtrl_Deserialise(oPicker, oOut));
        TF_CHECK(DateSnapshot(oPicker) == DateState({ 20261217, 0, 0, 0, 0, 0 }));
        const P3PmsgItem oBare ( L"Date", P3PmsgData() );
        const std::string strBare = BodyImage ( oBare );
        TF_CHECK(!CDateTimeCtrl_Deserialise(oPicker, oBare) && !CMonthCalCtrl_Deserialise(oCalendar, oBare));
        TF_CHECK_EQ(BodyImage(oBare), strBare);
        TF_CHECK(!oBare.IsAttributed() && !oBare.IsDescendant());
    }
}

// ---------------------------------------------------------------------------
// CRichEditCtrl_Serialise / CRichEditCtrl_Deserialise
// ---------------------------------------------------------------------------

static DWORD CALLBACK RichOut ( DWORD_PTR dw, LPBYTE p, LONG n, LONG *pn )
{ reinterpret_cast<std::string *>( dw )->append ( (const char *)p, n ); *pn = n; return 0; }
static std::string RichRtf ( CRichEditCtrl& o )
{
    std::string str;
    EDITSTREAM  e = { (DWORD_PTR)&str, 0, &RichOut };
    o.StreamOut ( SF_RTF, e );
    return str;
}
static CString RichText ( CRichEditCtrl& o ) { CString str; o.GetWindowText ( str ); return str; }
static DWORD RichEffects ( CRichEditCtrl& o, int nFirst, int nLast )
{
    CHARRANGE    oWas;
    CHARFORMAT2  cf = { };
    cf.cbSize = sizeof(cf);
    o.GetSel ( oWas );
    o.SetSel ( nFirst, nLast );
    o.GetSelectionCharFormat ( cf );
    o.SetSel ( oWas );
    return cf.dwEffects & cf.dwMask & ( CFE_BOLD | CFE_ITALIC | CFE_UNDERLINE | CFE_STRIKEOUT );
}
static void RichFormat ( CRichEditCtrl& o, int nFirst, int nLast, DWORD dwEffects )
{
    CHARFORMAT2 cf = { };
    cf.cbSize    = sizeof(cf);
    cf.dwMask    = CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE | CFM_COLOR | CFM_SIZE | CFM_FACE;
    cf.dwEffects = dwEffects;
    cf.crTextColor = RGB(200, 10, 30);
    cf.yHeight   = 360;
    _tcscpy_s ( cf.szFaceName, _T("Courier New") );
    o.SetSel ( nFirst, nLast );
    o.SetSelectionCharFormat ( cf );
}
// Text, selection, read-only: everything but the formatting
static CString RichSnapshot ( CRichEditCtrl& o )
{
    CHARRANGE oSel;
    o.GetSel ( oSel );
    CString str;
    str.Format ( _T("|%ld|%ld|%d"), oSel.cpMin, oSel.cpMax, ( o.GetStyle() & ES_READONLY ) ? 1 : 0 );
    return RichText ( o ) + str;
}
static bool MakeRich ( CRichEditCtrl& o, ControlHost& oHost, UINT nID, DWORD dwExtra = 0 )
{ return o.Create ( WS_CHILD | ES_MULTILINE | dwExtra, CRect(0, 0, 300, 200), oHost.Parent(), nID ) != FALSE; }

static P3PmsgItem RichBody ( LPCWSTR lpszText, const std::string& strRtf )
{
    P3PmsgItem b ( L"Rich", P3PmsgData() );
    if ( lpszText )
      b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(lpszText) );
    b.r_Desc() += P3PmsgItem ( L"Rtf", P3PmsgData(strRtf.data(), strRtf.size(), VBLockData_BLOB32) );
    return b;
}

static void RichPair_Cases()
{
    TF_CASE("rich edit pair: plain text (round trip, idempotence, replace, formatting left behind)")
    {
        ControlHost   oHost;
        CRichEditCtrl oFrom, oTo;
        TF_CHECK(AfxInitRichEdit5() != FALSE);
        TF_CHECK(MakeRich(oFrom, oHost, 2401) && MakeRich(oTo, oHost, 2402));
        oFrom.SetWindowText ( _T("first\r\nsecond \u00e9 \u4e2d\r\nthird") );
        RichFormat ( oFrom, 0, 5, CFE_BOLD );
        oFrom.SetSel ( 2, 9 );                                     // "rst", the line end, "sec"
        oFrom.SetReadOnly ( );
        P3PmsgItem oBody ( L"Rich", P3PmsgData() );
        const int nLength = RichText(oFrom).GetLength();
        TF_CHECK_EQ(CRichEditCtrl_Serialise(oFrom, oBody), nLength);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 1);                // Text, and no Rtf
        TF_CHECK_EQ(AttrInt(oBody, L"Sel"), 2);
        TF_CHECK_EQ(AttrInt(oBody, L"SelEnd"), 10);                // CR LF counts two here
        oTo.SetWindowText ( _T("old old") );
        RichFormat ( oTo, 0, -1, CFE_BOLD | CFE_ITALIC );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody), nLength);
        TF_CHECK(RichSnapshot(oTo) == RichSnapshot(oFrom));
        TF_CHECK_EQ(RichEffects(oTo, 0, -1), 0ul);                 // the old formatting is gone too
        TF_CHECK(!oTo.CanUndo());
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody), nLength);
        TF_CHECK(RichSnapshot(oTo) == RichSnapshot(oFrom));
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, P3PmsgItem ( L"Rich", P3PmsgData() )), 0);
        TF_CHECK(RichSnapshot(oTo) == _T("|0|0|0"));
    }

    TF_CASE("rich edit pair: text that looks like RTF stays text")
    {
        ControlHost   oHost;
        CRichEditCtrl oTo;
        TF_CHECK(MakeRich(oTo, oHost, 2402));
        const CString strTrick ( _T("{\\rtf1\\ansi {\\b bold}{\\field{\\*\\fldinst HYPERLINK \"http://a.example\"}{\\fldrslt b}}}") );
        P3PmsgItem b ( L"Rich", P3PmsgData() );
        b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((LPCWSTR)strTrick) );
        for ( BOOL bFormatting : { FALSE, TRUE } )
        {
          TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, b, bFormatting), strTrick.GetLength());
          TF_CHECK(RichText(oTo) == strTrick);
        }
    }

    TF_CASE("rich edit pair: formatting travels only when both ends ask for it")
    {
        ControlHost   oHost;
        CRichEditCtrl oFrom, oTo;
        TF_CHECK(MakeRich(oFrom, oHost, 2401) && MakeRich(oTo, oHost, 2402));
        oFrom.SetWindowText ( _T("bold italic caf\u00e9 \U0001F600\r\nbullet\r\ncentre\ttab") );
        RichFormat ( oFrom, 0, 4, CFE_BOLD );
        RichFormat ( oFrom, 5, 11, CFE_ITALIC | CFE_UNDERLINE );
        PARAFORMAT2 pf = { };
        pf.cbSize     = sizeof(pf);
        pf.dwMask     = PFM_NUMBERING | PFM_OFFSET;
        pf.wNumbering = PFN_BULLET;
        pf.dxOffset   = 200;
        int nAt = oFrom.LineIndex ( 1 );
        oFrom.SetSel ( nAt, nAt + 1 );
        oFrom.SetParaFormat ( pf );
        pf.dwMask     = PFM_ALIGNMENT;
        pf.wAlignment = PFA_CENTER;
        nAt = oFrom.LineIndex ( 2 );
        oFrom.SetSel ( nAt, nAt + 1 );
        oFrom.SetParaFormat ( pf );
        P3PmsgItem oBody ( L"Rich", P3PmsgData() );
        const int nLength = RichText(oFrom).GetLength();
        TF_CHECK_EQ(CRichEditCtrl_Serialise(oFrom, oBody, TRUE), nLength);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 2);                // the control's own RTF passes the check
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, TRUE), nLength);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        TF_CHECK(RichSnapshot(oTo) == RichSnapshot(oFrom));
        TF_CHECK_EQ(RichEffects(oTo, 0, 4), (DWORD)CFE_BOLD);
        TF_CHECK_EQ(RichEffects(oTo, 5, 11), (DWORD)( CFE_ITALIC | CFE_UNDERLINE ));
        oTo.SetSel ( oTo.LineIndex ( 1 ), oTo.LineIndex ( 1 ) + 1 );
        oTo.GetParaFormat ( pf );
        TF_CHECK_EQ((int)pf.wNumbering, (int)PFN_BULLET);
        oTo.SetSel ( oTo.LineIndex ( 2 ), oTo.LineIndex ( 2 ) + 1 );
        oTo.GetParaFormat ( pf );
        TF_CHECK_EQ((int)pf.wAlignment, (int)PFA_CENTER);
        // The reader did not ask: the text alone
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody), nLength);
        TF_CHECK(RichText(oTo) == RichText(oFrom));
        TF_CHECK_EQ(RichEffects(oTo, 0, 4), 0ul);

        // A link goes as its text, and takes no other formatting down with it
        oFrom.SetWindowText ( _T("") );
        oFrom.SendMessage ( EM_AUTOURLDETECT, TRUE, 0 );
        oFrom.SetWindowText ( _T("see http://a.example/x now") );
        RichFormat ( oFrom, 0, 3, CFE_BOLD );
        TF_CHECK(RichRtf(oFrom).find("\\field") != std::string::npos);   // there is one to drop
        TF_CHECK(CRichEditCtrl_Serialise(oFrom, oBody, TRUE) > 0);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 2);
        TF_CHECK(CRichEditCtrl_Deserialise(oTo, oBody, TRUE) > 0);
        TF_CHECK(RichText(oTo) == RichText(oFrom));
        TF_CHECK_EQ(RichEffects(oTo, 0, 3), (DWORD)CFE_BOLD);
        TF_CHECK(RichRtf(oTo).find("\\field") == std::string::npos);
    }

    TF_CASE("rich edit pair: RTF with no font and no \\plain does not take on the old text's format (F1)")
    {
        ControlHost   oHost;
        CRichEditCtrl oTo;
        TF_CHECK(MakeRich(oTo, oHost, 2402));
        auto fFormat = [&] ( int nFirst, int nLast )
        {
            CHARRANGE   oWas;
            CHARFORMAT2 cf = { };
            cf.cbSize = sizeof(cf);
            oTo.GetSel ( oWas );
            oTo.SetSel ( nFirst, nLast );
            oTo.GetSelectionCharFormat ( cf );
            oTo.SetSel ( oWas );
            CString str;
            str.Format ( _T("%s/%ld/%06lX/%lX"), cf.szFaceName, cf.yHeight, (ULONG)cf.crTextColor
                       , cf.dwEffects & ( CFE_BOLD | CFE_ITALIC | CFE_UNDERLINE | CFE_AUTOCOLOR ) );
            return str;
        };
        const P3PmsgItem oBody = RichBody ( L"bold not", "{\\rtf1\\ansi {\\b bold} not}" );

        // The corpus case: the same body twice is the same as once
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, TRUE), 8);
        const CString strOnce = fFormat ( 5, 8 );
        TF_CHECK_EQ(RichEffects(oTo, 0, 4), (DWORD)CFE_BOLD);
        TF_CHECK_EQ(RichEffects(oTo, 5, 8), 0ul);
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, TRUE), 8);
        TF_CHECK_EQ(RichEffects(oTo, 5, 8), 0ul);
        TF_CHECK(fFormat ( 5, 8 ) == strOnce);

        // Over text of another face, size and colour, all bold: none of it stays
        oTo.SetWindowText ( _T("old old old") );
        RichFormat ( oTo, 0, -1, CFE_BOLD | CFE_UNDERLINE );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, TRUE), 8);
        TF_CHECK(fFormat ( 5, 8 ) == strOnce);
        TF_CHECK_EQ(RichEffects(oTo, 0, 4), (DWORD)CFE_BOLD);
        // And plain text likewise
        oTo.SetWindowText ( _T("old old old") );
        RichFormat ( oTo, 0, -1, CFE_BOLD | CFE_UNDERLINE );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, FALSE), 8);
        TF_CHECK(fFormat ( 0, 8 ) == strOnce);

        // A paragraph's alignment does not stay either
        oTo.SetWindowText ( _T("centred") );
        PARAFORMAT2 pf = { };
        pf.cbSize     = sizeof(pf);
        pf.dwMask     = PFM_ALIGNMENT;
        pf.wAlignment = PFA_CENTER;
        oTo.SetSel ( 0, -1 );
        oTo.SetParaFormat ( pf );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, TRUE), 8);
        oTo.SetSel ( 6, 6 );
        oTo.GetParaFormat ( pf );
        TF_CHECK_EQ((int)pf.wAlignment, (int)PFA_LEFT);

        // The program's own default is what the body starts from
        CHARFORMAT2 cf = { };
        cf.cbSize    = sizeof(cf);
        cf.dwMask    = CFM_ITALIC;
        cf.dwEffects = CFE_ITALIC;
        TF_CHECK(oTo.SetDefaultCharFormat ( cf ));
        oTo.SetWindowText ( _T("old") );
        RichFormat ( oTo, 0, -1, CFE_BOLD );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, oBody, TRUE), 8);
        TF_CHECK_EQ(RichEffects(oTo, 5, 8), (DWORD)CFE_ITALIC);
        TF_CHECK_EQ(RichEffects(oTo, 0, 4), (DWORD)( CFE_BOLD | CFE_ITALIC ));
    }

    TF_CASE("rich edit pair: hostile and broken formatting is refused, the control untouched")
    {
        ControlHost   oHost;
        CRichEditCtrl oTo;
        TF_CHECK(MakeRich(oTo, oHost, 2402));
        oTo.SetWindowText ( _T("keep this") );
        RichFormat ( oTo, 0, 4, CFE_BOLD );
        oTo.SetSel ( 1, 3 );
        const CString     strKept = RichSnapshot ( oTo );
        const std::string strRtf  = RichRtf ( oTo );
        auto Refused = [&]( const std::string& str )
        {
            return CRichEditCtrl_Deserialise ( oTo, RichBody ( L"x", str ), TRUE ) == -1 &&
                   RichSnapshot ( oTo ) == strKept && RichRtf ( oTo ) == strRtf;
        };
        static const char* const aHostile[] =
        {
          "{\\rtf1 a{\\object\\objemb{\\*\\objclass Package}{\\*\\objdata 0105}}b}"
        , "{\\rtf1 a{\\*\\objdata 0105}b}"
        , "{\\rtf1 a{\\pict\\wmetafile8 0100}b}"
        , "{\\rtf1 {\\field{\\*\\fldinst HYPERLINK \"http://evil.example\"}{\\fldrslt http://bank.example}}}"
        , "{\\rtf1 {\\*\\unknown x}}"
        , "{\\rtf1 {\\* \\generator x}}"
        , "{\\rtf1 \\bin5 abcde}"
        , "{\\rtf1 \\v hidden}"
        , "{\\rtf1 \\trowd\\cellx100 a\\cell\\row}"
        , "{\\rtf1{\\fonttbl{\\f40000\\fnil A;}}a}"
        , "{\\rtf1{\\fonttbl{\\f-1\\fnil A;}}a}"
        , "{\\rtf1 \\cf9999 a}"
        , "{\\rtf1 \\li99999999999999999999 a}"
        , "{\\rtf1 \\fs- a}"
        , "{\\rtf1 \\B a}"
        , "{\\rtf1 \\bold a}"
        , "{\\rtf1 \\'4}"
        , "{\\rtf1 \\'zz}"
        , "{\\rtf1 a"
        , "{\\rtf1 a}}"
        , "{\\rtf1 a}{\\object}"
        , "{\\rtf1 a\\"
        , "{\\rtf1 a\\|b}"
        , "{\\rtf1 caf\xE9}"
        , "{\\rtf1"
        , "{\\rtf2 a}"
        , "{\\rtf12 a}"
        , "{\\urtf1 a}"
        , " {\\rtf1 a}"
        , "not rtf"
        };
        for ( const char *psz : aHostile )
        {
          const bool bRefused = Refused ( psz );
          if ( !bRefused )
            printf ( "    not refused: %s\n", psz );
          TF_CHECK(bRefused);
        }
        TF_CHECK(Refused(std::string ( "{\\rtf1 a\0b}", 11 )));
        TF_CHECK(Refused("{\\rtf1 " + std::string ( 32, '{' ) + std::string ( 32, '}' ) + "}"));
        TF_CHECK(Refused("{\\rtf1 " + std::string ( CRichEditCtrl_MaxRtf, 'a' ) + "}"));
        // The same body is harmless to a reader that takes no formatting
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, RichBody ( L"only text", aHostile[0] )), 9);
        TF_CHECK(RichText(oTo) == _T("only text"));
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, RichBody ( nullptr, "{\\rtf1 a}" )), -1);   // no Text with it
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, RichBody ( nullptr, "{\\rtf1 a}" ), TRUE), -1);
        TF_CHECK(RichText(oTo) == _T("only text"));
        // And the edges that are allowed
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, RichBody ( L"a", "{\\rtf1\\ansi {\\b a}}\r\n" ), TRUE), 1);
        TF_CHECK_EQ(RichEffects(oTo, 0, 1), (DWORD)CFE_BOLD);
    }

    TF_CASE("rich edit pair: rejection (newer @v, bad types, selection) and a password field")
    {
        ControlHost   oHost;
        CRichEditCtrl oTo, oSecret;
        TF_CHECK(MakeRich(oTo, oHost, 2402));
        TF_CHECK(oSecret.Create ( WS_CHILD | ES_PASSWORD, CRect(0, 0, 100, 20), oHost.Parent(), 2403 ) != FALSE);
        oTo.SetWindowText ( _T("keep") );
        oTo.SetSel ( 1, 2 );
        const CString strKept = RichSnapshot ( oTo );
        auto Refused = [&]( LPCWSTR lpszAttr, const P3PmsgData& oValue )
        {
            P3PmsgItem b ( L"Rich", P3PmsgData() );
            b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"abc") );
            b.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            return CRichEditCtrl_Deserialise ( oTo, b ) == -1 && RichSnapshot ( oTo ) == strKept;
        };
        TF_CHECK(Refused(L"v",        P3PmsgData((INT32)2)));
        TF_CHECK(Refused(L"Sel",      P3PmsgData((INT32)4)));
        TF_CHECK(Refused(L"Sel",      P3PmsgData((INT32)-1)));
        TF_CHECK(Refused(L"Sel",      P3PmsgData(L"1")));
        TF_CHECK(Refused(L"SelEnd",   P3PmsgData((INT32)4)));
        TF_CHECK(Refused(L"ReadOnly", P3PmsgData((INT32)2)));
        P3PmsgItem b ( L"Rich", P3PmsgData() );
        b.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((INT32)5) );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oTo, b), -1);
        oSecret.SetWindowText ( _T("secret") );
        P3PmsgItem oOut ( L"Rich", P3PmsgData() );
        TF_CHECK_EQ(CRichEditCtrl_Serialise(oSecret, oOut, TRUE), -1);
        TF_CHECK(!oOut.IsAttributed() && !oOut.IsDescendant());
    }

    TF_CASE("edit and rich edit pairs: texts over 32,767 characters, and each other's bodies")
    {
        ControlHost   oHost;
        CRichEditCtrl oRich, oRich2;
        CEdit         oEdit, oEdit2;
        TF_CHECK(MakeRich(oRich, oHost, 2411) && MakeRich(oRich2, oHost, 2412));
        TF_CHECK(oEdit.Create  ( WS_CHILD | ES_MULTILINE, CRect(0, 0, 200, 100), oHost.Parent(), 2413 ) != FALSE);
        TF_CHECK(oEdit2.Create ( WS_CHILD | ES_MULTILINE, CRect(0, 0, 200, 100), oHost.Parent(), 2414 ) != FALSE);
        oEdit.SetLimitText ( 2000000 );
        oEdit2.SetLimitText ( 2000000 );
        CString strLong;
        for ( int i = 0; strLong.GetLength() < 100000; i++ )
          strLong.AppendFormat ( _T("line %d\r\n"), i );
        // A symbol of two units across the first cut
        strLong = strLong.Left ( 32766 - ( strLong[32765] == _T('\r') ? 1 : 0 ) ) + _T("\U0001F600") + strLong.Mid ( 40000 );
        oEdit.SetWindowText ( strLong );
        oEdit.SetSel ( 50000, 50010 );
        P3PmsgItem oBody ( L"Edit", P3PmsgData() );
        TF_CHECK_EQ(CEdit_Serialise(oEdit, oBody), strLong.GetLength());
        TF_CHECK(CControl_ChildCount(oBody) > 1);
        TF_CHECK_EQ(CEdit_Deserialise(oEdit2, oBody), strLong.GetLength());
        CString str;
        oEdit2.GetWindowText ( str );
        TF_CHECK(str == strLong);
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oRich, oBody), strLong.GetLength());
        TF_CHECK(RichText(oRich) == strLong);
        P3PmsgItem oRichBody ( L"Rich", P3PmsgData() );
        TF_CHECK_EQ(CRichEditCtrl_Serialise(oRich, oRichBody, TRUE), strLong.GetLength());
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oRich2, oRichBody, TRUE), strLong.GetLength());
        TF_CHECK(RichSnapshot(oRich2) == RichSnapshot(oRich));
        TF_CHECK_EQ(CEdit_Deserialise(oEdit2, oRichBody), strLong.GetLength());
        int nFirst = 0, nLast = 0;
        oEdit2.GetSel ( nFirst, nLast );
        TF_CHECK(nFirst == 50000 && nLast == 50010);               // through the rich edit and back
        // One past the limit, both ways
        // NOTES: In lines: Windows takes minutes to lay out a million
        //        characters of one line in a plain edit control
        CString strMost;
        while ( strMost.GetLength() < CRichEditCtrl_MaxChars )
          strMost += CString ( _T('m'), 62 ) + _T("\r\n");
        strMost = strMost.Left ( CRichEditCtrl_MaxChars - 1 ) + _T("m");
        oEdit.SetWindowText ( strMost );
        TF_CHECK_EQ(CEdit_Serialise(oEdit, oBody), CRichEditCtrl_MaxChars);
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oRich, oBody), CRichEditCtrl_MaxChars);
        oBody.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"m") );
        TF_CHECK_EQ(CRichEditCtrl_Deserialise(oRich, oBody), -1);
        TF_CHECK_EQ(CEdit_Deserialise(oEdit2, oBody), -1);
        oRich.SetSel ( -1, -1 );
        oRich.SendMessage ( EM_REPLACESEL, FALSE, (LPARAM)_T("m") );
        TF_CHECK_EQ(CRichEditCtrl_Serialise(oRich, oRichBody), -1);
        oEdit.SetWindowText ( strMost + _T("m") );
        TF_CHECK_EQ(CEdit_Serialise(oEdit, oRichBody), -1);
    }
}

// ---------------------------------------------------------------------------
// CComboBoxEx_Serialise / CComboBoxEx_Deserialise
// ---------------------------------------------------------------------------

static std::vector<CString> ComboExSnapshot ( CComboBoxEx& o )
{
    std::vector<CString> vLines;
    std::vector<TCHAR>   vText ( 4096 );
    CString str;
    for ( int i = 0; i < o.GetCount(); i++ )
    {
      COMBOBOXEXITEM it = { };
      it.mask       = CBEIF_TEXT | CBEIF_LPARAM | CBEIF_IMAGE | CBEIF_SELECTEDIMAGE | CBEIF_OVERLAY | CBEIF_INDENT;
      it.iItem      = i;
      it.pszText    = vText.data ( );
      it.cchTextMax = (int)vText.size ( );
      o.GetItem ( &it );
      str.Format ( _T("|%llu|%d|%d|%d|%d"), (unsigned long long)(DWORD_PTR)it.lParam
                 , it.iImage, it.iSelectedImage, it.iOverlay, it.iIndent );
      vLines.push_back ( it.pszText + str );
    }
    str.Format ( _T("current %d"), o.GetCurSel() );
    vLines.push_back ( str );
    return vLines;
}
static bool MakeComboEx ( CComboBoxEx& o, ControlHost& oHost, UINT nID )
{ return o.Create ( WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(0, 0, 200, 200), oHost.Parent(), nID ) != FALSE; }
static void AddComboEx ( CComboBoxEx& o, LPCTSTR lpszText, DWORD_PTR dwData, int nImage, int nSelected, int nOverlay, int nIndent )
{
    COMBOBOXEXITEM it = { };
    it.mask           = CBEIF_TEXT | CBEIF_LPARAM | CBEIF_IMAGE | CBEIF_SELECTEDIMAGE | CBEIF_OVERLAY | CBEIF_INDENT;
    it.iItem          = -1;
    it.pszText        = const_cast<LPTSTR>( lpszText );
    it.lParam         = (LPARAM)dwData;
    it.iImage         = nImage;
    it.iSelectedImage = nSelected;
    it.iOverlay       = nOverlay;
    it.iIndent        = nIndent;
    o.InsertItem ( &it );
}

static void ComboExPair_Cases()
{
    TF_CASE("image combo pair: round trip, idempotence, replace and input untouched")
    {
        ControlHost oHost;
        CComboBoxEx oFrom, oTo;
        CImageList  oImages;
        TF_CHECK(oImages.Create ( 16, 16, ILC_COLOR24, 5, 1 ) != FALSE);
        oImages.SetImageCount ( 5 );
        TF_CHECK(MakeComboEx(oFrom, oHost, 2501) && MakeComboEx(oTo, oHost, 2502));
        oFrom.SetImageList ( &oImages );
        oTo.SetImageList ( &oImages );
        const CString strLong ( _T('y'), 700 );
        AddComboEx ( oFrom, _T("root"), 10, 0, 1, 0, 0 );
        AddComboEx ( oFrom, _T("child"), 0x7FFFFFFF, 4, 4, 2, 3 );
        AddComboEx ( oFrom, _T(""), 0, -1, -1, 0, 0 );
        AddComboEx ( oFrom, strLong, 13, 2, 2, 0, 1 );
        oFrom.SetCurSel ( 1 );
        for ( int i = 0; i < 6; i++ )
          AddComboEx ( oTo, _T("old"), i, 3, 3, 1, 5 );
        oTo.SetCurSel ( 5 );
        P3PmsgItem oBody ( L"Combo", P3PmsgData() );
        TF_CHECK_EQ(CComboBoxEx_Serialise(oFrom, oBody), 4);
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CComboBoxEx_Deserialise(oTo, oBody), 4);
        const std::vector<CString> vTo = ComboExSnapshot ( oTo );
        TF_CHECK(vTo == ComboExSnapshot(oFrom));
        TF_CHECK(vTo.size() == 5 && vTo[1] == _T("child|2147483647|4|4|2|3") && vTo[4] == _T("current 1"));
        TF_CHECK(vTo.size() == 5 && vTo[3] == strLong + _T("|13|2|2|0|1"));
        TF_CHECK_EQ(CComboBoxEx_Deserialise(oTo, oBody), 4);
        TF_CHECK(ComboExSnapshot(oTo) == vTo);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        TF_CHECK_EQ(CComboBoxEx_Deserialise(oTo, P3PmsgItem ( L"Combo", P3PmsgData() )), 0);
        TF_CHECK_EQ(oTo.GetCount(), 0);

        // Each reads the other's body
        CComboBox oPlain;
        TF_CHECK(MakeCombo(oPlain, oHost, 2503));
        TF_CHECK_EQ(CComboBox_Deserialise(oPlain, oBody), 4);
        TF_CHECK_EQ(oPlain.GetCurSel(), 1);
        TF_CHECK(CComboBox_Serialise(oPlain, oBody) == 4 && CComboBoxEx_Deserialise(oTo, oBody) == 4);
        TF_CHECK(ComboExSnapshot(oTo)[1] == _T("child|2147483647|-1|-1|0|0"));
    }

    TF_CASE("image combo pair: rejection (image past the list, overlay, indent, types, selection)")
    {
        ControlHost oHost;
        CComboBoxEx oTo;
        CImageList  oImages;
        TF_CHECK(oImages.Create ( 16, 16, ILC_COLOR24, 5, 1 ) != FALSE);
        oImages.SetImageCount ( 5 );
        TF_CHECK(MakeComboEx(oTo, oHost, 2502));
        oTo.SetImageList ( &oImages );
        AddComboEx ( oTo, _T("keep"), 1, 3, 3, 1, 5 );
        oTo.SetCurSel ( 0 );
        const std::vector<CString> vKept = ComboExSnapshot ( oTo );
        auto Body = []( LPCWSTR lpszAttr, const P3PmsgData& oValue, bool bOnEntry )
        {
            P3PmsgItem b ( L"Combo", P3PmsgData() ), e ( L"two", P3PmsgData((INT32)2) );
            if ( bOnEntry )
              e.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            b.r_Desc() += P3PmsgItem ( L"one", P3PmsgData((INT32)1) );
            b.r_Desc() += e;
            if ( !bOnEntry )
              b.r_Attr().DeclareItem ( lpszAttr, oValue, true );
            return b;
        };
        auto Refused = [&]( const P3PmsgItem& b )
        { return CComboBoxEx_Deserialise ( oTo, b ) == -1 && ComboExSnapshot ( oTo ) == vKept; };
        TF_CHECK(Refused(Body(L"v",      P3PmsgData((INT32)2),   false)));
        TF_CHECK(Refused(Body(L"CurSel", P3PmsgData((INT32)2),   false)));
        TF_CHECK(Refused(Body(L"CurSel", P3PmsgData((INT32)-2),  false)));
        TF_CHECK(Refused(Body(L"img",    P3PmsgData((INT32)5),   true)));
        TF_CHECK(Refused(Body(L"img",    P3PmsgData((INT32)-2),  true)));
        TF_CHECK(Refused(Body(L"img",    P3PmsgData(L"1"),       true)));
        TF_CHECK(Refused(Body(L"simg",   P3PmsgData((INT32)5),   true)));
        TF_CHECK(Refused(Body(L"ovl",    P3PmsgData((INT32)16),  true)));
        TF_CHECK(Refused(Body(L"ind",    P3PmsgData((INT32)256), true)));
        TF_CHECK(Refused(Body(L"ind",    P3PmsgData((INT32)-1),  true)));
        TF_CHECK_EQ(CComboBoxEx_Deserialise(oTo, Body(L"img", P3PmsgData((INT32)4), true)), 2);
        TF_CHECK(ComboExSnapshot(oTo)[1] == _T("two|2|4|4|0|0"));  // simg follows img
    }
}

// ---------------------------------------------------------------------------
// CHotKeyCtrl, CIPAddressCtrl, and CNetAddressCtrl through the edit pair
// ---------------------------------------------------------------------------

static void EntryPair_Cases()
{
    TF_CASE("hot key pair: round trip, replace, rejection and input untouched")
    {
        ControlHost oHost;
        CHotKeyCtrl oFrom, oTo;
        TF_CHECK(oFrom.Create ( WS_CHILD, CRect(0, 0, 100, 20), oHost.Parent(), 2601 ) != FALSE);
        TF_CHECK(oTo.Create   ( WS_CHILD, CRect(0, 0, 100, 20), oHost.Parent(), 2602 ) != FALSE);
        auto Key = []( CHotKeyCtrl& o ) { return (int)o.SendMessage ( HKM_GETHOTKEY ); };
        P3PmsgItem oBody ( L"Key", P3PmsgData() );
        // Ctrl+Shift+A, Alt+Insert, F5, none
        for ( int w : { 0x0341, 0x0C2D, 0x0074, 0x0000 } )
        {
          oFrom.SendMessage ( HKM_SETHOTKEY, w );
          TF_CHECK(CHotKeyCtrl_Serialise(oFrom, oBody));
          const std::string strBefore = BodyImage ( oBody );
          TF_CHECK(CHotKeyCtrl_Deserialise(oTo, oBody) && CHotKeyCtrl_Deserialise(oTo, oBody));
          TF_CHECK_EQ(Key(oTo), w);
          TF_CHECK_EQ(BodyImage(oBody), strBefore);
        }
        oTo.SendMessage ( HKM_SETHOTKEY, 0x0241 );
        auto Refused = [&]( LPCWSTR lpszName, const P3PmsgData& oValue )
        {
            P3PmsgItem b ( L"Key", P3PmsgData() );
            SetAttrInt ( b, L"Key", 'B' );
            b.r_Attr().DeclareItem ( lpszName, oValue, true );
            return !CHotKeyCtrl_Deserialise ( oTo, b ) && Key ( oTo ) == 0x0241;
        };
        TF_CHECK(Refused(L"v",    P3PmsgData((INT32)2)));
        TF_CHECK(Refused(L"Key",  P3PmsgData((INT32)256)));
        TF_CHECK(Refused(L"Key",  P3PmsgData((INT32)-1)));
        TF_CHECK(Refused(L"Key",  P3PmsgData(L"B")));
        TF_CHECK(Refused(L"Mods", P3PmsgData((INT32)16)));
        TF_CHECK(CHotKeyCtrl_Deserialise(oTo, P3PmsgItem ( L"Key", P3PmsgData() )));
        TF_CHECK_EQ(Key(oTo), 0);
    }

    TF_CASE("IP address pair: round trip, blank, half typed, rejection and input untouched")
    {
        ControlHost    oHost;
        CIPAddressCtrl oFrom, oTo;
        TF_CHECK(oFrom.Create ( WS_CHILD, CRect(0, 0, 150, 24), oHost.Parent(), 2611 ) != FALSE);
        TF_CHECK(oTo.Create   ( WS_CHILD, CRect(0, 0, 150, 24), oHost.Parent(), 2612 ) != FALSE);
        P3PmsgItem oBody ( L"Address", P3PmsgData() );
        for ( DWORD dw : { 0xC0A80132ul, 0x00000000ul, 0xFFFFFFFFul, 0x0A000102ul } )
        {
          oFrom.SetAddress ( dw );
          TF_CHECK(CIPAddressCtrl_Serialise(oFrom, oBody));
          const std::string strBefore = BodyImage ( oBody );
          TF_CHECK(CIPAddressCtrl_Deserialise(oTo, oBody) && CIPAddressCtrl_Deserialise(oTo, oBody));
          DWORD dwTo = 1;
          TF_CHECK_EQ((int)oTo.GetAddress ( dwTo ), 4);
          TF_CHECK_EQ(dwTo, dw);
          TF_CHECK_EQ(BodyImage(oBody), strBefore);
        }
        // Blank is not 0.0.0.0
        oFrom.ClearAddress ( );
        TF_CHECK(CIPAddressCtrl_Serialise(oFrom, oBody) && CIPAddressCtrl_Deserialise(oTo, oBody));
        TF_CHECK(oTo.IsBlank());
        // One field typed: not an address yet
        ::SendMessage ( ::GetWindow ( oFrom.m_hWnd, GW_CHILD ), WM_CHAR, '7', 0 );
        P3PmsgItem oHalf ( L"Address", P3PmsgData() );
        TF_CHECK(!CIPAddressCtrl_Serialise(oFrom, oHalf));
        TF_CHECK(!oHalf.IsAttributed());

        oTo.SetAddress ( 0x0A0B0C0D );
        auto Refused = [&]( const P3PmsgData& oValue )
        {
            P3PmsgItem b ( L"Address", P3PmsgData() );
            b.r_Attr().DeclareItem ( L"Address", oValue, true );
            DWORD dw = 0;
            return !CIPAddressCtrl_Deserialise ( oTo, b ) && oTo.GetAddress ( dw ) == 4 && dw == 0x0A0B0C0D;
        };
        for ( LPCWSTR lpsz : { L"1.2.3", L"1.2.3.4.5", L"1.2.3.256", L"1.2.3.", L".1.2.3", L"1..2.3", L"01.2.3.4", L"1.2.3.4 "
                             , L"1.2.3.x", L"1,2,3,4", L"1.2.3.0004", L"host", L"1.2.3.-4", L"111.222.111.2222", L"." } )
          TF_CHECK(Refused(P3PmsgData(lpsz)));
        TF_CHECK(Refused(P3PmsgData((INT32)5)));
        oTo.SetFieldRange ( 0, 10, 20 );
        TF_CHECK(Refused(P3PmsgData(L"192.168.1.1")));             // the program's own range
        // The same over a half typed address, which is put back as it was
        oTo.ClearAddress ( );
        ::SetWindowText ( ::GetWindow ( oTo.m_hWnd, GW_CHILD ), _T("7") );
        CString strHalf, strAfter;
        oTo.GetWindowText ( strHalf );
        P3PmsgItem oOutside ( L"Address", P3PmsgData() );
        oOutside.r_Attr().DeclareItem ( L"Address", P3PmsgData(L"192.168.1.1"), true );
        TF_CHECK(!CIPAddressCtrl_Deserialise(oTo, oOutside));
        oTo.GetWindowText ( strAfter );
        TF_CHECK(strAfter == strHalf && !oTo.IsBlank());
        TF_CHECK(CIPAddressCtrl_Deserialise(oTo, P3PmsgItem ( L"Address", P3PmsgData() )));
        TF_CHECK(oTo.IsBlank());
    }

    TF_CASE("network address: the edit pair serves it")
    {
        ControlHost     oHost;
        CNetAddressCtrl oFrom, oTo;
        TF_CHECK(oFrom.Create ( WS_CHILD, CRect(0, 0, 150, 24), oHost.Parent(), 2621 ) != FALSE);
        TF_CHECK(oTo.Create   ( WS_CHILD, CRect(0, 0, 150, 24), oHost.Parent(), 2622 ) != FALSE);
        oFrom.SetWindowText ( _T("fe80::1") );
        P3PmsgItem oBody ( L"Edit", P3PmsgData() );
        TF_CHECK_EQ(CEdit_Serialise(oFrom, oBody), 7);
        TF_CHECK_EQ(CEdit_Deserialise(oTo, oBody), 7);
        CString str;
        oTo.GetWindowText ( str );
        TF_CHECK(str == _T("fe80::1"));
    }
}

// ---------------------------------------------------------------------------
// Layouts: CHeaderCtrl, CStatusBarCtrl, CToolBarCtrl, CReBarCtrl
// ---------------------------------------------------------------------------

// Every column as "width/position/arrow"
static std::vector<CString> HeaderSnapshot ( CHeaderCtrl& o )
{
    const int nCount = o.GetItemCount ( );
    std::vector<int> vOrder ( nCount + 1, -1 );
    if ( nCount > 0 )
      o.GetOrderArray ( vOrder.data(), nCount );
    std::vector<CString> v;
    for ( int i = 0; i < nCount; i++ )
    {
      HDITEM oItem = { };
      oItem.mask   = HDI_WIDTH | HDI_FORMAT;
      o.GetItem ( i, &oItem );
      int nAt = 0;
      while ( nAt < nCount && vOrder[nAt] != i )
        ++nAt;
      CString str;
      str.Format ( _T("%d/%d/%s"), oItem.cxy, nAt, (oItem.fmt & HDF_SORTUP)   ? _T("up") :
                                                   (oItem.fmt & HDF_SORTDOWN) ? _T("down") : _T("-") );
      v.push_back ( str );
    }
    return v;
}

static bool MakeHeader ( CHeaderCtrl& o, CWnd *pParent, UINT nID, std::initializer_list<int> vWidths )
{
    if ( !o.Create ( WS_CHILD | HDS_HORZ, CRect(0, 0, 400, 24), pParent, nID ) )
      return false;
    int i = 0;
    for ( int nWidth : vWidths )
    {
      HDITEM oItem  = { };
      oItem.mask    = HDI_TEXT | HDI_WIDTH | HDI_FORMAT;
      oItem.pszText = const_cast<LPTSTR>( _T("Col") );
      oItem.cxy     = nWidth;
      oItem.fmt     = HDF_STRING | HDF_RIGHT;
      if ( o.InsertItem ( i, &oItem ) != i )
        return false;
      ++i;
    }
    return true;
}

static void SetArrow ( CHeaderCtrl& o, int nColumn, int nArrow )
{
    HDITEM oItem = { };
    oItem.mask   = HDI_FORMAT;
    o.GetItem ( nColumn, &oItem );
    oItem.fmt   |= nArrow;
    o.SetItem ( nColumn, &oItem );
}

static P3PmsgItem HeaderBody ( std::vector<int> vInts )
{
    return P3PmsgItem ( L"Header", P3PmsgData((void*)vInts.data(), vInts.size()*sizeof(int)) );
}
static void SetAttrInts ( P3PmsgItem& oItem, LPCWSTR lpszName, std::vector<int> vInts )
{
    oItem.r_Attr().DeclareItem ( lpszName, P3PmsgData((void*)vInts.data(), vInts.size()*sizeof(int)), true );
}

// Refuses a change to one column, as a program with a fixed column does
class HeaderParent : public CWnd
{
public:
    int m_nFixed = -1;
    bool Make ( )
    {
        return CreateEx ( 0, AfxRegisterWndClass(0), _T("HeaderParent"), WS_POPUP
                        , CRect(0, 0, 400, 300), nullptr, 0 ) != FALSE;
    }
   ~HeaderParent ( ) { if ( GetSafeHwnd() ) DestroyWindow ( ); }
protected:
    BOOL OnNotify ( WPARAM wParam, LPARAM lParam, LRESULT *pResult ) override
    {
        const NMHDR *pHdr = (const NMHDR*)lParam;
        if ( ( pHdr->code == HDN_ITEMCHANGINGW || pHdr->code == HDN_ITEMCHANGINGA ) &&
             ((const NMHEADER*)lParam)->iItem == m_nFixed )
        {
          *pResult = TRUE;
          return TRUE;
        }
        return CWnd::OnNotify ( wParam, lParam, pResult );
    }
};

static void HeaderLayout_Cases()
{
    TF_CASE("CHeaderCtrl pair: round trip, idempotence, replace, input untouched")
    {
        ControlHost oHost;
        CHeaderCtrl oFrom, oTo;
        TF_CHECK(MakeHeader(oFrom, oHost.Parent(), 1901, { 110, 70, 35 }) &&
                 MakeHeader(oTo,   oHost.Parent(), 1902, { 20, 20, 20 }));
        int aOrder[3] = { 2, 0, 1 };
        TF_CHECK(oFrom.SetOrderArray ( 3, aOrder ));
        SetArrow ( oFrom, 1, HDF_SORTDOWN );
        SetArrow ( oTo,   0, HDF_SORTUP );                     // must go
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        TF_CHECK(CHeaderCtrl_Serialise(oFrom, oBody));
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
        TF_CHECK(HeaderSnapshot(oTo) == (std::vector<CString>{ _T("110/1/-"), _T("70/2/down"), _T("35/0/-") }));
        TF_CHECK(HeaderSnapshot(oTo) == HeaderSnapshot(oFrom));
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
        TF_CHECK(HeaderSnapshot(oTo) == HeaderSnapshot(oFrom));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        // What the layout does not carry stays
        HDITEM oItem = { };
        oItem.mask   = HDI_FORMAT;
        oTo.GetItem ( 1, &oItem );
        TF_CHECK((oItem.fmt & HDF_JUSTIFYMASK) == HDF_RIGHT);
        CString strText;
        TF_CHECK(CHeaderCtrl_GetItemText ( &oTo, 1, strText ) && strText == _T("Col"));
        // Saved again over the same item, and from a header with no columns
        TF_CHECK(CHeaderCtrl_Serialise(oFrom, oBody));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        CHeaderCtrl oNone;
        TF_CHECK(MakeHeader(oNone, oHost.Parent(), 1903, { }));
        TF_CHECK(CHeaderCtrl_Serialise(oNone, oBody));
        TF_CHECK(oBody.r_Attr().SelectObject(L"Order").IsVoid() && oBody.r_Attr().SelectObject(L"Sort").IsVoid());
        TF_CHECK(CHeaderCtrl_Deserialise(oNone, oBody));
    }

    TF_CASE("CHeaderCtrl pair: an older body, and another number of columns")
    {
        ControlHost oHost;
        CHeaderCtrl oTo;
        TF_CHECK(MakeHeader(oTo, oHost.Parent(), 1902, { 20, 21, 22 }));
        int aOrder[3] = { 1, 2, 0 };
        oTo.SetOrderArray ( 3, aOrder );
        SetArrow ( oTo, 2, HDF_SORTUP );
        // Widths alone, as written before 4.0.0.0: order and arrows stay
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, HeaderBody({ 3, 50, 60, 70 })));
        TF_CHECK(HeaderSnapshot(oTo) == (std::vector<CString>{ _T("50/2/-"), _T("60/0/-"), _T("70/1/up") }));
        // Two columns, then four: widths of the shared ones, and no more
        P3PmsgItem oTwo = HeaderBody ( { 2, 31, 32 } );
        SetAttrInts ( oTwo, L"Order", { 1, 0 } );
        SetAttrInts ( oTwo, L"Sort",  { 1, 0 } );
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, oTwo));
        TF_CHECK(HeaderSnapshot(oTo) == (std::vector<CString>{ _T("31/2/-"), _T("32/0/-"), _T("70/1/up") }));
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, HeaderBody({ 4, 41, 42, 43, 44 })));
        TF_CHECK(HeaderSnapshot(oTo) == (std::vector<CString>{ _T("41/2/-"), _T("42/0/-"), _T("43/1/up") }));
    }

    TF_CASE("CHeaderCtrl pair: rejection, and a parent that refuses")
    {
        HeaderParent oParent;
        CHeaderCtrl  oTo;
        TF_CHECK(oParent.Make() && MakeHeader(oTo, &oParent, 1902, { 20, 21, 22 }));
        const std::vector<CString> vKept = HeaderSnapshot ( oTo );
        auto Refused = [&]( const P3PmsgItem& oBody )
        {
            TF_CHECK(!CHeaderCtrl_Deserialise(oTo, oBody));
            TF_CHECK(HeaderSnapshot(oTo) == vKept);
        };
        Refused ( HeaderBody ( { 3, 50, 60 } ) );
        Refused ( HeaderBody ( { -1, 50 } ) );
        Refused ( HeaderBody ( { 2, 50, 32768 } ) );
        Refused ( P3PmsgItem ( L"Header", P3PmsgData() ) );
        const std::vector<std::vector<int>> vOrders { { 0, 1 }, { 0, 1, 2, 2 }, { 0, 1, 1 }, { 0, 1, 3 }, { 0, 1, -1 } };
        for ( const std::vector<int>& vOrder : vOrders )
        {
          P3PmsgItem oBody = HeaderBody ( { 3, 50, 60, 70 } );
          SetAttrInts ( oBody, L"Order", vOrder );
          Refused ( oBody );
        }
        const std::vector<std::vector<int>> vSorts { { 0, 1 }, { 0, 0, 2 }, { -2, 0, 0 } };
        for ( const std::vector<int>& vSort : vSorts )
        {
          P3PmsgItem oBody = HeaderBody ( { 3, 50, 60, 70 } );
          SetAttrInts ( oBody, L"Sort", vSort );
          Refused ( oBody );
        }
        { P3PmsgItem oBody = HeaderBody ( { 3, 50, 60, 70 } );     // not a blob
          SetAttrInt ( oBody, L"Order", 0 );
          Refused ( oBody ); }
        { P3PmsgItem oBody = HeaderBody ( { 3, 50, 60, 70 } );     // newer layout
          SetAttrInt ( oBody, L"v", 2 );
          Refused ( oBody ); }
        // The last column is refused after the others were set: put back
        P3PmsgItem oBody = HeaderBody ( { 3, 50, 60, 70 } );
        oParent.m_nFixed = 2;
        Refused ( oBody );
        oParent.m_nFixed = -1;
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));             // and it was the parent
    }

    TF_CASE("header pair: a list's order and arrows")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(MakeList(oFrom, oHost, 1301) && MakeList(oTo, oHost, 1302));
        ThreeColumns ( oFrom, 110, 70, 35 );
        ThreeColumns ( oTo,    20, 20, 20 );
        oTo.InsertItem ( 0, _T("row") );
        int aOrder[3] = { 2, 0, 1 };
        oFrom.SetColumnOrderArray ( 3, aOrder );
        SetArrow ( *oFrom.GetHeaderCtrl(), 0, HDF_SORTUP );
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        TF_CHECK(CListCtrl_SerialiseHeader(oFrom, oBody));
        TF_CHECK(CListCtrl_DeserialiseHeader(oTo, oBody));
        TF_CHECK(HeaderSnapshot(*oTo.GetHeaderCtrl()) == HeaderSnapshot(*oFrom.GetHeaderCtrl()));
        // The list itself knows, not only its header
        int aNow[3] = { 0 };
        TF_CHECK(oTo.GetColumnOrderArray ( aNow, 3 ) && aNow[0] == 2 && aNow[1] == 0 && aNow[2] == 1);
        TF_CHECK(Widths(oTo) == Widths(oFrom));
        CRect oCell;
        TF_CHECK(oTo.GetSubItemRect ( 0, 1, LVIR_BOUNDS, oCell ));
        TF_CHECK_EQ(oCell.left,    145);
        TF_CHECK_EQ(oCell.Width(),  70);
    }
}

// Every part as "text|edge|style"
static std::vector<CString> StatusSnapshot ( CStatusBarCtrl& o )
{
    int aEdges[256] = { 0 };
    const int nCount = o.GetParts ( 256, aEdges );
    std::vector<CString> v;
    for ( int i = 0; i < nCount; i++ )
    {
      int nStyle = 0;
      CString strText = o.GetText ( i, &nStyle );
      CString str;
      str.Format ( _T("|%d|%d"), aEdges[i], nStyle );
      v.push_back ( strText + str );
    }
    return v;
}

static bool MakeStatus ( CStatusBarCtrl& o, ControlHost& oHost, UINT nID )
{
    return o.Create ( WS_CHILD | CCS_BOTTOM, CRect(0, 0, 400, 20), oHost.Parent(), nID ) != FALSE;
}

static void FillStatus ( CStatusBarCtrl& o )
{
    int aEdges[3] = { 120, 200, -1 };
    o.SetParts ( 3, aEdges );
    o.SetText ( _T("Ready"),   0, 0 );
    o.SetText ( _T("Line 12"), 1, SBT_POPOUT );
    o.SetText ( _T(""),        2, SBT_NOBORDERS );
}

static void AddPart ( P3PmsgItem& oBody, LPCWSTR lpszText, const P3PmsgData& oEdge, int nStyle = 0 )
{
    P3PmsgItem oItem ( lpszText, oEdge );
    if ( nStyle )
      SetAttrInt ( oItem, L"style", nStyle );
    oBody.r_Desc() += oItem;
}

static void StatusLayout_Cases()
{
    TF_CASE("CStatusBarCtrl pair: round trip, idempotence, replace, input untouched")
    {
        ControlHost    oHost;
        CStatusBarCtrl oFrom, oTo;
        TF_CHECK(MakeStatus(oFrom, oHost, 1911) && MakeStatus(oTo, oHost, 1912));
        FillStatus ( oFrom );
        int aFive[5] = { 10, 20, 30, 40, 50 };
        oTo.SetParts ( 5, aFive );
        for ( int i = 0; i < 5; i++ )
          oTo.SetText ( _T("old"), i, 0 );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CStatusBarCtrl_Serialise(oFrom, oBody), 3);
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(StatusSnapshot(oTo) == StatusSnapshot(oFrom));
        TF_CHECK_EQ(StatusSnapshot(oTo).size(), (size_t)3);
        TF_CHECK(oTo.GetText ( 1 ) == _T("Line 12"));
        TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(StatusSnapshot(oTo) == StatusSnapshot(oFrom));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        TF_CHECK_EQ(CStatusBarCtrl_Serialise(oTo, oBody), 3);        // replaces, does not add
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
    }

    TF_CASE("CStatusBarCtrl pair: long text, icon kept, simple mode")
    {
        ControlHost    oHost;
        CStatusBarCtrl oFrom, oTo;
        TF_CHECK(MakeStatus(oFrom, oHost, 1911) && MakeStatus(oTo, oHost, 1912));
        FillStatus ( oFrom );
        FillStatus ( oTo );
        const CString strLong ( _T('x'), 1000 );
        oFrom.SetText ( strLong, 0, 0 );
        TF_CHECK_EQ(oFrom.GetTextLength(0), 1000);                   // the bar holds it
        HICON hIcon = ::LoadIcon ( nullptr, IDI_WARNING );
        oTo.SetIcon ( 1, hIcon );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CStatusBarCtrl_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(oTo.GetText ( 0 ) == strLong);
        TF_CHECK(oTo.GetIcon ( 1 ) == hIcon);
        // In simple mode the parts are still what is saved
        const std::vector<CString> vParts = StatusSnapshot ( oFrom );
        oFrom.SetSimple ( TRUE );
        oFrom.SetText ( _T("menu help"), 255, 0 );
        P3PmsgItem oSimple ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CStatusBarCtrl_Serialise(oFrom, oSimple), 3);
        TF_CHECK_EQ(BodyImage(oSimple), BodyImage(oBody));
        TF_CHECK(oFrom.IsSimple ( ) && oFrom.GetText ( 0 ) == _T("menu help"));
        FillStatus ( oTo );
        oTo.SetSimple ( TRUE );
        oTo.SetText ( _T("menu help"), 255, 0 );
        TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oSimple), 3);
        TF_CHECK(oTo.IsSimple ( ) && oTo.GetText ( 0 ) == _T("menu help"));
        oTo.SetSimple ( FALSE );
        TF_CHECK(StatusSnapshot(oTo) == vParts);
    }

    TF_CASE("CStatusBarCtrl pair: rejection")
    {
        ControlHost    oHost;
        CStatusBarCtrl oTo;
        TF_CHECK(MakeStatus(oTo, oHost, 1912));
        FillStatus ( oTo );
        const std::vector<CString> vKept = StatusSnapshot ( oTo );
        auto Refused = [&]( const P3PmsgItem& oBody )
        {
            TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oBody), -1);
            TF_CHECK(StatusSnapshot(oTo) == vKept);
        };
        Refused ( P3PmsgItem ( L"Bar", P3PmsgData() ) );             // no parts
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData((INT32)100) ); AddPart ( b, L"b", P3PmsgData((INT32)99) );
          Refused ( b ); }                                           // runs backwards
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData((INT32)-1) ); AddPart ( b, L"b", P3PmsgData((INT32)99) );
          Refused ( b ); }                                           // -1 not last
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData((INT32)32768) ); Refused ( b ); }
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData(L"100") ); Refused ( b ); }
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData((INT32)-1), SBT_OWNERDRAW ); Refused ( b ); }
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData((INT32)-1), SBT_NOBORDERS | SBT_POPOUT ); Refused ( b ); }
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          AddPart ( b, L"a", P3PmsgData((INT32)-1) ); SetAttrInt ( b, L"v", 2 ); Refused ( b ); }
        { P3PmsgItem b ( L"Bar", P3PmsgData() );
          for ( int i = 0; i < 256; i++ )
            AddPart ( b, L"a", P3PmsgData((INT32)i) );
          Refused ( b ); }
        { P3PmsgItem b ( L"Bar", P3PmsgData() );                     // as many as allowed
          for ( int i = 0; i < 255; i++ )
            AddPart ( b, L"a", P3PmsgData((INT32)i) );
          TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, b), 255); }
        // An owner-drawn part holds the program's own data: refused both ways
        FillStatus ( oTo );
        ::SendMessage ( oTo.m_hWnd, SB_SETTEXT, 1 | SBT_OWNERDRAW, (LPARAM)0x1234 );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CStatusBarCtrl_Serialise(oTo, oBody), -1);
        AddPart ( oBody, L"a", P3PmsgData((INT32)-1) );
        TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oBody), -1);
        TF_CHECK_EQ(oTo.GetParts ( 0, nullptr ), 3);
    }
}

// Every button as "id:state", a separator as "|id:width:state"; with bAll its
// picture and data too
static std::vector<CString> ToolSnapshot ( CToolBarCtrl& o, bool bAll = false )
{
    std::vector<CString> v;
    for ( int i = 0; i < o.GetButtonCount(); i++ )
    {
      TBBUTTON b = { };
      o.GetButton ( i, &b );
      CString str, strMore;
      if ( b.fsStyle & BTNS_SEP )
        str.Format ( _T("|%d:%d:%d"), b.idCommand, b.iBitmap, b.fsState );
      else
        str.Format ( _T("%d:%d"), b.idCommand, b.fsState );
      if ( bAll )
        strMore.Format ( _T("/%d/%d/%d"), b.iBitmap, (int)b.dwData, (int)b.iString );
      v.push_back ( str + strMore );
    }
    return v;
}

static TBBUTTON ToolButton ( int nID, int nImage, DWORD_PTR dwData, BYTE fsStyle = BTNS_BUTTON, BYTE fsState = TBSTATE_ENABLED )
{
    TBBUTTON b  = { };
    b.idCommand = nID;
    b.iBitmap   = nImage;
    b.fsState   = fsState;
    b.fsStyle   = fsStyle;
    b.dwData    = dwData;
    b.iString   = -1;
    return b;
}

// 11, 12, separator, 13 (check), combo place 50, 14
static bool MakeTools ( CToolBarCtrl& o, ControlHost& oHost, UINT nID )
{
    if ( !o.Create ( WS_CHILD | CCS_NORESIZE | CCS_NOPARENTALIGN, CRect(0, 0, 400, 30), oHost.Parent(), nID ) )
      return false;
    o.SetButtonStructSize ( sizeof(TBBUTTON) );
    TBBUTTON a[6] = { ToolButton ( 11, 0, 111 ), ToolButton ( 12, 1, 112 ), ToolButton ( 0, 8, 0, BTNS_SEP )
                    , ToolButton ( 13, 2, 113, BTNS_CHECK ), ToolButton ( 50, 90, 150, BTNS_SEP )
                    , ToolButton ( 14, 3, 114 ) };
    return o.AddButtons ( 6, a ) != FALSE;
}

static void AddTool ( P3PmsgItem& oBody, const P3PmsgData& oID, int nState = TBSTATE_ENABLED, int nSep = -1 )
{
    P3PmsgItem oItem ( nSep < 0 ? L"Button" : L"Sep", oID );
    SetAttrInt ( oItem, L"state", nState );
    if ( nSep >= 0 )
      SetAttrInt ( oItem, L"sep", nSep );
    oBody.r_Desc() += oItem;
}

static void ToolLayout_Cases()
{
    TF_CASE("CToolBarCtrl pair: round trip, idempotence, replace, input untouched")
    {
        ControlHost  oHost;
        CToolBarCtrl oFrom, oTo;
        TF_CHECK(MakeTools(oFrom, oHost, 1921) && MakeTools(oTo, oHost, 1922));
        // As a user would: 14 first, a second separator, 13 checked, 12 off
        TF_CHECK(oFrom.MoveButton ( 5, 0 ));
        TBBUTTON oSep = ToolButton ( 0, 12, 0, BTNS_SEP );
        TF_CHECK(oFrom.InsertButton ( 1, &oSep ));
        oFrom.CheckButton  ( 13, TRUE );
        oFrom.EnableButton ( 12, FALSE );
        oFrom.HideButton   ( 11, TRUE );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CToolBarCtrl_Serialise(oFrom, oBody), 7);
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oBody), 7);
        const std::vector<CString> vExpect { _T("14:4"), _T("|0:12:4"), _T("11:12"), _T("12:0"), _T("|0:8:4")
                                           , _T("13:5"), _T("|50:90:4") };
        TF_CHECK(ToolSnapshot(oTo) == vExpect);
        TF_CHECK(ToolSnapshot(oTo, true) == ToolSnapshot(oFrom, true));      // pictures and data moved along
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oBody), 7);
        TF_CHECK(ToolSnapshot(oTo, true) == ToolSnapshot(oFrom, true));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        TF_CHECK_EQ(CToolBarCtrl_Serialise(oTo, oBody), 7);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
    }

    TF_CASE("CToolBarCtrl pair: a button not named is hidden, and can come back")
    {
        ControlHost  oHost;
        CToolBarCtrl oTo;
        TF_CHECK(MakeTools(oTo, oHost, 1922));
        const std::vector<CString> vAll = ToolSnapshot ( oTo, true );
        P3PmsgItem oAll ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CToolBarCtrl_Serialise(oTo, oAll), 6);
        P3PmsgItem oTwo ( L"Bar", P3PmsgData() );
        AddTool ( oTwo, P3PmsgData((INT32)13) );
        AddTool ( oTwo, P3PmsgData((INT32)50), TBSTATE_ENABLED, 60 );        // and a new width
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oTwo), 2);
        TF_CHECK(ToolSnapshot(oTo) == (std::vector<CString>{ _T("13:4"), _T("|50:60:4"), _T("11:12"), _T("12:12"), _T("14:12") }));
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oTwo), 2);
        TF_CHECK_EQ(oTo.GetButtonCount(), 5);
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oAll), 6);
        TF_CHECK(ToolSnapshot(oTo, true) == vAll);
        // An empty body shows nothing
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, P3PmsgItem ( L"Bar", P3PmsgData() )), 0);
        TF_CHECK_EQ(oTo.GetButtonCount(), 5);
        TF_CHECK(oTo.IsButtonHidden ( 11 ) && oTo.IsButtonHidden ( 14 ));
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oAll), 6);
        TF_CHECK(ToolSnapshot(oTo, true) == vAll);
    }

    TF_CASE("CToolBarCtrl pair: buttons that share an ID, and a pressed button")
    {
        ControlHost  oHost;
        CToolBarCtrl oTo;
        TF_CHECK(MakeTools(oTo, oHost, 1922));
        TBBUTTON oTwin = ToolButton ( 11, 7, 999 );
        TF_CHECK(oTo.AddButtons ( 1, &oTwin ));
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        AddTool ( oBody, P3PmsgData((INT32)11), 0 );
        AddTool ( oBody, P3PmsgData((INT32)11) );
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oBody), 2);
        const std::vector<CString> v = ToolSnapshot ( oTo, true );
        TF_CHECK(v[0].Left(8) == _T("11:0/0/1") && v[1].Left(11) == _T("11:4/7/999/"));
        AddTool ( oBody, P3PmsgData((INT32)11) );                            // a third it does not have
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oBody), -1);
        TF_CHECK(ToolSnapshot(oTo, true) == v);
        oTo.PressButton ( 12, TRUE );
        P3PmsgItem oSaved ( L"Bar", P3PmsgData() );
        TF_CHECK(CToolBarCtrl_Serialise(oTo, oSaved) > 0);
        P3PmsgCurs oCurs ( oSaved.r_Desc() );
        int nSeen = 0;
        for ( int i = 0; oCurs.Goto ( i ); i++ )
        {
          TF_CHECK((AttrInt ( oCurs.r_item(), L"state" ) & TBSTATE_PRESSED) == 0);
          ++nSeen;
        }
        TF_CHECK(nSeen > 0);
    }

    TF_CASE("CToolBarCtrl pair: rejection")
    {
        ControlHost  oHost;
        CToolBarCtrl oTo;
        TF_CHECK(MakeTools(oTo, oHost, 1922));
        const std::vector<CString> vKept = ToolSnapshot ( oTo, true );
        // Each body is otherwise good: a moved button, then the fault
        auto Refused = [&]( const P3PmsgData& oID, int nState, int nSep, int nVersion = 1 )
        {
            P3PmsgItem b ( L"Bar", P3PmsgData() );
            AddTool ( b, P3PmsgData((INT32)14) );
            AddTool ( b, oID, nState, nSep );
            SetAttrInt ( b, L"v", nVersion );
            TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, b), -1);
            TF_CHECK(ToolSnapshot(oTo, true) == vKept);
        };
        Refused ( P3PmsgData((INT32)99), TBSTATE_ENABLED, -1 );              // no such button
        Refused ( P3PmsgData((INT32)14), TBSTATE_ENABLED, -1 );              // named twice
        Refused ( P3PmsgData((INT32)11), TBSTATE_ENABLED,  5 );              // a button, not a separator
        Refused ( P3PmsgData((INT32)50), TBSTATE_ENABLED, -1 );              // and the other way
        Refused ( P3PmsgData((INT32)0),  TBSTATE_ENABLED, -1 );
        Refused ( P3PmsgData((INT32)11), TBSTATE_PRESSED, -1 );
        Refused ( P3PmsgData((INT32)11), 0x100,           -1 );
        Refused ( P3PmsgData((INT32)0),  TBSTATE_ENABLED, 32768 );
        Refused ( P3PmsgData(L"11"),     TBSTATE_ENABLED, -1 );
        Refused ( P3PmsgData((INT32)11), TBSTATE_ENABLED, -1, 2 );           // newer layout
        P3PmsgItem b ( L"Bar", P3PmsgData() );
        for ( int i = 0; i < CToolBarCtrl_SerialiseMax + 1; i++ )
          AddTool ( b, P3PmsgData((INT32)0), TBSTATE_ENABLED, 8 );
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, b), -1);
        TF_CHECK(ToolSnapshot(oTo, true) == vKept);
    }
}

// Every band as "child:state:cx", then where it stands and whether its child is
// shown; the place of a hidden band means nothing
static std::vector<CString> BandSnapshot ( CReBarCtrl& o )
{
    std::vector<CString> v;
    for ( UINT i = 0; i < o.GetBandCount(); i++ )
    {
      REBARBANDINFO b = { };
      b.cbSize = REBARBANDINFO_V6_SIZE;
      b.fMask  = RBBIM_STYLE | RBBIM_SIZE | RBBIM_CHILD;
      o.GetBandInfo ( i, &b );
      CRect oRect ( 0, 0, 0, 0 );
      if ( !( b.fStyle & RBBS_HIDDEN ) )
        o.GetRect ( i, &oRect );
      CString str;
      str.Format ( _T("%d:%d:%d @%d,%d-%d %s"), ::GetDlgCtrlID ( b.hwndChild ), b.fStyle & ( RBBS_BREAK | RBBS_HIDDEN )
                 , (int)b.cx, oRect.top, oRect.left, oRect.right
                 , ( ::GetWindowLong ( b.hwndChild, GWL_STYLE ) & WS_VISIBLE ) ? _T("shown") : _T("hidden") );
      v.push_back ( str );
    }
    return v;
}

// The first part of each, to compare with what a test expects
static std::vector<CString> Bands ( CReBarCtrl& o )
{
    std::vector<CString> v = BandSnapshot ( o );
    for ( CString& str : v )
      str = str.Left ( str.Find ( _T(" @") ) );
    return v;
}

// Bands 1 to nBands, their children 101 and up.  wID is 0 without bIDs, as
// CReBar::AddBar leaves it
static bool MakeBands ( CReBarCtrl& o, ControlHost& oHost, UINT nID, int nBands, bool bIDs = false, int nWidth = 400 )
{
    if ( !o.Create ( WS_CHILD | RBS_VARHEIGHT | RBS_BANDBORDERS | CCS_NODIVIDER | CCS_NOPARENTALIGN
                   , CRect(0, 0, nWidth, 30), oHost.Parent(), nID ) )
      return false;
    for ( int i = 0; i < nBands; i++ )
    {
      HWND hChild = ::CreateWindow ( _T("STATIC"), _T("x"), WS_CHILD | WS_VISIBLE, 0, 0, 50, 20, o.m_hWnd
                                   , (HMENU)(INT_PTR)( 101 + i ), AfxGetInstanceHandle(), nullptr );
      REBARBANDINFO b = { };
      b.cbSize     = REBARBANDINFO_V6_SIZE;
      b.fMask      = RBBIM_STYLE | RBBIM_SIZE | RBBIM_CHILD | RBBIM_CHILDSIZE | ( bIDs ? RBBIM_ID : 0 );
      b.fStyle     = RBBS_GRIPPERALWAYS;
      b.cx         = 80;
      b.hwndChild  = hChild;
      b.cxMinChild = 30;
      b.cyMinChild = 20;
      b.wID        = 1 + i;
      if ( !hChild || !o.InsertBand ( (UINT)-1, &b ) )
        return false;
    }
    return true;
}

static void SetBandInfo ( CReBarCtrl& o, UINT nBand, bool bBreak, int cx )
{
    REBARBANDINFO b = { };
    b.cbSize = REBARBANDINFO_V6_SIZE;
    b.fMask  = RBBIM_STYLE;
    o.GetBandInfo ( nBand, &b );
    b.fMask |= RBBIM_SIZE;
    b.fStyle = ( b.fStyle & ~RBBS_BREAK ) | ( bBreak ? RBBS_BREAK : 0 );
    b.cx     = (UINT)cx;
    o.SetBandInfo ( nBand, &b );
}

static void AddBand ( P3PmsgItem& oBody, const P3PmsgData& oID, int nWidth, int nState = 0 )
{
    P3PmsgItem oItem ( L"Band", oID );
    if ( nWidth != INT_MIN )
      SetAttrInt ( oItem, L"cx", nWidth );
    SetAttrInt ( oItem, L"state", nState );
    oBody.r_Desc() += oItem;
}

// Refuses to move a band, and counts
class StubbornReBar : public CReBarCtrl
{
public:
    int m_nRefuseMove = 0;          // the nth move from now
protected:
    LRESULT WindowProc ( UINT uMsg, WPARAM wParam, LPARAM lParam ) override
    {
        if ( uMsg == RB_MOVEBAND && m_nRefuseMove > 0 && --m_nRefuseMove == 0 )
          return 0;
        return CReBarCtrl::WindowProc ( uMsg, wParam, lParam );
    }
};

static void BandLayout_Cases()
{
    TF_CASE("CReBarCtrl pair: round trip, idempotence, replace, input untouched")
    {
        for ( bool bIDs : { false, true } )
        {
          ControlHost oHost;
          CReBarCtrl  oFrom, oTo;
          TF_CHECK(MakeBands(oFrom, oHost, 1931, 5, bIDs) && MakeBands(oTo, oHost, 1932, 5, bIDs));
          // As a user would: 105 first and wider, 102 on a line of its own, 103 off
          TF_CHECK(oFrom.MoveBand ( 4, 0 ));
          SetBandInfo ( oFrom, 0, false, 150 );
          SetBandInfo ( oFrom, 2, true,  120 );
          TF_CHECK(oFrom.ShowBand ( 3, FALSE ));
          SetBandInfo ( oTo, 1, true, 200 );                       // must go
          oTo.ShowBand ( 4, FALSE );
          P3PmsgItem oBody ( L"Bar", P3PmsgData() );
          TF_CHECK_EQ(CReBarCtrl_Serialise(oFrom, oBody), 5);
          const std::string strBefore = BodyImage ( oBody );
          TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oBody), 5);
          TF_CHECK(Bands(oTo) == (std::vector<CString>{ _T("105:0:150"), _T("101:0:80"), _T("102:1:120")
                                                      , _T("103:8:80"), _T("104:0:80") }));
          TF_CHECK(BandSnapshot(oTo) == BandSnapshot(oFrom));      // places and children too
          TF_CHECK_EQ(oTo.GetRowCount(),  (UINT)2);
          TF_CHECK_EQ(oTo.GetBarHeight(), oFrom.GetBarHeight());
          CRect oFromRect, oToRect;
          oFrom.GetWindowRect ( oFromRect );
          oTo.GetWindowRect   ( oToRect );
          TF_CHECK_EQ(oToRect.Height(), oFromRect.Height());       // it has grown to two lines
          TF_CHECK(!( oTo.GetStyle() & WS_VISIBLE ));              // and was not shown by it
          TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oBody), 5);
          TF_CHECK(BandSnapshot(oTo) == BandSnapshot(oFrom));
          TF_CHECK_EQ(BodyImage(oBody), strBefore);
          TF_CHECK_EQ(CReBarCtrl_Serialise(oTo, oBody), 5);
          TF_CHECK_EQ(BodyImage(oBody), strBefore);
          // Styles the body does not carry stay
          REBARBANDINFO b = { };
          b.cbSize = REBARBANDINFO_V6_SIZE;
          b.fMask  = RBBIM_STYLE;
          TF_CHECK(oTo.GetBandInfo ( 2, &b ) && ( b.fStyle & RBBS_GRIPPERALWAYS ));
        }
    }

    TF_CASE("CReBarCtrl pair: a rebar of another width")
    {
        ControlHost oHost;
        CReBarCtrl  oFrom, oTo;
        TF_CHECK(MakeBands(oFrom, oHost, 1931, 3) && MakeBands(oTo, oHost, 1932, 3, false, 220));
        SetBandInfo ( oFrom, 0, false, 190 );
        SetBandInfo ( oFrom, 1, false, 130 );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CReBarCtrl_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oBody), 3);
        P3PmsgItem oAgain ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CReBarCtrl_Serialise(oTo, oAgain), 3);
        TF_CHECK_EQ(BodyImage(oAgain), BodyImage(oBody));          // nothing lost by the squeeze
        oTo.MoveWindow ( 0, 0, 400, 30, FALSE );
        TF_CHECK(BandSnapshot(oTo) == BandSnapshot(oFrom));
    }

    TF_CASE("CReBarCtrl pair: a band not named is hidden, and can come back")
    {
        ControlHost oHost;
        CReBarCtrl  oTo;
        TF_CHECK(MakeBands(oTo, oHost, 1932, 4));
        const std::vector<CString> vAll = BandSnapshot ( oTo );
        P3PmsgItem oAll ( L"Bar", P3PmsgData() );
        TF_CHECK_EQ(CReBarCtrl_Serialise(oTo, oAll), 4);
        P3PmsgItem oTwo ( L"Bar", P3PmsgData() );
        AddBand ( oTwo, P3PmsgData((INT32)103), 90 );
        AddBand ( oTwo, P3PmsgData((INT32)101), 70, RBBS_BREAK );
        for ( int i = 0; i < 2; i++ )
        {
          TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oTwo), 2);
          TF_CHECK(Bands(oTo) == (std::vector<CString>{ _T("103:0:90"), _T("101:1:70"), _T("102:8:80"), _T("104:8:80") }));
        }
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oAll), 4);
        TF_CHECK(BandSnapshot(oTo) == vAll);
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, P3PmsgItem ( L"Bar", P3PmsgData() )), 0);
        TF_CHECK_EQ(oTo.GetBandCount(), (UINT)4);
        TF_CHECK(Bands(oTo)[0] == _T("101:8:80") && Bands(oTo)[3] == _T("104:8:80"));
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oAll), 4);
        TF_CHECK(BandSnapshot(oTo) == vAll);
    }

    TF_CASE("CReBarCtrl pair: inside a CReBar, whose bands all have ID 0")
    {
        ControlHost oHost;
        CReBar      oReBar;
        CStatic     oOne, oTwo, oTwin;
        TF_CHECK(oReBar.Create ( oHost.Parent(), RBS_BANDBORDERS, WS_CHILD | CBRS_TOP, 1933 ));
        TF_CHECK(oOne.Create ( _T("1"), WS_CHILD, CRect(0, 0, 60, 20), &oReBar, 201 ) &&
                 oTwo.Create ( _T("2"), WS_CHILD, CRect(0, 0, 60, 20), &oReBar, 202 ) &&
                 oTwin.Create( _T("3"), WS_CHILD, CRect(0, 0, 60, 20), &oReBar, 202 ));
        TF_CHECK(oReBar.AddBar ( &oOne ) && oReBar.AddBar ( &oTwo ));
        CReBarCtrl& oCtrl = oReBar.GetReBarCtrl ( );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        AddBand ( oBody, P3PmsgData((INT32)202), 70 );
        AddBand ( oBody, P3PmsgData((INT32)201), 90, RBBS_BREAK );
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oCtrl, oBody), 2);
        TF_CHECK(Bands(oCtrl) == (std::vector<CString>{ _T("202:0:70"), _T("201:1:90") }));
        // Two that cannot be told apart: refused both ways, nothing touched
        TF_CHECK(oReBar.AddBar ( &oTwin ));
        const std::vector<CString> vKept = BandSnapshot ( oCtrl );
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CReBarCtrl_Serialise(oCtrl, oBody), -1);
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oCtrl, oBody), -1);
        TF_CHECK(BandSnapshot(oCtrl) == vKept);
    }

    TF_CASE("CReBarCtrl pair: rejection, and a control that refuses")
    {
        ControlHost   oHost;
        StubbornReBar oTo;
        TF_CHECK(MakeBands(oTo, oHost, 1932, 4));
        SetBandInfo ( oTo, 2, true, 110 );
        oTo.ShowBand ( 1, FALSE );
        const std::vector<CString> vKept = BandSnapshot ( oTo );
        // Each body is otherwise good: a moved band, then the fault
        auto Refused = [&]( const P3PmsgData& oID, int nWidth, int nState, int nVersion = 1 )
        {
            P3PmsgItem b ( L"Bar", P3PmsgData() );
            AddBand ( b, P3PmsgData((INT32)104), 60 );
            AddBand ( b, oID, nWidth, nState );
            SetAttrInt ( b, L"v", nVersion );
            TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, b), -1);
            TF_CHECK(BandSnapshot(oTo) == vKept);
        };
        Refused ( P3PmsgData((INT32)199), 80, 0 );                   // no such band
        Refused ( P3PmsgData((INT32)104), 80, 0 );                   // named twice
        Refused ( P3PmsgData((INT32)101), -1, 0 );
        Refused ( P3PmsgData((INT32)101), 32768, 0 );
        Refused ( P3PmsgData((INT32)101), INT_MIN, 0 );              // no width
        Refused ( P3PmsgData((INT32)101), 80, RBBS_FIXEDSIZE );
        Refused ( P3PmsgData(L"101"),     80, 0 );
        Refused ( P3PmsgData((INT32)101), 80, 0, 2 );                // newer layout
        P3PmsgItem oMany ( L"Bar", P3PmsgData() );
        for ( int i = 0; i < CReBarCtrl_SerialiseMax + 1; i++ )
          AddBand ( oMany, P3PmsgData((INT32)i), 80 );
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oMany), -1);
        TF_CHECK(BandSnapshot(oTo) == vKept);
        // The second move is refused after the first band was changed: put back
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        AddBand ( oBody, P3PmsgData((INT32)104), 60, RBBS_BREAK );
        AddBand ( oBody, P3PmsgData((INT32)103), 50 );
        oTo.m_nRefuseMove = 2;
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oBody), -1);
        TF_CHECK_EQ(oTo.m_nRefuseMove, 0);
        TF_CHECK(BandSnapshot(oTo) == vKept);
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oBody), 2);          // and it was the control
    }
}

// ---------------------------------------------------------------------------
// Bar state: CFrameWnd
// ---------------------------------------------------------------------------

// A floating window that is never seen: it is layered and given no content
class UnseenMiniFrame : public CMiniDockFrameWnd
{
    DECLARE_DYNCREATE(UnseenMiniFrame)
public:
    static int s_nRefuse;               // the nth from now cannot be created
    BOOL Create ( CWnd *pParent, DWORD dwBarStyle ) override
    {
        if ( s_nRefuse > 0 && --s_nRefuse == 0 )
          return FALSE;
        return CMiniDockFrameWnd::Create ( pParent, dwBarStyle );
    }
protected:
    BOOL PreCreateWindow ( CREATESTRUCT& cs ) override
    {
        cs.dwExStyle |= WS_EX_LAYERED;
        return CMiniDockFrameWnd::PreCreateWindow ( cs );
    }
};
IMPLEMENT_DYNCREATE(UnseenMiniFrame, CMiniDockFrameWnd)
int UnseenMiniFrame::s_nRefuse = 0;

// A hidden frame with toolbars 301 to 303, a status bar and a rebar.  It
// deletes itself, so a BarHost holds it
class BarFrame : public CFrameWnd
{
public:
    CToolBar   m_aTools[4];
    CStatusBar m_oStatus;
    CReBar     m_oReBar;

    bool AddTool ( int i, UINT nID, DWORD dwDock, DWORD dwStyle = CBRS_TOP )
    {
        static const UINT aIDs[3] = { 11, 12, 13 };
        CToolBar& o = m_aTools[i];
        if ( !o.CreateEx ( this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | dwStyle, CRect(0, 0, 0, 0), nID ) ||
             !o.SetButtons ( aIDs, 3 ) )
          return false;
        o.SetSizes ( CSize(23, 22), CSize(16, 15) );
        if ( dwDock )
          o.EnableDocking ( dwDock );
        return true;
    }
    bool Make ( DWORD dwFrameDock = CBRS_ALIGN_ANY )
    {
        if ( !Create ( nullptr, _T("BarFrame"), WS_OVERLAPPEDWINDOW, CRect(100, 100, 700, 500) ) )
          return false;
        if ( !AddTool ( 0, 301, CBRS_ALIGN_ANY ) || !AddTool ( 1, 302, CBRS_ALIGN_ANY, CBRS_TOP | CBRS_SIZE_DYNAMIC ) ||
             !AddTool ( 2, 303, CBRS_ALIGN_TOP | CBRS_ALIGN_BOTTOM | CBRS_FLOAT_MULTI ) ||
             !m_oStatus.Create ( this ) || !m_oReBar.Create ( this ) )
          return false;
        if ( dwFrameDock )
        {
          EnableDocking ( dwFrameDock );
          m_pFloatingFrameClass = RUNTIME_CLASS(UnseenMiniFrame);
        }
        return true;
    }
    void DockAll ( )
    {
        for ( int i = 0; i < 3; i++ )
          DockControlBar ( &m_aTools[i], AFX_IDW_DOCKBAR_TOP );
        RecalcLayout ( );
    }
};

class BarHost
{
public:
    BarFrame *m_p = new BarFrame;
   ~BarHost ( )
    {
        if ( m_p->GetSafeHwnd() )
          m_p->DestroyWindow ( );       // and deletes it
        else
          delete m_p;
    }
    BarFrame& operator * ( ) { return *m_p; }
    BarFrame* operator-> ( ) { return  m_p; }
};

// Each bar as "id:shown site x,y w", and each site's bars; from MFC's own
// objects, not through the pair
static std::vector<CString> BarSnapshot ( BarFrame& o )
{
    std::vector<CString> v;
    for ( POSITION pos = o.m_listControlBars.GetHeadPosition(); pos; )
    {
      CControlBar *pBar = (CControlBar*)o.m_listControlBars.GetNext ( pos );
      CString str;
      CRect   oRect;
      if ( pBar->IsDockBar() )
      {
        CDockBar *pDock = (CDockBar*)pBar;
        bool bRow = false, bAny = false;
        CString strPlaces;
        for ( int i = 0; i < pDock->m_arrBars.GetSize(); i++ )
        {
          const DWORD_PTR dw = (DWORD_PTR)pDock->m_arrBars[i];
          if ( dw == 0 ) { bRow = bAny; continue; }
          str.Format ( dw <= 0xffff ? _T("%s(%d)") : _T("%s%d "), bRow ? _T("/ ") : _T("")
                     , dw <= 0xffff ? (int)dw : ((CControlBar*)dw)->GetDlgCtrlID() );
          strPlaces += str;
          bRow = false;
          bAny = true;
        }
        if ( strPlaces.IsEmpty() )
          continue;
        str.Format ( _T("site %04X "), pDock->GetDlgCtrlID() );
        str += strPlaces;
        if ( pDock->m_bFloating )
        {
          CString strAt;
          pDock->GetWindowRect ( oRect );
          strAt.Format ( _T("@%d,%d %s %s"), oRect.left, oRect.top, ( pDock->m_dwStyle & CBRS_ORIENT_HORZ ) ? _T("lies") : _T("stands")
                       , pDock->GetParentFrame()->IsWindowVisible() ? _T("shown") : _T("hidden") );
          str += strAt;
        }
      }
      else
      {
        pBar->GetWindowRect ( oRect );
        if ( pBar->m_pDockBar )
          pBar->m_pDockBar->ScreenToClient ( oRect );
        else
          o.ScreenToClient ( oRect );
        str.Format ( _T("bar %d:%d in %04X at %d,%d %dx%d"), pBar->GetDlgCtrlID(), pBar->IsVisible() ? 1 : 0
                   , pBar->m_pDockBar ? pBar->m_pDockBar->GetDlgCtrlID() : 0, oRect.left, oRect.top, oRect.Width(), oRect.Height() );
        // NOTES: MFC sizes a hidden bar only when it is shown
        if ( !pBar->IsVisible() )
          str = str.Left ( str.ReverseFind ( _T(' ') ) );
      }
      v.push_back ( str );
    }
    std::sort ( v.begin(), v.end() );
    return v;
}

static CString Joined ( const std::vector<CString>& v )
{
    CString str;
    for ( const CString& s : v )
      str += s + _T("\n");
    return str;
}

static P3PmsgItem BarEntry ( int nID, int nVisible, bool bPlaced )
{
    P3PmsgItem oItem ( L"Bar", P3PmsgData((INT32)nID) );
    SetAttrInt ( oItem, L"vis", nVisible );
    if ( bPlaced )
    {
      SetAttrInt ( oItem, L"x", 0 );
      SetAttrInt ( oItem, L"y", 0 );
    }
    return oItem;
}

// A site with bars; 0 is a new row, a negative one a place kept
static P3PmsgItem SiteEntry ( int nSite, std::initializer_list<int> vBars )
{
    P3PmsgItem oItem ( nSite ? L"Dock" : L"Float", P3PmsgData((INT32)nSite) );
    for ( int nBar : vBars )
      oItem.r_Desc() += P3PmsgItem ( nBar == 0 ? L"Row" : nBar < 0 ? L"Was" : L"Bar", P3PmsgData((INT32)abs(nBar)) );
    return oItem;
}

static void BarState_Cases()
{
    const CRect oScreen ( 0, 0, ::GetSystemMetrics ( SM_CXSCREEN ), ::GetSystemMetrics ( SM_CYSCREEN ) );

    TF_CASE("bar state pair: round trip, idempotence, replace, input untouched")
    {
        BarHost oFrom, oTo;
        TF_CHECK(oFrom->Make() && oTo->Make());
        oFrom->DockAll ( );
        oTo->DockAll   ( );
        // 301 left, 302 floats, 303 hidden at the bottom, no status bar
        oFrom->DockControlBar  ( &oFrom->m_aTools[0], AFX_IDW_DOCKBAR_LEFT );
        oFrom->FloatControlBar ( &oFrom->m_aTools[1], CPoint(300, 250) );
        oFrom->DockControlBar  ( &oFrom->m_aTools[2], AFX_IDW_DOCKBAR_BOTTOM );
        oFrom->ShowControlBar  ( &oFrom->m_aTools[2], FALSE, FALSE );
        oFrom->ShowControlBar  ( &oFrom->m_oStatus, FALSE, FALSE );
        oFrom->RecalcLayout ( );
        oTo->FloatControlBar ( &oTo->m_aTools[0], CPoint(200, 200) );      // must go
        oTo->RecalcLayout ( );
        P3PmsgItem oBody ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrom, oBody), 5);
        const std::string strBefore = BodyImage ( oBody );
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oBody), 5);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(BarSnapshot(*oFrom)));
        TF_CHECK(oTo->m_aTools[0].m_pDockBar == oTo->GetControlBar ( AFX_IDW_DOCKBAR_LEFT ));
        TF_CHECK(oTo->m_aTools[1].IsFloating() && oTo->m_aTools[1].IsVisible());
        TF_CHECK(!oTo->m_aTools[2].IsVisible() && !oTo->m_oStatus.IsVisible());
        TF_CHECK(!oTo->IsWindowVisible());
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oBody), 5);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(BarSnapshot(*oFrom)));
        TF_CHECK_EQ(BodyImage(oBody), strBefore);
        P3PmsgItem oAgain ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oTo, oAgain), 5);
        TF_CHECK_EQ(BodyImage(oAgain), strBefore);
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oTo, oAgain), 5);         // replaces, does not add
        TF_CHECK_EQ(BodyImage(oAgain), strBefore);
        // Nothing left over for idle time to change
        oTo->DelayRecalcLayout ( );
        PumpPending ( );
        oTo->SendMessage ( WM_IDLEUPDATECMDUI );
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(BarSnapshot(*oFrom)));
    }

    TF_CASE("bar state pair: 60 layouts, each as a user would leave it")
    {
        srand ( 20261217 );
        int nBad = 0;
        for ( int n = 0; n < 60; n++ )
        {
          BarHost oFrom, oTo;
          oFrom->Make ( );
          oTo->Make   ( );
          oFrom->DockAll ( );
          if ( n % 2 )
            oTo->DockAll ( );
          for ( int k = 0; k < 8; k++ )
          {
            CToolBar& oBar = oFrom->m_aTools[rand() % 3];
            switch ( rand() % 5 )
            {
              case 0:
                oFrom->FloatControlBar ( &oBar, CPoint(120 + rand()%300, 120 + rand()%300)
                                       , rand() % 2 ? CBRS_ALIGN_TOP : CBRS_ALIGN_LEFT );
                break;
              case 1: case 2:
              {
                const UINT nSide = &oBar == &oFrom->m_aTools[2] ? ( rand() % 2 ? AFX_IDW_DOCKBAR_TOP : AFX_IDW_DOCKBAR_BOTTOM )
                                                                : AFX_IDW_DOCKBAR_TOP + rand() % 4;
                CRect oAt ( CPoint(rand()%300, rand()%60), CSize(80, 28) );
                oFrom->GetControlBar ( nSide )->ClientToScreen ( oAt );
                oFrom->DockControlBar ( &oBar, nSide, oAt );
                break;
              }
              case 3: oFrom->ShowControlBar ( &oBar, rand() % 2, FALSE ); break;
              case 4: oBar.m_pDockContext->ToggleDocking ( );             break;
            }
            oFrom->RecalcLayout ( );
          }
          P3PmsgItem oBody ( L"Bars", P3PmsgData() ), oAgain ( L"Bars", P3PmsgData() );
          const bool bOK = CFrameWnd_SerialiseBarState   ( *oFrom, oBody ) == 5 &&
                           CFrameWnd_DeserialiseBarState ( *oTo,   oBody ) == 5 &&
                           CFrameWnd_SerialiseBarState   ( *oTo,  oAgain ) == 5 &&
                           BodyImage ( oBody ) == BodyImage ( oAgain )          &&
                           Joined ( BarSnapshot ( *oFrom ) ) == Joined ( BarSnapshot ( *oTo ) );
          if ( !bOK && nBad++ < 3 )
            _tprintf ( _T("layout %d\nfrom\n%sto\n%s"), n, (LPCTSTR)Joined ( BarSnapshot ( *oFrom ) ), (LPCTSTR)Joined ( BarSnapshot ( *oTo ) ) );
        }
        TF_CHECK_EQ(nBad, 0);
    }

    TF_CASE("bar state pair: rows, places kept, and bars not named")
    {
        BarHost oTo;
        TF_CHECK(oTo->Make());
        oTo->DockAll ( );
        const std::vector<CString> vAll = BarSnapshot ( *oTo );
        P3PmsgItem oAll ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oTo, oAll), 5);
        P3PmsgItem oTwo ( L"Bars", P3PmsgData() );
        oTwo.r_Desc() += SiteEntry ( AFX_IDW_DOCKBAR_TOP, { 0, 302, 0, 0, 301, -303, 0 } );
        oTwo.r_Desc() += BarEntry ( 301, 1, true );
        oTwo.r_Desc() += BarEntry ( 302, 1, true );
        for ( int i = 0; i < 2; i++ )
        {
          TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oTwo), 2);
          CRect oOne, oTwoRect;
          oTo->m_aTools[0].GetWindowRect ( oOne );
          oTo->m_aTools[1].GetWindowRect ( oTwoRect );
          TF_CHECK(oOne.top >= oTwoRect.bottom - 2);                       // a row of its own
          // Those not named are left alone: shown, on their side, after the others
          CRect oThree;
          oTo->m_aTools[2].GetWindowRect ( oThree );
          TF_CHECK(oTo->m_aTools[2].IsVisible() && oTo->m_oStatus.IsVisible() && oTo->m_oReBar.IsVisible());
          TF_CHECK(oTo->m_aTools[2].m_pDockBar == oTo->GetControlBar ( AFX_IDW_DOCKBAR_TOP ));
          TF_CHECK(oThree.top >= oOne.bottom - 2);
          // and the place kept for 303, which is docked here, is not taken
          TF_CHECK(Joined(BarSnapshot(*oTo)).Find ( _T("(303)") ) < 0);
          P3PmsgItem oOwn ( L"Bars", P3PmsgData() );
          const std::vector<CString> vOwn = BarSnapshot ( *oTo );
          TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oTo, oOwn), 5);
          TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oOwn), 5);
          TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(vOwn));
        }
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oAll), 5);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(vAll));
        // A place kept here but not in the body goes
        oTo->DockControlBar  ( &oTo->m_aTools[0], AFX_IDW_DOCKBAR_LEFT );
        oTo->FloatControlBar ( &oTo->m_aTools[0], CPoint(300, 250) );
        // but not that of a bar not named, which floats on, or is still hidden
        oTo->FloatControlBar ( &oTo->m_aTools[1], CPoint(350, 300) );
        oTo->ShowControlBar  ( &oTo->m_aTools[2], FALSE, FALSE );
        oTo->RecalcLayout ( );
        TF_CHECK(Joined(BarSnapshot(*oTo)).Find ( _T("(301)") ) >= 0);
        TF_CHECK(Joined(BarSnapshot(*oTo)).Find ( _T("(302)") ) >= 0);
        P3PmsgItem oBottom ( L"Bars", P3PmsgData() );
        oBottom.r_Desc() += SiteEntry ( AFX_IDW_DOCKBAR_BOTTOM, { 301 } );
        oBottom.r_Desc() += BarEntry ( 301, 1, true );
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oBottom), 1);
        TF_CHECK(Joined(BarSnapshot(*oTo)).Find ( _T("(301)") ) < 0);
        TF_CHECK(Joined(BarSnapshot(*oTo)).Find ( _T("(302)") ) >= 0);
        TF_CHECK(oTo->m_aTools[1].IsFloating() && oTo->m_aTools[1].IsVisible() && !oTo->m_aTools[2].IsVisible());
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oAll), 5);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(vAll));
        // An empty body changes nothing
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, P3PmsgItem ( L"Bars", P3PmsgData() )), 0);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(vAll));
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oAll), 5);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == Joined(vAll));
    }

    TF_CASE("bar state pair: another screen, and a window off every screen")
    {
        BarHost oTo;
        TF_CHECK(oTo->Make());
        oTo->DockAll ( );
        auto FloatAt = [&]( int nX, int nY, int nCX, int nCY )
        {
            P3PmsgItem oBody ( L"Bars", P3PmsgData() );
            P3PmsgItem oSite = SiteEntry ( 0, { 301 } );
            SetAttrInt ( oSite, L"x", nX );
            SetAttrInt ( oSite, L"y", nY );
            oBody.r_Desc() += oSite;
            oBody.r_Desc() += BarEntry ( 301, 1, true );
            if ( nCX )
            {
              SetAttrInt ( oBody, L"cx", nCX );
              SetAttrInt ( oBody, L"cy", nCY );
            }
            TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oBody), 1);
            TF_CHECK(oTo->m_aTools[0].IsFloating());
            CRect oRect;
            oTo->m_aTools[0].m_pDockBar->GetWindowRect ( oRect );
            return oRect.TopLeft ( );
        };
        TF_CHECK(FloatAt ( 200, 150, 0, 0 ) == CPoint(200, 150));
        TF_CHECK(FloatAt ( 200, 150, 2*oScreen.Width(), 2*oScreen.Height() ) == CPoint(100, 75));
        const std::vector<CPoint> vOff { CPoint(-32767, 100), CPoint(32767, 32767), CPoint(100, -32767) };
        for ( const CPoint& oOff : vOff )
        {
          const CPoint oAt = FloatAt ( oOff.x, oOff.y, 0, 0 );
          TF_CHECK(::MonitorFromPoint ( oAt, MONITOR_DEFAULTTONULL ) != nullptr);
        }
    }

    TF_CASE("bar state pair: rejection")
    {
        BarHost oTo;
        TF_CHECK(oTo->Make());
        oTo->DockAll ( );
        oTo->FloatControlBar ( &oTo->m_aTools[1], CPoint(300, 250) );
        oTo->RecalcLayout ( );
        const CString strKept = Joined ( BarSnapshot ( *oTo ) );
        // Otherwise good: 301 on the left, then the fault
        auto Refused = [&]( const std::vector<P3PmsgItem>& vItems, LPCWSTR lpszAttr = nullptr, int nValue = 0 )
        {
            P3PmsgItem b ( L"Bars", P3PmsgData() );
            b.r_Desc() += SiteEntry ( AFX_IDW_DOCKBAR_LEFT, { 301 } );
            b.r_Desc() += BarEntry ( 301, 1, true );
            for ( const P3PmsgItem& oItem : vItems )
              b.r_Desc() += oItem;
            if ( lpszAttr )
              SetAttrInt ( b, lpszAttr, nValue );
            TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, b), -1);
            TF_CHECK(Joined(BarSnapshot(*oTo)) == strKept);
        };
        auto With = []( P3PmsgItem oItem, LPCWSTR lpszAttr, int nValue )
        {
            SetAttrInt ( oItem, lpszAttr, nValue );
            return oItem;
        };
        const P3PmsgItem o302 = BarEntry ( 302, 1, true );
        Refused ( { BarEntry ( 399, 1, false ) } );                                      // no such bar
        Refused ( { BarEntry ( 301, 1, true ) } );                                       // named twice
        Refused ( { BarEntry ( AFX_IDW_DOCKBAR_TOP, 1, false ) } );                      // a side is not a bar
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_LEFT, { } ) } );                         // a side twice
        Refused ( { SiteEntry ( 301, { } ) } );                                          // a bar is not a side
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_FLOAT, { 302 } ), o302 } );
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_TOP, { 301 } ) } );                      // in two places
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_TOP, { 302 } ) } );                      // placed, not described
        Refused ( { o302 } );                                                            // and the other way
        Refused ( { BarEntry ( 302, 1, false ) } );                                      // floats now, nowhere then
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_TOP, { 302, -302 } ), o302 } );
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_TOP, { -399 } ) } );
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_RIGHT, { 303 } ), BarEntry ( 303, 1, true ) } );  // not enabled there
        Refused ( { SiteEntry ( AFX_IDW_DOCKBAR_TOP, { AFX_IDW_STATUS_BAR } )
                  , BarEntry ( AFX_IDW_STATUS_BAR, 1, true ) } );                        // cannot dock
        Refused ( { SiteEntry ( 0, { } ) } );                                            // an empty window
        Refused ( { SiteEntry ( 0, { -302 } ) } );
        Refused ( { P3PmsgItem ( L"Other", P3PmsgData((INT32)0) ) } );
        Refused ( { P3PmsgItem ( L"Bar", P3PmsgData(L"303") ) } );
        for ( LPCWSTR lpsz : { L"x", L"mru", L"dl", L"fy" } )
        {
          Refused ( { SiteEntry ( 0, { 302 } ), With ( With ( o302, L"fx", 5 ), lpsz, 40000 ) } );
        }
        Refused ( { SiteEntry ( 0, { 302 } ), With ( o302, L"vis", 2 ) } );
        Refused ( { SiteEntry ( 0, { 302 } ), With ( o302, L"dock", 303 ) } );           // would be used as a side
        Refused ( { SiteEntry ( 0, { 302 } ), With ( o302, L"fstyle", CBRS_FLOATING ) } );
        Refused ( { SiteEntry ( 0, { 302 } ), With ( o302, L"fx", 5 ) } );               // half a point
        Refused ( { SiteEntry ( 0, { 302 } ), With ( o302, L"dl", 5 ) } );               // inside out
        Refused ( { With ( SiteEntry ( 0, { 302 } ), L"x", 40000 ), o302 } );
        Refused ( { }, L"v", 2 );                                                        // newer layout
        Refused ( { }, L"cx", 1000 );
        Refused ( { }, L"cx", 0 );
        std::vector<P3PmsgItem> vMany ( 2*CFrameWnd_BarStateMax + 4, BarEntry ( 303, 1, false ) );
        Refused ( vMany );
    }

    TF_CASE("bar state pair: a window that cannot be created, and frames it is not for")
    {
        BarHost oTo;
        TF_CHECK(oTo->Make());
        oTo->DockAll ( );
        oTo->FloatControlBar ( &oTo->m_aTools[1], CPoint(300, 250) );
        oTo->RecalcLayout ( );
        const CString strKept = Joined ( BarSnapshot ( *oTo ) );
        P3PmsgItem oBody ( L"Bars", P3PmsgData() );
        oBody.r_Desc() += SiteEntry ( 0, { 301 } );
        oBody.r_Desc() += SiteEntry ( 0, { 302 } );
        oBody.r_Desc() += BarEntry ( 301, 1, true );
        oBody.r_Desc() += BarEntry ( 302, 1, true );
        UnseenMiniFrame::s_nRefuse = 2;
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oBody), -1);
        TF_CHECK_EQ(UnseenMiniFrame::s_nRefuse, 0);
        TF_CHECK(Joined(BarSnapshot(*oTo)) == strKept);
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, oBody), 2);

        // Never enabled for docking: what is shown is still kept
        BarHost oPlain;
        TF_CHECK(oPlain->Make(0));
        oPlain->ShowControlBar ( &oPlain->m_oStatus, FALSE, FALSE );
        P3PmsgItem oShown ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oPlain, oShown), 5);
        oPlain->ShowControlBar ( &oPlain->m_oStatus, TRUE, FALSE );
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oPlain, oShown), 5);
        TF_CHECK(!oPlain->m_oStatus.IsVisible() && oPlain->m_aTools[0].IsVisible());
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oPlain, oBody), -1);

        // Docks at the bottom only, so a floating bar has no side of its own
        BarHost oBottom;
        TF_CHECK(oBottom->Make(CBRS_ALIGN_BOTTOM));
        oBottom->FloatControlBar ( &oBottom->m_aTools[0], CPoint(300, 250) );
        oBottom->RecalcLayout ( );
        P3PmsgItem oOwn ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oBottom, oOwn), 5);
        const CString strOwn = Joined ( BarSnapshot ( *oBottom ) );
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oBottom, oOwn), 5);
        TF_CHECK(Joined(BarSnapshot(*oBottom)) == strOwn);

        // Two bars alike
        TF_CHECK(oBottom->AddTool ( 3, 303, 0 ));
        const std::string strBefore = BodyImage ( oOwn );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oBottom, oOwn), -1);
        TF_CHECK_EQ(BodyImage(oOwn), strBefore);
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oBottom, oOwn), -1);
    }
}

// ---------------------------------------------------------------------------
// Layout units: lengths in a body are 1/96 inch (MsgcoreUiLayouts R10)
// ---------------------------------------------------------------------------

// Makes every pair use uDpi for as long as this lives
class LayoutDpi
{
public:
    explicit LayoutDpi ( UINT uDpi ) : m_uWas ( CWnd_SetLayoutDpiOverride ( uDpi ) ) { }
   ~LayoutDpi ( ) { CWnd_SetLayoutDpiOverride ( m_uWas ); }
private:
    UINT m_uWas;
};

static std::vector<int> BlobInts ( const P3PmsgItem& oItem )
{
    std::vector<int> v ( 64 );
    v.resize ( oItem.r_data().c_vBlobCopy ( v.data(), v.size()*sizeof(int) ) / sizeof(int) );
    return v;
}

static int ChildInt ( const P3PmsgItem& oItem, int i )
{
    P3PmsgCurs oCurs ( oItem.r_Desc() );
    int n = INT_MIN;
    if ( oCurs.Goto ( i ) )
      CControl_ReadInt ( oCurs.r_item().r_data(), n );
    return n;
}

static int ChildAttr ( const P3PmsgItem& oItem, int i, LPCWSTR lpszName )
{
    P3PmsgCurs oCurs ( oItem.r_Desc() );
    int  n = INT_MIN;
    bool bPresent = false;
    if ( oCurs.Goto ( i ) )
      CControl_ReadAttrInt ( oCurs.r_item(), lpszName, n, bPresent );
    return n;
}

static int HeaderWidth ( CHeaderCtrl& o, int i )
{
    HDITEM oItem = { };
    oItem.mask   = HDI_WIDTH;
    o.GetItem ( i, &oItem );
    return oItem.cxy;
}

// Every length a bar state body carries, in order, as "name=value"
static std::vector<CString> BarLengths ( const P3PmsgItem& oBody )
{
    std::vector<CString> v;
    auto fAttr = [&] ( const P3PmsgItem& oItem, LPCWSTR lpszName )
    {
        int  n = 0;
        bool bPresent = false;
        CControl_ReadAttrInt ( oItem, lpszName, n, bPresent );
        CString str;
        if ( bPresent )
          str.Format ( _T("%s=%d"), lpszName, n );
        v.push_back ( str );
    };
    fAttr ( oBody, L"cx" );
    fAttr ( oBody, L"cy" );
    const int nCount = CControl_ChildCount ( oBody );
    P3PmsgCurs oCurs ( oBody.r_Desc() );
    for ( int i = 0; i < nCount && oCurs.Goto ( i ); i++ )
      for ( LPCWSTR lpszName : { L"x", L"y", L"mru", L"dl", L"dt", L"dr", L"db", L"fx", L"fy" } )
        fAttr ( oCurs.r_item(), lpszName );
    return v;
}

// What a 96-DPI body says at uDpi: each value converted, 32767 kept
static std::vector<CString> AtDpi ( const std::vector<CString>& v96, UINT uDpi )
{
    std::vector<CString> v;
    for ( const CString& str : v96 )
    {
      const int nAt = str.Find ( _T('=') );
      if ( nAt < 0 ) { v.push_back ( str ); continue; }
      const int n = _ttoi ( str.Mid ( nAt + 1 ) );
      CString strOut;
      strOut.Format ( _T("%s=%d"), (LPCTSTR)str.Left ( nAt ), n == 32767 ? n : ::MulDiv ( n, 96, (int)uDpi ) );
      v.push_back ( strOut );
    }
    return v;
}

static void LayoutUnits_Cases()
{
    TF_CASE("layout units: the window's own DPI, 96 for this suite, and the override")
    {
        ControlHost oHost;
        TF_CHECK_EQ(CWnd_LayoutDpi ( oHost.Parent()->GetSafeHwnd() ), (UINT)96);
        {
          LayoutDpi oDpi ( 144 );
          TF_CHECK_EQ(CWnd_LayoutDpi ( oHost.Parent()->GetSafeHwnd() ), (UINT)144);
          TF_CHECK_EQ(CWnd_LayoutDpi ( nullptr ), (UINT)144);
        }
        TF_CHECK_EQ(CWnd_LayoutDpi ( oHost.Parent()->GetSafeHwnd() ), (UINT)96);
        TF_CHECK_EQ(CControl_ToLogical ( 101, 144 ), 67);         // 67.3
        TF_CHECK_EQ(CControl_ToDevice  (  67, 144 ), 101);        // 100.5, to nearest
        TF_CHECK_EQ(CControl_ToLogical (   0, 144 ), 0);
        TF_CHECK_EQ(CControl_ToLogical ( -30, 144 ), -20);
        TF_CHECK_EQ(CControl_ToDevice  ( 100, 192 ), 200);
        TF_CHECK_EQ(CControl_ToLogical ( 123,  96 ), 123);
    }

    TF_CASE("layout units: CHeaderCtrl at 150 % writes 1/96 inch and reads it back")
    {
        ControlHost oHost;
        CHeaderCtrl oFrom, oTo;
        TF_CHECK(MakeHeader(oFrom, oHost.Parent(), 1951, { 150, 75, 101 }) &&
                 MakeHeader(oTo,   oHost.Parent(), 1952, { 20, 20, 20 }));
        P3PmsgItem oBody ( L"Header", P3PmsgData() );
        {
          LayoutDpi oDpi ( 144 );
          TF_CHECK(CHeaderCtrl_Serialise(oFrom, oBody));
          TF_CHECK(BlobInts(oBody) == (std::vector<int>{ 3, 100, 50, 67 }));
          TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
          TF_CHECK_EQ(HeaderWidth(oTo, 0), 150);
          TF_CHECK_EQ(HeaderWidth(oTo, 1), 75);
          TF_CHECK_EQ(HeaderWidth(oTo, 2), 101);
          // Saved again, it says the same
          P3PmsgItem oAgain ( L"Header", P3PmsgData() );
          TF_CHECK(CHeaderCtrl_Serialise(oTo, oAgain));
          TF_CHECK(BlobInts(oAgain) == BlobInts(oBody));
        }
        // The same body at 100 % and at 200 %
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
        TF_CHECK(HeaderSnapshot(oTo)[0].Left(4) == _T("100/"));
        TF_CHECK_EQ(HeaderWidth(oTo, 2), 67);
        LayoutDpi oDpi ( 192 );
        TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
        TF_CHECK_EQ(HeaderWidth(oTo, 0), 200);
        TF_CHECK_EQ(HeaderWidth(oTo, 2), 134);
        // A width at the limit is kept within it
        CHeaderCtrl oWide;
        TF_CHECK(MakeHeader(oWide, oHost.Parent(), 1953, { 32767 }));
        TF_CHECK(CHeaderCtrl_Serialise(oWide, oBody));
        TF_CHECK(BlobInts(oBody) == (std::vector<int>{ 1, 16384 }));
    }

    TF_CASE("layout units: CListCtrl columns at 150 %")
    {
        ControlHost oHost;
        CListCtrl   oFrom, oTo;
        TF_CHECK(oFrom.Create ( WS_CHILD | LVS_REPORT, CRect(0, 0, 400, 200), oHost.Parent(), 1954 ) &&
                 oTo.Create   ( WS_CHILD | LVS_REPORT, CRect(0, 0, 400, 200), oHost.Parent(), 1955 ));
        oFrom.InsertColumn ( 0, _T("Name"), LVCFMT_LEFT,  150 );
        oFrom.InsertColumn ( 1, _T("Size"), LVCFMT_RIGHT,  91 );
        P3PmsgItem oBody ( L"List", P3PmsgData() );
        LayoutDpi oDpi ( 144 );
        TF_CHECK_EQ(CListCtrl_Serialise(oFrom, oBody), 0);
        P3PmsgItem oCols ( CControl_FindChild ( oBody, L"Columns" ) );
        TF_CHECK_EQ(ChildInt(oCols, 0), 100);
        TF_CHECK_EQ(ChildInt(oCols, 1), 61);                      // 60.7
        TF_CHECK_EQ(CListCtrl_Deserialise(oTo, oBody), 0);
        TF_CHECK_EQ(oTo.GetColumnWidth(0), 150);
        TF_CHECK_EQ(oTo.GetColumnWidth(1), 92);                   // 91.5: one off, as R10 allows
        // The header-only pair is the header's
        P3PmsgItem oHeader ( L"Header", P3PmsgData() );
        TF_CHECK(CListCtrl_SerialiseHeader(oFrom, oHeader));
        TF_CHECK(BlobInts(oHeader) == (std::vector<int>{ 2, 100, 61 }));
    }

    TF_CASE("layout units: CStatusBarCtrl edges at 150 %, the last -1 kept")
    {
        ControlHost    oHost;
        CStatusBarCtrl oFrom, oTo;
        TF_CHECK(MakeStatus(oFrom, oHost, 1956) && MakeStatus(oTo, oHost, 1957));
        int aEdges[3] = { 150, 300, -1 };
        oFrom.SetParts ( 3, aEdges );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        LayoutDpi oDpi ( 144 );
        TF_CHECK_EQ(CStatusBarCtrl_Serialise(oFrom, oBody), 3);
        TF_CHECK_EQ(ChildInt(oBody, 0), 100);
        TF_CHECK_EQ(ChildInt(oBody, 1), 200);
        TF_CHECK_EQ(ChildInt(oBody, 2), -1);
        TF_CHECK_EQ(CStatusBarCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(StatusSnapshot(oTo) == StatusSnapshot(oFrom));
    }

    TF_CASE("layout units: CToolBarCtrl separator widths at 150 %")
    {
        ControlHost  oHost;
        CToolBarCtrl oFrom, oTo;
        TF_CHECK(MakeTools(oFrom, oHost, 1958) && MakeTools(oTo, oHost, 1959));
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        LayoutDpi oDpi ( 144 );
        TF_CHECK_EQ(CToolBarCtrl_Serialise(oFrom, oBody), 6);
        TF_CHECK_EQ(ChildAttr(oBody, 2, L"sep"), 5);              // 8 is 5.3
        TF_CHECK_EQ(ChildAttr(oBody, 4, L"sep"), 60);             // 90
        TF_CHECK_EQ(CToolBarCtrl_Deserialise(oTo, oBody), 6);
        TF_CHECK(ToolSnapshot(oTo) == ToolSnapshot(oFrom));       // 7.5 is 8 again
    }

    TF_CASE("layout units: CReBarCtrl band widths at 150 %")
    {
        ControlHost oHost;
        CReBarCtrl  oFrom, oTo;
        TF_CHECK(MakeBands(oFrom, oHost, 1960, 3, true, 1200) && MakeBands(oTo, oHost, 1961, 3, true, 1200));
        SetBandInfo ( oFrom, 0, false, 150 );
        SetBandInfo ( oFrom, 1, true,  240 );
        P3PmsgItem oBody ( L"Bar", P3PmsgData() );
        std::vector<int> vDevice;
        for ( UINT i = 0; i < 3; i++ )
        {
          REBARBANDINFO b = { };
          b.cbSize = REBARBANDINFO_V6_SIZE;
          b.fMask  = RBBIM_SIZE;
          oFrom.GetBandInfo ( i, &b );
          vDevice.push_back ( (int)b.cx );
        }
        LayoutDpi oDpi ( 144 );
        TF_CHECK_EQ(CReBarCtrl_Serialise(oFrom, oBody), 3);
        for ( int i = 0; i < 3; i++ )
          TF_CHECK_EQ(ChildAttr(oBody, i, L"cx"), ::MulDiv ( vDevice[i], 96, 144 ));
        TF_CHECK_EQ(ChildAttr(oBody, 0, L"cx"), 100);
        TF_CHECK_EQ(CReBarCtrl_Deserialise(oTo, oBody), 3);
        TF_CHECK(Bands(oTo) == Bands(oFrom));
    }

    TF_CASE("layout units: bar state at 150 %: every length, the screen too, 32767 kept")
    {
        BarHost oFrom, oTo;
        TF_CHECK(oFrom->Make() && oTo->Make());
        oFrom->DockAll ( );
        oTo->DockAll   ( );
        oFrom->DockControlBar  ( &oFrom->m_aTools[0], AFX_IDW_DOCKBAR_LEFT );
        oFrom->FloatControlBar ( &oFrom->m_aTools[1], CPoint(300, 240) );
        oFrom->RecalcLayout ( );
        P3PmsgItem o96 ( L"Bars", P3PmsgData() ), o144 ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrom, o96), 5);
        {
          LayoutDpi oDpi ( 144 );
          TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrom, o144), 5);
        }
        const std::vector<CString> v96 = BarLengths ( o96 );
        TF_CHECK(BarLengths(o144) == AtDpi(v96, 144));
        TF_CHECK(std::find ( v96.begin(), v96.end(), CString(_T("mru=32767")) ) != v96.end());
        // Read back at the same scale, the frame is arranged as it was
        LayoutDpi oDpi ( 144 );
        TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oTo, o144), 5);
        // NOTES: Where the floating window is may be a pixel off: 271 is
        //        181 logical, and that is 271.5
        auto fPlaces = [] ( BarFrame& o )
        {
            std::vector<CString> v = BarSnapshot ( o );
            for ( CString& str : v )
              if ( str.Find ( _T('@') ) > 0 )
                str = str.Left ( str.Find ( _T('@') ) );
            return Joined ( v );
        };
        TF_CHECK(fPlaces(*oTo) == fPlaces(*oFrom));
        CRect oFloatTo, oFloatFrom;
        oTo->m_aTools[1].GetParentFrame()->GetWindowRect ( oFloatTo );
        oFrom->m_aTools[1].GetParentFrame()->GetWindowRect ( oFloatFrom );
        TF_CHECK(abs ( oFloatTo.left - oFloatFrom.left ) <= 1 && abs ( oFloatTo.top - oFloatFrom.top ) <= 1);
        TF_CHECK(oFloatTo.Size() == oFloatFrom.Size());
        P3PmsgItem oAgain ( L"Bars", P3PmsgData() );
        TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oTo, oAgain), 5);
        TF_CHECK(BarLengths(oAgain) == BarLengths(o144));
    }
}

// ---------------------------------------------------------------------------
// Layout units on real displays: no override, the window's own DPI
// NOTES: Needs a monitor that is not at 100 %, and for the mixed case two at
//        different scales.  On a machine without them each case says SKIPPED
// ---------------------------------------------------------------------------

struct MonitorDpi { CRect oRect; UINT uDpi; };

// NOTES: The suite is built for Windows 8.1, so the Windows 10 functions are
//        looked up
using DpiContext = HANDLE;
static const DpiContext DpiUnaware      = (DpiContext)-1;
static const DpiContext DpiPerMonitorV2 = (DpiContext)-4;
static DpiContext SetThreadDpi ( DpiContext h )
{
    using Fn = DpiContext (WINAPI*) ( DpiContext );
    static const Fn pfn = (Fn)::GetProcAddress ( ::GetModuleHandleW ( L"user32.dll" ), "SetThreadDpiAwarenessContext" );
    return pfn ? pfn ( h ) : nullptr;
}
static UINT WindowDpi ( HWND hWnd )
{
    using Fn = UINT (WINAPI*) ( HWND );
    static const Fn pfn = (Fn)::GetProcAddress ( ::GetModuleHandleW ( L"user32.dll" ), "GetDpiForWindow" );
    return pfn ? pfn ( hWnd ) : 0;
}

static BOOL CALLBACK AddMonitor ( HMONITOR hMon, HDC, LPRECT, LPARAM lParam )
{
    MONITORINFO oInfo = { };
    oInfo.cbSize = sizeof(oInfo);
    ::GetMonitorInfo ( hMon, &oInfo );
    UINT uX = 0, uY = 0;
    using Fn = HRESULT (WINAPI*) ( HMONITOR, int, UINT*, UINT* );
    static const Fn pfn = (Fn)::GetProcAddress ( ::LoadLibraryW ( L"shcore.dll" ), "GetDpiForMonitor" );
    if ( pfn )
      pfn ( hMon, 0 /*MDT_EFFECTIVE_DPI*/, &uX, &uY );
    ((std::vector<MonitorDpi>*)lParam)->push_back ( { CRect(oInfo.rcWork), uX } );
    return TRUE;
}

// Every monitor and its DPI, as a per-monitor aware thread sees them
static std::vector<MonitorDpi> Monitors ( )
{
    std::vector<MonitorDpi> v;
    ::EnumDisplayMonitors ( nullptr, nullptr, AddMonitor, (LPARAM)&v );
    return v;
}

// The thread is per-monitor aware (v2) for as long as this lives, so that
// windows it creates have their monitor's DPI and are not scaled by Windows
class PerMonitorAware
{
public:
    PerMonitorAware ( )  : m_hWas ( SetThreadDpi ( DpiPerMonitorV2 ) ) { }
   ~PerMonitorAware ( ) { if ( m_hWas ) SetThreadDpi ( m_hWas ); }
private:
    DpiContext m_hWas;
};

// A hidden top-level window on a given monitor
class PlacedHost
{
public:
    explicit PlacedHost ( const CRect& oMonitor )
    {
        m_oWnd.CreateEx ( 0, AfxRegisterWndClass ( 0 ), _T("ControlBridgeSuite"), WS_POPUP | WS_CLIPCHILDREN
                        , CRect ( oMonitor.TopLeft() + CPoint(40, 40), CSize(600, 300) ), nullptr, 0 );
    }
   ~PlacedHost ( ) { if ( m_oWnd.GetSafeHwnd() ) m_oWnd.DestroyWindow ( ); }
    CWnd* Parent ( ) { return &m_oWnd; }
private:
    CWnd m_oWnd;
};

static void RealDpi_Cases()
{
    PerMonitorAware oAware;
    const std::vector<MonitorDpi> vMonitors = Monitors ( );
    const MonitorDpi *pScaled = nullptr, *pPlain = nullptr;
    for ( const MonitorDpi& o : vMonitors )
    {
      if ( o.uDpi != 96 && !pScaled ) pScaled = &o;
      if ( o.uDpi == 96 && !pPlain )  pPlain  = &o;
    }
    const MonitorDpi *pOther = nullptr;             // any other scale than pScaled's
    for ( const MonitorDpi& o : vMonitors )
      if ( pScaled && o.uDpi != pScaled->uDpi && !pOther ) pOther = &o;
    for ( const MonitorDpi& o : vMonitors )
      wprintf ( L"      monitor %d,%d %dx%d at %u DPI\n", o.oRect.left, o.oRect.top, o.oRect.Width(), o.oRect.Height(), o.uDpi );

    TF_CASE("real DPI: a window on a scaled monitor writes 1/96 inch, with no override")
    {
        if ( !pScaled )
          wprintf ( L"      SKIPPED: every monitor is at 96 DPI (100 %%)\n" );
        else
        {
          const UINT  uDpi = pScaled->uDpi;
          PlacedHost  oHost ( pScaled->oRect );
          CHeaderCtrl oFrom, oTo;
          TF_CHECK(MakeHeader(oFrom, oHost.Parent(), 1971, { 150, 75, 101 }) &&
                   MakeHeader(oTo,   oHost.Parent(), 1972, { 20, 20, 20 }));
          TF_CHECK_EQ(WindowDpi ( oHost.Parent()->GetSafeHwnd() ), uDpi);
          TF_CHECK_EQ(WindowDpi ( oFrom.GetSafeHwnd() ), uDpi);
          TF_CHECK_EQ(CWnd_LayoutDpi ( oFrom.GetSafeHwnd() ), uDpi);
          P3PmsgItem oBody ( L"Header", P3PmsgData() );
          TF_CHECK(CHeaderCtrl_Serialise(oFrom, oBody));
          TF_CHECK(BlobInts(oBody) == (std::vector<int>{ 3, ::MulDiv ( 150, 96, uDpi ), ::MulDiv ( 75, 96, uDpi )
                                                          , ::MulDiv ( 101, 96, uDpi ) }));
          TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
          for ( int i = 0; i < 3; i++ )
            TF_CHECK(abs ( HeaderWidth(oTo, i) - HeaderWidth(oFrom, i) ) <= 1);

          CStatusBarCtrl oBar;
          TF_CHECK(oBar.Create ( WS_CHILD | CCS_BOTTOM, CRect(0, 0, 600, 20), oHost.Parent(), 1973 ) != FALSE);
          int aEdges[3] = { 150, 300, -1 };
          oBar.SetParts ( 3, aEdges );
          P3PmsgItem oParts ( L"Bar", P3PmsgData() );
          TF_CHECK_EQ(CStatusBarCtrl_Serialise(oBar, oParts), 3);
          TF_CHECK_EQ(ChildInt(oParts, 0), ::MulDiv ( 150, 96, uDpi ));
          TF_CHECK_EQ(ChildInt(oParts, 2), -1);
        }
    }

    TF_CASE("real DPI: a program that is not DPI aware is at 96 on a scaled monitor too")
    {
        if ( !pScaled )
          wprintf ( L"      SKIPPED: every monitor is at 96 DPI (100 %%)\n" );
        else
        {
          const DpiContext hWas = SetThreadDpi ( DpiUnaware );
          {
            PlacedHost  oHost ( pScaled->oRect );
            CHeaderCtrl oFrom;
            TF_CHECK(MakeHeader(oFrom, oHost.Parent(), 1974, { 150 }));
            TF_CHECK_EQ(CWnd_LayoutDpi ( oFrom.GetSafeHwnd() ), (UINT)96);
            P3PmsgItem oBody ( L"Header", P3PmsgData() );
            TF_CHECK(CHeaderCtrl_Serialise(oFrom, oBody));
            TF_CHECK(BlobInts(oBody) == (std::vector<int>{ 1, 150 }));
          }
          SetThreadDpi ( hWas );
        }
    }

    TF_CASE("real DPI: saved on one monitor, read on one at another scale")
    {
        if ( !pScaled || !pOther )
          wprintf ( L"      SKIPPED: needs two monitors at different scales\n" );
        else
        {
          const UINT  uFrom = pOther->uDpi, uTo = pScaled->uDpi;
          PlacedHost  oHostFrom ( pOther->oRect ), oHostTo ( pScaled->oRect );
          CHeaderCtrl oFrom, oTo;
          TF_CHECK(MakeHeader(oFrom, oHostFrom.Parent(), 1975, { 100, 60, 33 }) &&
                   MakeHeader(oTo,   oHostTo.Parent(),   1976, { 20, 20, 20 }));
          TF_CHECK_EQ(CWnd_LayoutDpi ( oFrom.GetSafeHwnd() ), uFrom);
          TF_CHECK_EQ(CWnd_LayoutDpi ( oTo.GetSafeHwnd() ),   uTo);
          P3PmsgItem oBody ( L"Header", P3PmsgData() );
          TF_CHECK(CHeaderCtrl_Serialise(oFrom, oBody));
          TF_CHECK(CHeaderCtrl_Deserialise(oTo, oBody));
          // The same size in inches: each width scaled by uTo / uFrom
          for ( int i = 0; i < 3; i++ )
          {
            const int nWant = ::MulDiv ( ::MulDiv ( HeaderWidth(oFrom, i), 96, uFrom ), uTo, 96 );
            TF_CHECK_EQ(HeaderWidth(oTo, i), nWant);
          }
          wprintf ( L"      %u -> %u DPI: widths %d,%d,%d became %d,%d,%d\n", uFrom, uTo
                  , HeaderWidth(oFrom, 0), HeaderWidth(oFrom, 1), HeaderWidth(oFrom, 2)
                  , HeaderWidth(oTo, 0),   HeaderWidth(oTo, 1),   HeaderWidth(oTo, 2) );

          // A list's columns, and back again
          CListCtrl oList1, oList2;
          TF_CHECK(oList1.Create ( WS_CHILD | LVS_REPORT, CRect(0, 0, 400, 200), oHostFrom.Parent(), 1977 ) &&
                   oList2.Create ( WS_CHILD | LVS_REPORT, CRect(0, 0, 400, 200), oHostTo.Parent(),   1978 ));
          oList1.InsertColumn ( 0, _T("Name"), LVCFMT_LEFT, 120 );
          P3PmsgItem oList ( L"List", P3PmsgData() );
          TF_CHECK_EQ(CListCtrl_Serialise(oList1, oList), 0);
          TF_CHECK_EQ(CListCtrl_Deserialise(oList2, oList), 0);
          TF_CHECK_EQ(oList2.GetColumnWidth(0), ::MulDiv ( ::MulDiv ( 120, 96, uFrom ), uTo, 96 ));
          TF_CHECK_EQ(CListCtrl_Serialise(oList2, oList), 0);
          TF_CHECK_EQ(CListCtrl_Deserialise(oList1, oList), 0);
          TF_CHECK(abs ( oList1.GetColumnWidth(0) - 120 ) <= 1);
        }
    }

    TF_CASE("real DPI: a frame's bar state on a scaled monitor")
    {
        if ( !pScaled )
          wprintf ( L"      SKIPPED: every monitor is at 96 DPI (100 %%)\n" );
        else
        {
          const UINT uDpi = pScaled->uDpi;
          BarHost oFrame;
          TF_CHECK(oFrame->Make());
          oFrame->MoveWindow ( CRect ( pScaled->oRect.TopLeft() + CPoint(50, 50), CSize(700, 450) ), FALSE );
          oFrame->DockAll ( );
          oFrame->DockControlBar  ( &oFrame->m_aTools[0], AFX_IDW_DOCKBAR_LEFT );
          oFrame->FloatControlBar ( &oFrame->m_aTools[1], pScaled->oRect.TopLeft() + CPoint(300, 240) );
          oFrame->RecalcLayout ( );
          TF_CHECK_EQ(CWnd_LayoutDpi ( oFrame->GetSafeHwnd() ), uDpi);
          P3PmsgItem oDevice ( L"Bars", P3PmsgData() ), oBody ( L"Bars", P3PmsgData() );
          {
            LayoutDpi oRaw ( 96 );                    // what the frame has, unconverted
            TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrame, oDevice), 5);
          }
          TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrame, oBody), 5);
          TF_CHECK(BarLengths(oBody) == AtDpi(BarLengths(oDevice), uDpi));
          const CString strBefore = Joined ( BarSnapshot ( *oFrame ) );
          TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oFrame, oBody), 5);
          P3PmsgItem oAgain ( L"Bars", P3PmsgData() );
          TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrame, oAgain), 5);
          const std::vector<CString> vAgain = BarLengths ( oAgain ), vBody = BarLengths ( oBody );
          TF_CHECK(vAgain == vBody);
          for ( size_t i = 0; i < vAgain.size() && i < vBody.size(); i++ )
            if ( vAgain[i] != vBody[i] )
              wprintf ( L"      #%zu saved %s, read back and saved again %s\n", i, (LPCWSTR)vBody[i], (LPCWSTR)vAgain[i] );
          // A floating window on a monitor at another scale than the system's
          // stays where it is, however many times it is read: it used to move
          // down and right by the difference in its border and caption
          for ( int nRound = 0; nRound < 3; nRound++ )
          {
            P3PmsgItem oNext ( L"Bars", P3PmsgData() );
            TF_CHECK_EQ(CFrameWnd_DeserialiseBarState(*oFrame, oAgain), 5);
            TF_CHECK_EQ(CFrameWnd_SerialiseBarState(*oFrame, oNext), 5);
            TF_CHECK(BarLengths(oNext) == vBody);
            oAgain = oNext;
          }
        }
    }
}

// ---------------------------------------------------------------------------
void RunControlBridgeSuite()
{
    Harness_Cases();
    ComboPair_Cases();
    ListPair_Cases();
    HeaderPair_Cases();
    EditPair_Cases();
    StaticPair_Cases();
    ProgressPair_Cases();
    ButtonPair_Cases();
    RadioGroup_Cases();
    ListBoxPair_Cases();
    TreePair_Cases();
    TabPair_Cases();
    LongText_Cases();
    RangePair_Cases();
    DatePair_Cases();
    RichPair_Cases();
    ComboExPair_Cases();
    EntryPair_Cases();
    HeaderLayout_Cases();
    StatusLayout_Cases();
    ToolLayout_Cases();
    BandLayout_Cases();
    BarState_Cases();
    LayoutUnits_Cases();
    RealDpi_Cases();
}
