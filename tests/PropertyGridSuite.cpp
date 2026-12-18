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
//
// CMFCPropertyGrid_Serialise / _Deserialise: the values of a property grid's
// rows, found by label path (FixMe.md phase 4, item 1).
//
// Two grids are built alike with different values: a body from one must make
// the other show the same, and a body that is wrong anywhere must leave it as
// it was. A row class of the suite's own stands for TargetcoreMFC's rows,
// which go through a handler.

#include <afx.h>
#include <afxwin.h>
#include <afxext.h>
#include <afxcontrolbars.h>

#include <cmath>
#include <limits>
#include <vector>

#include "TestFramework.h"

#include "MsgAttr.h"
#include "MsgDesc.h"
#include "MsgCurs.h"
#include "../CMFCPropertyGrid_Ext.h"
#include "../CControl_Body.h"

namespace
{

// A hidden top-level window that parents the grids, and counts the
// AFX_WM_PROPERTY_CHANGED notifications they send it
class GridHost : public CWnd
{
public:
    GridHost()
    {
        CreateEx ( 0, AfxRegisterWndClass ( 0 ), _T("PropertyGridSuite")
                 , WS_POPUP | WS_CLIPCHILDREN, CRect(0, 0, 400, 600), nullptr, 0 );
    }
   ~GridHost()
    {
        if ( GetSafeHwnd() )
          DestroyWindow ( );
    }
    int m_nChanged = 0;
protected:
    LRESULT WindowProc ( UINT uMsg, WPARAM wParam, LPARAM lParam ) override
    {
        if ( uMsg == AFX_WM_PROPERTY_CHANGED )
          ++m_nChanged;
        return CWnd::WindowProc ( uMsg, wParam, lParam );
    }
};

// A row class the pair does not know, keeping its value in a member, as
// TargetcoreMFC's pen and brush rows do
class CountRow : public CMFCPropertyGridProperty
{
public:
    CountRow ( LPCTSTR lpszName, int n )
      : CMFCPropertyGridProperty ( lpszName, COleVariant((long)n), nullptr ), m_n ( n ) { }
    int m_n;
};

struct HandlerLog
{
    int nSaves  = 0;
    int nChecks = 0;
    int nLoads  = 0;
    int nFailOn = -1;          // a value pfnLoad refuses
};

BOOL RowSave ( CMFCPropertyGridProperty& oProp, P3PmsgData& oValue, void *pv )
{
    CountRow *pRow = dynamic_cast<CountRow*> ( &oProp );
    if ( !pRow )
      return FALSE;
    ++static_cast<HandlerLog*>(pv)->nSaves;
    oValue = P3PmsgData ( (INT32)pRow->m_n );
    return TRUE;
}

BOOL RowCheck ( CMFCPropertyGridProperty& oProp, const P3PmsgData& oValue, void *pv )
{
    ++static_cast<HandlerLog*>(pv)->nChecks;
    return dynamic_cast<CountRow*>(&oProp) && oValue.DataType() == VBLockData_INT32 && oValue.c_int() >= 0;
}

BOOL RowLoad ( CMFCPropertyGridProperty& oProp, const P3PmsgData& oValue, void *pv )
{
    HandlerLog *pLog = static_cast<HandlerLog*>(pv);
    ++pLog->nLoads;
    if ( oValue.c_int() == pLog->nFailOn )
      return FALSE;
    static_cast<CountRow&>(oProp).m_n = oValue.c_int ( );
    return TRUE;
}

CMFCPropertyGrid_RowHandler Handler ( HandlerLog& oLog )
{
    CMFCPropertyGrid_RowHandler oHandler;
    oHandler.pfnSave   = RowSave;
    oHandler.pfnCheck  = RowCheck;
    oHandler.pfnLoad   = RowLoad;
    oHandler.pvContext = &oLog;
    return oHandler;
}

const CString strLongLabel = _T("A label well over sixty-three characters, which Msgcore will not take as a name");

COleVariant Typed ( VARTYPE vt, INT64 iValue )
{
    COleVariant var;
    var.vt = vt;
    switch ( vt )
    {
      case VT_I1:  var.cVal   = (CHAR)iValue;   break;
      case VT_I2:  var.iVal   = (SHORT)iValue;  break;
      case VT_UI4: var.ulVal  = (ULONG)iValue;  break;
      case VT_I8:  var.llVal  = iValue;         break;
    }
    return var;
}

COleVariant Big ( UINT64 u )   { COleVariant v; v.vt = VT_UI8;  v.ullVal = u; return v; }
COleVariant Date ( double d )  { COleVariant v; v.vt = VT_DATE; v.date   = d; return v; }
COleVariant Bool ( bool b )    { return COleVariant ( (short)( b ? VARIANT_TRUE : VARIANT_FALSE ), VT_BOOL ); }

struct GridRows
{
    CMFCPropertyGridProperty *gLook, *gMisc;
    CMFCPropertyGridProperty *pText, *pCount, *pFlag, *pRatio, *pStyle;
    CMFCPropertyGridColorProperty *pBack;
    CMFCPropertyGridFontProperty  *pFont;
    CMFCPropertyGridProperty *pName1, *pName2, *pBig, *pWhen, *pSmall, *pNone, *pLong, *pFolder, *pTiny;
    CountRow *pCustom;
};

// Two groups and every kind of row; bAlt gives other values, and opens the
// other group
GridRows FillGrid ( CMFCPropertyGridCtrl& oGrid, bool bAlt, bool bCustom = false )
{
    GridRows r = { };
    r.gLook  = new CMFCPropertyGridProperty ( _T("Look") );
    r.pText  = new CMFCPropertyGridProperty ( _T("Text"),  COleVariant(bAlt ? _T("other") : _T("hello")), nullptr );
    r.pCount = new CMFCPropertyGridProperty ( _T("Count"), COleVariant((long)(bAlt ? 3 : 42)), nullptr );
    r.pCount->EnableSpinControl ( TRUE, 0, 100 );
    r.pFlag  = new CMFCPropertyGridProperty ( _T("Flag"),  Bool(!bAlt), nullptr );
    r.pRatio = new CMFCPropertyGridProperty ( _T("Ratio"), COleVariant(bAlt ? 0.5 : 2.25), nullptr );
    r.pStyle = new CMFCPropertyGridProperty ( _T("Style"), COleVariant(bAlt ? _T("One") : _T("Three")), nullptr );
    r.pStyle->AddOption ( _T("One") );
    r.pStyle->AddOption ( _T("Two") );
    r.pStyle->AddOption ( _T("Three") );
    r.pStyle->AllowEdit ( FALSE );
    r.pBack  = new CMFCPropertyGridColorProperty ( _T("Back"), bAlt ? RGB(9, 9, 9) : RGB(1, 2, 3) );
    LOGFONT oFont = { };
    oFont.lfHeight = bAlt ? -11 : -20;
    oFont.lfWeight = bAlt ? FW_NORMAL : FW_BOLD;
    oFont.lfItalic = bAlt ? 0 : 1;
    wcscpy_s ( oFont.lfFaceName, bAlt ? L"Tahoma" : L"Arial" );
    r.pFont  = new CMFCPropertyGridFontProperty ( _T("Font"), oFont, CF_EFFECTS | CF_SCREENFONTS, nullptr, 0
                                                , bAlt ? (COLORREF)-1 : RGB(4, 5, 6) );
    r.gLook->AddSubItem ( r.pText );
    r.gLook->AddSubItem ( r.pCount );
    r.gLook->AddSubItem ( r.pFlag );
    r.gLook->AddSubItem ( r.pRatio );
    r.gLook->AddSubItem ( r.pStyle );
    r.gLook->AddSubItem ( r.pBack );
    r.gLook->AddSubItem ( r.pFont );

    r.gMisc  = new CMFCPropertyGridProperty ( _T("Misc") );
    r.pName1 = new CMFCPropertyGridProperty ( _T("Name"),  COleVariant(bAlt ? _T("x") : _T("first")),  nullptr );
    r.pName2 = new CMFCPropertyGridProperty ( _T("Name"),  COleVariant(bAlt ? _T("y") : _T("second")), nullptr );
    r.pBig   = new CMFCPropertyGridProperty ( _T("Big"),   Big(bAlt ? 1 : 0xFEDCBA9876543210ULL), nullptr );
    r.pWhen  = new CMFCPropertyGridProperty ( _T("When"),  Date(bAlt ? 1.0 : 46000.5), nullptr );
    r.pSmall = new CMFCPropertyGridProperty ( _T("Small"), Typed(VT_I2, bAlt ? 0 : -300), nullptr );
    r.pNone  = new CMFCPropertyGridProperty ( _T("None"),  COleVariant(), nullptr );
    r.pLong  = new CMFCPropertyGridProperty ( strLongLabel, COleVariant((long)(bAlt ? 0 : 7)), nullptr );
    r.pFolder= new CMFCPropertyGridFileProperty ( _T("Folder"), CString(bAlt ? _T("C:\\") : _T("C:\\Temp")) );
    r.pTiny  = new CMFCPropertyGridProperty ( _T("Tiny"),  Typed(VT_I1, bAlt ? 0 : -5), nullptr );
    r.gMisc->AddSubItem ( r.pName1 );
    r.gMisc->AddSubItem ( r.pName2 );
    r.gMisc->AddSubItem ( r.pBig );
    r.gMisc->AddSubItem ( r.pWhen );
    r.gMisc->AddSubItem ( r.pSmall );
    r.gMisc->AddSubItem ( r.pNone );
    r.gMisc->AddSubItem ( r.pLong );
    r.gMisc->AddSubItem ( r.pFolder );
    r.gMisc->AddSubItem ( r.pTiny );
    if ( bCustom )
    {
      r.pCustom = new CountRow ( _T("Custom"), bAlt ? 1 : 77 );
      r.gMisc->AddSubItem ( r.pCustom );
    }
    oGrid.AddProperty ( r.gLook );
    oGrid.AddProperty ( r.gMisc );
    r.gLook->Expand ( !bAlt );
    r.gMisc->Expand ( bAlt );
    return r;
}

bool MakeGrid ( CMFCPropertyGridCtrl& oGrid, GridHost& oHost, UINT nID )
{
    return oHost.GetSafeHwnd() && oGrid.Create ( WS_CHILD, CRect(0, 0, 300, 500), &oHost, nID );
}

void SnapRow ( CMFCPropertyGridProperty *pProp, int nDepth, std::vector<CString>& vLines )
{
    CString strLine;
    strLine.Format ( _T("%d|%s|%d|"), nDepth, pProp->GetName(), (int)pProp->GetValue().vt );
    if ( auto *pColor = dynamic_cast<CMFCPropertyGridColorProperty*>(pProp) )
      strLine.AppendFormat ( _T("color %08X"), pColor->GetColor() );
    else if ( auto *pFont = dynamic_cast<CMFCPropertyGridFontProperty*>(pProp) )
    {
      const LOGFONT& lf = *pFont->GetLogFont ( );
      strLine.AppendFormat ( _T("font %s %d %d %d %08X"), lf.lfFaceName, lf.lfHeight, lf.lfWeight
                           , lf.lfItalic, pFont->GetColor() );
    }
    else if ( auto *pCount = dynamic_cast<CountRow*>(pProp) )
      strLine.AppendFormat ( _T("count %d"), pCount->m_n );
    else if ( pProp->GetValue().vt == VT_UI8 )
      strLine.AppendFormat ( _T("%I64u"), pProp->GetValue().ullVal );
    else if ( pProp->GetValue().vt == VT_I8 )
      strLine.AppendFormat ( _T("%I64d"), pProp->GetValue().llVal );
    else if ( pProp->GetValue().vt != VT_EMPTY )
    {
      COleVariant var ( pProp->GetValue() );
      var.ChangeType ( VT_BSTR );
      strLine += var.bstrVal;
    }
    if ( pProp->IsGroup() )
      strLine.AppendFormat ( _T("|exp %d"), pProp->IsExpanded() );
    vLines.push_back ( strLine );
    for ( int i = 0; i < pProp->GetSubItemsCount(); i++ )
      SnapRow ( pProp->GetSubItem ( i ), nDepth + 1, vLines );
}

std::vector<CString> Snap ( CMFCPropertyGridCtrl& oGrid )
{
    std::vector<CString> vLines;
    for ( int i = 0; i < oGrid.GetPropertyCount(); i++ )
      SnapRow ( oGrid.GetProperty ( i ), 1, vLines );
    return vLines;
}

P3PmsgItem Body ( )
{
    return P3PmsgItem ( L"Grid", P3PmsgData() );
}

// A body naming Look/Text, and anything else given
P3PmsgItem BodyWith ( LPCWSTR lpszGroup, P3PmsgItem oRow, bool bTextToo = true )
{
    P3PmsgItem oBody  = Body ( );
    P3PmsgItem oLook ( L"Look", P3PmsgData() );
    if ( bTextToo )
      oLook.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(L"changed") );
    if ( wcscmp ( lpszGroup, L"Look" ) == 0 )
      oLook.r_Desc() += oRow;
    oBody.r_Desc() += oLook;
    if ( wcscmp ( lpszGroup, L"Misc" ) == 0 )
    {
      P3PmsgItem oMisc ( L"Misc", P3PmsgData() );
      oMisc.r_Desc() += oRow;
      oBody.r_Desc() += oMisc;
    }
    else if ( wcscmp ( lpszGroup, L"" ) == 0 )
      oBody.r_Desc() += oRow;
    return oBody;
}

int AttrIntOf ( const P3PmsgItem& oItem, LPCWSTR lpszName )
{
    int  n = -999;
    bool bPresent = false;
    CControl_ReadAttrInt ( oItem, lpszName, n, bPresent );
    return n;
}

P3PmsgItem Cell ( LPCWSTR lpszName, const P3PmsgData& oData )
{
    return P3PmsgItem ( lpszName, oData );
}

LOGFONTW GoodFont ( )
{
    LOGFONTW lf = { };
    lf.lfHeight = -15;
    lf.lfWeight = FW_NORMAL;
    wcscpy_s ( lf.lfFaceName, L"Verdana" );
    return lf;
}

// Groups nested nDepth deep, the last with no rows
void NestGroups ( CMFCPropertyGridCtrl& oGrid, int nDepth )
{
    CMFCPropertyGridProperty *pTop = new CMFCPropertyGridProperty ( _T("G") );
    CMFCPropertyGridProperty *pAt  = pTop;
    for ( int i = 1; i < nDepth; i++ )
    {
      CMFCPropertyGridProperty *pNext = new CMFCPropertyGridProperty ( _T("G") );
      pAt->AddSubItem ( pNext );
      pAt = pNext;
    }
    oGrid.AddProperty ( pTop );
}

P3PmsgItem NestBody ( int nDepth )
{
    P3PmsgItem oInner ( L"G", P3PmsgData() );
    for ( int i = 1; i < nDepth; i++ )
    {
      P3PmsgItem oOuter ( L"G", P3PmsgData() );
      oOuter.r_Desc() += oInner;
      oInner = oOuter;
    }
    P3PmsgItem oBody = Body ( );
    oBody.r_Desc() += oInner;
    return oBody;
}

} // namespace

void RunPropertyGridSuite()
{
    TF_CASE("property grid: round trip (every kind of row, groups open and closed, a duplicate label)")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oFrom, oTo;
        TF_CHECK(MakeGrid(oFrom, oHost, 2101) && MakeGrid(oTo, oHost, 2102));
        FillGrid ( oFrom, false );
        FillGrid ( oTo,   true  );
        TF_CHECK(Snap(oFrom) != Snap(oTo));
        P3PmsgItem oBody = Body ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oFrom, oBody), 18);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 2);
        TF_CHECK_EQ(AttrIntOf(oBody, L"v"), CMFCPropertyGrid_LayoutVersion);
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody), 18);
        TF_CHECK(Snap(oTo) == Snap(oFrom));
        // Spelled out, so that the two snapshots cannot be wrong alike
        const std::vector<CString> v = Snap ( oTo );
        TF_CHECK_EQ((int)v.size(), 18);
        TF_CHECK(v.size() == 18 && v[0]  == _T("1|Look|0||exp 1"));
        TF_CHECK(v.size() == 18 && v[1]  == _T("2|Text|8|hello"));
        TF_CHECK(v.size() == 18 && v[2]  == _T("2|Count|3|42"));
        TF_CHECK(v.size() == 18 && v[5]  == _T("2|Style|8|Three"));
        TF_CHECK(v.size() == 18 && v[6]  == _T("2|Back|3|color 00030201"));
        TF_CHECK(v.size() == 18 && v[7]  == _T("2|Font|8|font Arial -20 700 1 00060504"));
        TF_CHECK(v.size() == 18 && v[8]  == _T("1|Misc|0||exp 0"));
        TF_CHECK(v.size() == 18 && v[9]  == _T("2|Name|8|first"));
        TF_CHECK(v.size() == 18 && v[10] == _T("2|Name|8|second"));
        TF_CHECK(v.size() == 18 && v[11] == _T("2|Big|21|18364758544493064720"));
        TF_CHECK(v.size() == 18 && v[13] == _T("2|Small|2|-300"));
        TF_CHECK(v.size() == 18 && v[14] == _T("2|None|0|"));
        TF_CHECK(v.size() == 18 && v[17] == _T("2|Tiny|16|-5"));
        TF_CHECK_EQ(oHost.m_nChanged, 0);             // values set, not edited
    }
    TF_CASE("property grid: idempotence, and a save replaces what the item held")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oFrom, oTo;
        TF_CHECK(MakeGrid(oFrom, oHost, 2101) && MakeGrid(oTo, oHost, 2102));
        FillGrid ( oFrom, false );
        FillGrid ( oTo,   true  );
        P3PmsgItem oBody = Body ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oFrom, oBody), 18);
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oFrom, oBody), 18);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 2);
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody), 18);
        const std::vector<CString> vOnce = Snap ( oTo );
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody), 18);
        TF_CHECK(Snap(oTo) == vOnce);
        // and an empty body changes nothing
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, Body()), 0);
        TF_CHECK(Snap(oTo) == vOnce);
    }

    TF_CASE("property grid: a row the body does not name is left alone")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oGrid;
        TF_CHECK(MakeGrid(oGrid, oHost, 2103));
        GridRows r = FillGrid ( oGrid, false );
        std::vector<CString> vWant = Snap ( oGrid );
        P3PmsgItem oBody = Body ( );
        P3PmsgItem oLook ( L"Look", P3PmsgData() );
        oLook.r_Attr().DeclareItem ( L"exp", P3PmsgData((INT32)0), true );
        oLook.r_Desc() += Cell ( L"Text", P3PmsgData(L"changed") );
        oBody.r_Desc() += oLook;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody), 2);
        vWant[0] = _T("1|Look|0||exp 0");
        vWant[1] = _T("2|Text|8|changed");
        TF_CHECK(Snap(oGrid) == vWant);
        TF_CHECK(!r.gLook->IsExpanded());
    }

    TF_CASE("property grid: rows with the same label are found in order")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oGrid;
        TF_CHECK(MakeGrid(oGrid, oHost, 2104));
        GridRows r = FillGrid ( oGrid, false );
        P3PmsgItem oBody = Body ( );
        P3PmsgItem oMisc ( L"Misc", P3PmsgData() );
        oMisc.r_Desc() += Cell ( L"Name", P3PmsgData(L"one") );
        oBody.r_Desc() += oMisc;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody), 2);
        TF_CHECK(CString(r.pName1->GetValue().bstrVal) == _T("one"));
        TF_CHECK(CString(r.pName2->GetValue().bstrVal) == _T("second"));
        P3PmsgItem oBoth = Body ( );
        P3PmsgItem oMisc2 ( L"Misc", P3PmsgData() );
        oMisc2.r_Desc() += Cell ( L"Name", P3PmsgData(L"a") );
        oMisc2.r_Desc() += Cell ( L"Name", P3PmsgData(L"b") );
        oBoth.r_Desc() += oMisc2;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBoth), 3);
        TF_CHECK(CString(r.pName1->GetValue().bstrVal) == _T("a"));
        TF_CHECK(CString(r.pName2->GetValue().bstrVal) == _T("b"));
    }

    TF_CASE("property grid: all or nothing (21 bad bodies, each with a good change first)")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oGrid;
        TF_CHECK(MakeGrid(oGrid, oHost, 2105));
        FillGrid ( oGrid, false );
        const std::vector<CString> vBefore = Snap ( oGrid );

        LOGFONTW lfNoNul = GoodFont ( );
        for ( WCHAR& c : lfNoNul.lfFaceName ) c = L'A';
        LOGFONTW lfHeavy = GoodFont ( );
        lfHeavy.lfWeight = 5000;
        LOGFONTW lfHuge  = GoodFont ( );
        lfHuge.lfHeight  = -20000;
        const BYTE aShort[10] = { };

        std::vector<P3PmsgItem> vBad;
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Count", P3PmsgData((INT32)101) ) ) );     // above the spin range
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Count", P3PmsgData((INT32)-1) ) ) );      // below it
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Count", P3PmsgData(L"5") ) ) );           // text for a number
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Count", P3PmsgData(true) ) ) );           // BOOL is no integer
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Style", P3PmsgData(L"Four") ) ) );        // not an option
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Flag",  P3PmsgData((INT32)1) ) ) );       // a bool takes BOOL only
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Ratio", P3PmsgData(std::numeric_limits<double>::quiet_NaN()) ) ) );
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Back",  P3PmsgData((UINT32)0x01000000) ) ) );
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Font",  P3PmsgData(aShort, (VBLsize)sizeof(aShort)) ) ) );
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Font",  P3PmsgData(&lfNoNul, (VBLsize)sizeof(lfNoNul)) ) ) );
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Font",  P3PmsgData(&lfHeavy, (VBLsize)sizeof(lfHeavy)) ) ) );
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Font",  P3PmsgData(&lfHuge,  (VBLsize)sizeof(lfHuge)) ) ) );
        vBad.push_back ( BodyWith ( L"Look", Cell ( L"Nope",  P3PmsgData((INT32)1) ) ) );       // no such row
        vBad.push_back ( BodyWith ( L"Misc", Cell ( L"Tiny",  P3PmsgData((INT32)200) ) ) );     // over VT_I1
        vBad.push_back ( BodyWith ( L"Misc", Cell ( L"Big",   P3PmsgData((INT32)-1) ) ) );      // negative unsigned
        vBad.push_back ( BodyWith ( L"Misc", Cell ( L"None",  P3PmsgData((INT32)1) ) ) );       // an empty row takes NULL
        vBad.push_back ( BodyWith ( L"Misc", Cell ( L"When",  P3PmsgData(1.0e9) ) ) );          // past COleDateTime
        vBad.push_back ( BodyWith ( L"",     Cell ( L"Misc",  P3PmsgData((INT32)1) ) ) );       // a group with a value
        {
          P3PmsgItem oBody = BodyWith ( L"Misc", Cell ( L"Name", P3PmsgData(L"1") ) );
          P3PmsgItem oMisc ( L"Misc", P3PmsgData() );                                         // a second Misc
          oBody.r_Desc() += oMisc;
          vBad.push_back ( oBody );
        }
        {
          P3PmsgItem oBody = BodyWith ( L"Look", Cell ( L"Text", P3PmsgData(L"again") ), false );
          P3PmsgItem oFont = Cell ( L"Font", P3PmsgData(&lfHeavy, (VBLsize)sizeof(lfHeavy)) );
          oBody.r_Desc() += oFont;                                                               // at the wrong level, too
          vBad.push_back ( oBody );
        }
        {
          P3PmsgItem oBody = BodyWith ( L"Look", Cell ( L"Count", P3PmsgData((INT32)5) ) );
          oBody.r_Attr().DeclareItem ( L"v", P3PmsgData((INT32)(CMFCPropertyGrid_LayoutVersion + 1)), true );
          vBad.push_back ( oBody );                                                              // a newer layout
        }
        int nRefused = 0;
        for ( size_t i = 0; i < vBad.size(); i++ )
        {
          const int nResult = CMFCPropertyGrid_Deserialise ( oGrid, vBad[i] );
          nRefused += nResult == -1;
          if ( nResult != -1 )
            _tprintf ( _T("      bad body %d was taken: %d\n"), (int)i, nResult );
        }
        TF_CHECK_EQ((int)vBad.size(), 21);
        TF_CHECK_EQ(nRefused, 21);
        TF_CHECK(Snap(oGrid) == vBefore);
        TF_CHECK_EQ(oHost.m_nChanged, 0);
        // The good change alone is taken
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, BodyWith(L"Look", Cell(L"Count", P3PmsgData((INT32)100)))), 3);
        TF_CHECK(Snap(oGrid) != vBefore);
    }

    TF_CASE("property grid: values of any width that fit, NULL text, a font and a colour by hand")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oGrid;
        TF_CHECK(MakeGrid(oGrid, oHost, 2106));
        GridRows r = FillGrid ( oGrid, false );
        LOGFONTW lf = GoodFont ( );
        P3PmsgItem oFont = Cell ( L"Font", P3PmsgData(&lf, (VBLsize)sizeof(lf)) );
        oFont.r_Attr().DeclareItem ( L"color", P3PmsgData((INT32)-1), true );
        P3PmsgItem oBody2 = Body ( );
        P3PmsgItem oLook ( L"Look", P3PmsgData() );
        oLook.r_Desc() += Cell ( L"Text",  P3PmsgData() );                    // NULL: empty
        oLook.r_Desc() += Cell ( L"Count", P3PmsgData((UINT08)9) );
        oLook.r_Desc() += Cell ( L"Ratio", P3PmsgData((float)1.5f) );
        oLook.r_Desc() += Cell ( L"Back",  P3PmsgData((UINT32)0xFFFFFFFF) );  // automatic
        oLook.r_Desc() += oFont;
        oBody2.r_Desc() += oLook;
        P3PmsgItem oMisc ( L"Misc", P3PmsgData() );
        oMisc.r_Desc() += Cell ( L"Big",   P3PmsgData((UINT64)0xFFFFFFFFFFFFFFFFULL) );
        oMisc.r_Desc() += Cell ( L"Small", P3PmsgData((INT64)-32768) );
        oMisc.r_Desc() += Cell ( L"When",  P3PmsgData((float)2.0f) );
        oBody2.r_Desc() += oMisc;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody2), 10);
        TF_CHECK(CString(r.pText->GetValue().bstrVal).IsEmpty());
        TF_CHECK_EQ((int)r.pCount->GetValue().lVal, 9);
        TF_CHECK(r.pRatio->GetValue().vt == VT_R8 && r.pRatio->GetValue().dblVal == 1.5);
        TF_CHECK_EQ((long)r.pBack->GetColor(), (long)(COLORREF)-1);
        TF_CHECK(wcscmp(r.pFont->GetLogFont()->lfFaceName, L"Verdana") == 0);
        TF_CHECK_EQ((int)r.pFont->GetLogFont()->lfHeight, -15);
        TF_CHECK_EQ((long)r.pFont->GetColor(), (long)(COLORREF)-1);
        TF_CHECK(r.pBig->GetValue().ullVal == 0xFFFFFFFFFFFFFFFFULL);
        TF_CHECK_EQ((int)r.pSmall->GetValue().iVal, -32768);
        TF_CHECK(r.pWhen->GetValue().vt == VT_DATE && r.pWhen->GetValue().date == 2.0);
        TF_CHECK(r.pFont->FormatProperty().Find(_T("Verdana")) == 0);
    }

    TF_CASE("property grid: a font's size is the same on monitors at 150 % and 125 %")
    {
        struct LayoutDpi
        {
            explicit LayoutDpi ( UINT uDpi ) : m_uWas ( CWnd_SetLayoutDpiOverride ( uDpi ) ) { }
           ~LayoutDpi ( ) { CWnd_SetLayoutDpiOverride ( m_uWas ); }
            UINT m_uWas;
        };
        GridHost             oHost;
        CMFCPropertyGridCtrl oFrom, oTo;
        TF_CHECK(MakeGrid(oFrom, oHost, 2120) && MakeGrid(oTo, oHost, 2121));
        GridRows rFrom = FillGrid ( oFrom, false );
        GridRows rTo   = FillGrid ( oTo,   true  );
        LOGFONTW lf = GoodFont ( );
        lf.lfHeight = -16;                                    // 1/96 inch, as a body carries it
        lf.lfWidth  = 8;
        P3PmsgItem oFont = Cell ( L"Font", P3PmsgData(&lf, (VBLsize)sizeof(lf)) );
        oFont.r_Attr().DeclareItem ( L"color", P3PmsgData((INT32)-1), true );
        P3PmsgItem oBody = BodyWith ( L"Look", oFont );
        {
          LayoutDpi o150 ( 144 );
          TF_CHECK(CMFCPropertyGrid_Deserialise(oFrom, oBody) > 0);
          TF_CHECK_EQ((int)rFrom.pFont->GetLogFont()->lfHeight, -24);
          TF_CHECK_EQ((int)rFrom.pFont->GetLogFont()->lfWidth,  12);
          oBody = Body ( );
          TF_CHECK(CMFCPropertyGrid_Serialise(oFrom, oBody) > 0);
        }
        {
          LayoutDpi o125 ( 120 );
          TF_CHECK(CMFCPropertyGrid_Deserialise(oTo, oBody) > 0);
          TF_CHECK_EQ((int)rTo.pFont->GetLogFont()->lfHeight, -20);
          TF_CHECK_EQ((int)rTo.pFont->GetLogFont()->lfWidth,  10);
          TF_CHECK(wcscmp(rTo.pFont->GetLogFont()->lfFaceName, L"Verdana") == 0);
        }
    }

    TF_CASE("property grid: a row of a class it does not know needs the handler")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oFrom, oTo;
        TF_CHECK(MakeGrid(oFrom, oHost, 2107) && MakeGrid(oTo, oHost, 2108));
        FillGrid ( oFrom, false, true );
        GridRows rTo = FillGrid ( oTo, true, true );
        HandlerLog oLog;
        const CMFCPropertyGrid_RowHandler oHandler = Handler ( oLog );

        P3PmsgItem oBody = Body ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oFrom, oBody), -1);
        TF_CHECK_EQ(CControl_ChildCount(oBody), 0);                // not left half written
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oFrom, oBody, &oHandler), 19);
        TF_CHECK_EQ(oLog.nSaves, 1);

        const std::vector<CString> vBefore = Snap ( oTo );
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody), -1);
        TF_CHECK(Snap(oTo) == vBefore);
        CMFCPropertyGrid_RowHandler oNoLoad = oHandler;
        oNoLoad.pfnLoad = nullptr;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody, &oNoLoad), -1);
        TF_CHECK(Snap(oTo) == vBefore);

        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody, &oHandler), 19);
        TF_CHECK_EQ(rTo.pCustom->m_n, 77);
        TF_CHECK(Snap(oTo) == Snap(oFrom));
        TF_CHECK_EQ(oLog.nLoads, 1);
    }

    TF_CASE("property grid: the handler refuses a value, and a failed load is undone")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oFrom, oTo;
        TF_CHECK(MakeGrid(oFrom, oHost, 2109) && MakeGrid(oTo, oHost, 2110));
        FillGrid ( oFrom, false, true );
        GridRows rTo = FillGrid ( oTo, true, true );
        HandlerLog oLog;
        const CMFCPropertyGrid_RowHandler oHandler = Handler ( oLog );
        const std::vector<CString> vBefore = Snap ( oTo );

        // pfnCheck refuses a negative count: nothing is loaded
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, BodyWith(L"Misc", Cell(L"Custom", P3PmsgData((INT32)-4))), &oHandler), -1);
        TF_CHECK_EQ(oLog.nLoads, 0);
        TF_CHECK(Snap(oTo) == vBefore);

        // pfnLoad fails on the last row: every row before it is put back,
        // groups opened and closed included, and the handler's own row is
        // given its earlier value by nobody, since it did not change
        P3PmsgItem oBody = Body ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oFrom, oBody, &oHandler), 19);
        oLog = HandlerLog ( );
        oLog.nFailOn = 77;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oTo, oBody, &oHandler), -1);
        TF_CHECK_EQ(oLog.nLoads, 1);
        TF_CHECK_EQ(oLog.nSaves, 1);                                 // its state, kept first
        TF_CHECK(Snap(oTo) == vBefore);
        TF_CHECK_EQ(rTo.pCustom->m_n, 1);
        TF_CHECK_EQ(oHost.m_nChanged, 0);
    }

    TF_CASE("property grid: depth and the window itself")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oDeep, oDeeper;
        TF_CHECK(MakeGrid(oDeep, oHost, 2111) && MakeGrid(oDeeper, oHost, 2112));
        NestGroups ( oDeep,   CMFCPropertyGrid_SerialiseMaxDepth );
        NestGroups ( oDeeper, CMFCPropertyGrid_SerialiseMaxDepth + 1 );
        P3PmsgItem oBody = Body ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oDeep, oBody), CMFCPropertyGrid_SerialiseMaxDepth);
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oDeep, oBody), CMFCPropertyGrid_SerialiseMaxDepth);
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oDeeper, oBody), -1);
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oDeeper, NestBody(CMFCPropertyGrid_SerialiseMaxDepth + 1)), -1);
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oDeeper, NestBody(CMFCPropertyGrid_SerialiseMaxDepth)), CMFCPropertyGrid_SerialiseMaxDepth);

        CMFCPropertyGridCtrl oNoWindow;
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oNoWindow, oBody), -1);
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oNoWindow, Body()), -1);
    }
    TF_CASE("property grid: VT_INT and VT_UINT rows, the types Msgcore gives INT32 and UINT32 cells")
    {
        // NOTES: COleVariant's == asserts on these two, which the pair must
        //        not use for them; the suite's assert trap fails the case
        GridHost             oHost;
        CMFCPropertyGridCtrl oGrid;
        TF_CHECK(MakeGrid(oGrid, oHost, 2114));
        COleVariant varInt;   varInt.vt  = VT_INT;  varInt.intVal   = 5;
        COleVariant varUInt;  varUInt.vt = VT_UINT; varUInt.uintVal = 6;
        CMFCPropertyGridProperty *pInt  = new CMFCPropertyGridProperty ( _T("Int"),  varInt,  nullptr );
        CMFCPropertyGridProperty *pUInt = new CMFCPropertyGridProperty ( _T("UInt"), varUInt, nullptr );
        oGrid.AddProperty ( pInt );
        oGrid.AddProperty ( pUInt );
        std::vector<CMFCPropertyGridProperty*> vSeen;
        CMFCPropertyGrid_RowHandler oHandler;
        oHandler.pvContext  = &vSeen;
        oHandler.pfnChanged = [] ( CMFCPropertyGridProperty& p, void *pv )
                              { static_cast<std::vector<CMFCPropertyGridProperty*>*>(pv)->push_back ( &p ); };
        P3PmsgItem oBody = Body ( );
        oBody.r_Desc() += Cell ( L"Int",  P3PmsgData((INT32)-9) );
        oBody.r_Desc() += Cell ( L"UInt", P3PmsgData((UINT32)6) );      // what it holds
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody, &oHandler), 2);
        TF_CHECK(pInt->GetValue().vt == VT_INT && pInt->GetValue().intVal == -9);
        TF_CHECK(pUInt->GetValue().vt == VT_UINT && pUInt->GetValue().uintVal == 6u);
        TF_CHECK(vSeen.size() == 1 && vSeen[0] == pInt);
        vSeen.clear ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody, &oHandler), 2);
        TF_CHECK(vSeen.empty());
        P3PmsgItem oSaved = Body ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Serialise(oGrid, oSaved), 2);
    }

    TF_CASE("property grid: pfnChanged names each row whose value changed, once the body is in")
    {
        GridHost             oHost;
        CMFCPropertyGridCtrl oGrid;
        TF_CHECK(MakeGrid(oGrid, oHost, 2113));
        GridRows r = FillGrid ( oGrid, false, true );
        HandlerLog oLog;
        CMFCPropertyGrid_RowHandler oHandler = Handler ( oLog );
        struct Seen { std::vector<CMFCPropertyGridProperty*> v; HandlerLog *pLog; } oSeen { { }, &oLog };
        oHandler.pvContext  = &oSeen;
        oHandler.pfnSave    = [] ( CMFCPropertyGridProperty& p, P3PmsgData& o, void *pv ) { return RowSave ( p, o, static_cast<Seen*>(pv)->pLog ); };
        oHandler.pfnCheck   = [] ( CMFCPropertyGridProperty& p, const P3PmsgData& o, void *pv ) { return RowCheck ( p, o, static_cast<Seen*>(pv)->pLog ); };
        oHandler.pfnLoad    = [] ( CMFCPropertyGridProperty& p, const P3PmsgData& o, void *pv ) { return RowLoad ( p, o, static_cast<Seen*>(pv)->pLog ); };
        oHandler.pfnChanged = [] ( CMFCPropertyGridProperty& p, void *pv ) { static_cast<Seen*>(pv)->v.push_back ( &p ); };

        // Text and the custom row change; Count and Back are given what they
        // have; Misc only closes
        P3PmsgItem oBody = Body ( );
        P3PmsgItem oLook ( L"Look", P3PmsgData() );
        oLook.r_Desc() += Cell ( L"Text",  P3PmsgData(L"changed") );
        oLook.r_Desc() += Cell ( L"Count", P3PmsgData((INT32)42) );
        oLook.r_Desc() += Cell ( L"Back",  P3PmsgData((UINT32)RGB(1, 2, 3)) );
        oBody.r_Desc() += oLook;
        P3PmsgItem oMisc ( L"Misc", P3PmsgData() );
        oMisc.r_Attr().DeclareItem ( L"exp", P3PmsgData((INT32)1), true );
        oMisc.r_Desc() += Cell ( L"Custom", P3PmsgData((INT32)5) );
        oBody.r_Desc() += oMisc;
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody, &oHandler), 6);
        TF_CHECK_EQ((int)oSeen.v.size(), 2);
        TF_CHECK(oSeen.v.size() == 2 && oSeen.v[0] == r.pText && oSeen.v[1] == r.pCustom);
        TF_CHECK(r.gMisc->IsExpanded());
        // The same body again changes nothing, and says so
        oSeen.v.clear ( );
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, oBody, &oHandler), 6);
        TF_CHECK(oSeen.v.empty());
        // A refused body tells of nothing
        TF_CHECK_EQ(CMFCPropertyGrid_Deserialise(oGrid, BodyWith(L"Look", Cell(L"Count", P3PmsgData((INT32)500))), &oHandler), -1);
        TF_CHECK(oSeen.v.empty());
        TF_CHECK_EQ(oHost.m_nChanged, 0);
    }
}
