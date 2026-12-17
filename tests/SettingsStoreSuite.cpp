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
// SettingsStoreSuite.cpp
//
// CP2PmsgSettingsStore: MFC's settings store with the settings in a body.
//
// The registry itself is the reference: the same calls go to MFC's own
// CSettingsStore and must answer alike.
//
// NOTHING HERE MAY TOUCH THE USER'S REGISTRY. The reference store works in a
// hive file of its own, through a handle to it. RegOverridePredefKey will not
// do: CSettingsStore closes HKEY_CURRENT_USER each time it opens a key, and
// Windows then drops the override, silently. The runner's CWinAppEx
// (TestFramework.cpp) has profile functions that do nothing, and no case
// deletes a key that is not below a name of this suite.

#include <afx.h>
#include <afxwin.h>
#include <afxext.h>
#include <afxcontrolbars.h>

#include <cstdlib>
#include <string>
#include <vector>

#include "TestFramework.h"

#include "MsgAttr.h"
#include "MsgDesc.h"
#include "MsgCurs.h"
#include "../CP2PmsgSettingsStore.h"
#include "../CControl_Body.h"

#pragma comment(lib, "advapi32.lib")

// A registry hive in the temp folder, seen by nobody else
class PrivateRegistry
{
public:
    PrivateRegistry()
    {
        TCHAR szDir[MAX_PATH] = { };
        ::GetTempPath ( MAX_PATH, szDir );
        m_strFile.Format ( _T("%smfcstore_%u.hiv"), szDir, ::GetCurrentProcessId() );
        Remove ( );
        if ( ::RegLoadAppKey ( m_strFile, &m_hKey, KEY_ALL_ACCESS, 0, 0 ) != ERROR_SUCCESS )
          m_hKey = nullptr;
    }
   ~PrivateRegistry()
    {
        if ( m_hKey )
          ::RegCloseKey ( m_hKey );
        Remove ( );
    }
    // A handle of its own to the root, for a store to close
    HKEY Root ( ) const
    {
        HKEY hKey = nullptr;
        return m_hKey && ::RegOpenKeyEx ( m_hKey, nullptr, 0, KEY_ALL_ACCESS, &hKey ) == ERROR_SUCCESS ? hKey : nullptr;
    }

private:
    void Remove ( ) const
    {
        for ( LPCTSTR lpsz : { _T(""), _T(".LOG1"), _T(".LOG2") } )
          ::DeleteFile ( m_strFile + lpsz );
    }
    CString m_strFile;
    HKEY    m_hKey = nullptr;
};

// MFC's own store, but in a PrivateRegistry. DeleteKey is the base class's,
// which would go back to HKEY_CURRENT_USER, with that one line changed
class ReferenceStore : public CSettingsStore
{
public:
    ReferenceStore ( const PrivateRegistry& oRegistry, bool bReadOnly )
        : CSettingsStore ( FALSE, bReadOnly ), m_oRegistry ( oRegistry )
    {
        m_reg.m_hKey = oRegistry.Root ( );
    }
    BOOL DeleteKey ( LPCTSTR lpszPath, BOOL = FALSE ) override
    {
        if ( m_bReadOnly )
          return FALSE;
        m_reg.Close ( );
        m_reg.m_hKey = m_oRegistry.Root ( );
        CString strPath ( lpszPath );
        strPath.TrimRight ( _T('\\') );
        return m_reg.m_hKey && m_reg.RecurseDeleteKey ( strPath ) == ERROR_SUCCESS;
    }
    bool IsReady ( ) const { return m_reg.m_hKey != nullptr; }
private:
    const PrivateRegistry& m_oRegistry;
};

static bool IsInUserRegistry ( LPCTSTR lpszPath )
{
    HKEY hKey = nullptr;
    if ( ::RegOpenKeyEx ( HKEY_CURRENT_USER, lpszPath, 0, KEY_READ, &hKey ) != ERROR_SUCCESS )
      return false;
    ::RegCloseKey ( hKey );
    return true;
}

// The store installed and empty, and MFC's own back afterwards
class Installed
{
public:
    Installed()
    {
        CP2PmsgSettingsStore_Deserialise ( P3PmsgItem ( L"Settings", P3PmsgData() ) );
        CP2PmsgSettingsStore_Install ( );
        // Otherwise the cases below would work in the user's registry
        CSettingsStoreSP oSP;
        if ( strcmp ( oSP.Create ( FALSE, TRUE ).GetRuntimeClass()->m_lpszClassName, "CP2PmsgSettingsStore" ) != 0 )
        {
          printf ( "      FATAL: the store is not installed\n" );
          fflush ( stdout );
          ::ExitProcess ( 1 );
        }
    }
   ~Installed()
    {
        CP2PmsgSettingsStore_Install ( FALSE );
        CP2PmsgSettingsStore_Deserialise ( P3PmsgItem ( L"Settings", P3PmsgData() ) );
    }
};

static P3PmsgItem NewBody ( ) { return P3PmsgItem ( L"Settings", P3PmsgData() ); }

static P3PmsgItem KeyEntry ( LPCWSTR lpszPath ) { return P3PmsgItem ( L"Key", P3PmsgData(lpszPath) ); }

static P3PmsgItem ValueEntry ( LPCWSTR lpszName, const P3PmsgData& oData )
{
    P3PmsgItem oItem ( L"Value", oData );
    oItem.r_Attr().DeclareItem ( L"name", P3PmsgData(lpszName), true );
    return oItem;
}

static CString Hex ( const BYTE *p, UINT n )
{
    CString str, strByte;
    for ( UINT i = 0; i < n; i++ )
    {
      strByte.Format ( _T("%02x"), p[i] );
      str += strByte;
    }
    return str;
}

// One use of a store, as MFC makes it: open or create a key, then a few values.
// What every call answered, as text. The same seed gives the same calls.
static CString UseStore ( CSettingsStore& oReg, unsigned nSeed, bool bReadOnly )
{
    static LPCTSTR aPaths[] = { _T("SOFTWARE\\MscsSuiteStore\\App"), _T("SOFTWARE\\MscsSuiteStore\\App\\"), _T("software\\MSCSsuiteSTORE\\app\\Pane-1"), _T("SOFTWARE\\MscsSuiteStore\\App\\Pane-1")
                              , _T("SOFTWARE\\MscsSuiteStore\\App\\Pane-10\\"), _T("SOFTWARE\\MscsSuiteStore\\App\\Pane-1\\Deep\\Er"), _T("SOFTWARE\\MscsSuiteStore\\App v1.0"), _T("SOFTWARE\\MscsSuiteStore") };
    static LPCTSTR aNames[] = { _T("ID"), _T("id"), _T("Name"), _T("State.1"), _T("a b") };
    srand ( nSeed );
    CString strLog, str;
    LPCTSTR lpszPath = aPaths[rand() % _countof(aPaths)];
    const int nHow = rand() % 12;
    if ( nHow == 0 && !bReadOnly )
    {
      str.Format ( _T("delete %s=%d"), lpszPath, oReg.DeleteKey ( lpszPath ) ? 1 : 0 );
      return str;
    }
    const BOOL bOpen = nHow < 7 && !bReadOnly ? oReg.CreateKey ( lpszPath ) : oReg.Open ( lpszPath );
    strLog.Format ( _T("open %s=%d"), lpszPath, bOpen ? 1 : 0 );
    if ( !bOpen )
      return strLog;
    for ( int i = 0; i < 4; i++ )
    {
      LPCTSTR   lpszName = aNames[rand() % _countof(aNames)];
      const int nOp      = rand() % ( bReadOnly ? 4 : 9 );
      const int nNumber  = rand() - RAND_MAX/2;
      CString   strText ( _T('x'), rand() % 5 );
      BYTE      aBytes[7];
      for ( BYTE& b : aBytes )
        b = (BYTE)rand ( );
      const UINT nBytes = rand() % 8;
      BOOL bOK = FALSE;
      str.Empty ( );
      switch ( nOp )
      {
        case 0: { DWORD dw = 0; bOK = oReg.Read ( lpszName, dw ); str.Format ( _T("%u"), bOK ? dw : 0 ); break; }
        case 1: { int    n = 0; bOK = oReg.Read ( lpszName, n  ); str.Format ( _T("%d"), bOK ? n  : 0 ); break; }
        case 2: { CString s = _T("before"); bOK = oReg.Read ( lpszName, s ); str = s; break; }
        case 3:
        {
          BYTE *p = nullptr;
          UINT  n = 0;
          bOK = oReg.Read ( lpszName, &p, &n );
          if ( bOK )
            str = Hex ( p, n );
          if ( !bOK && p )
            str = _T("left over");
          delete [] p;
          break;
        }
        case 4: bOK = oReg.Write ( lpszName, (DWORD)nNumber );      break;
        case 5: bOK = oReg.Write ( lpszName, nNumber );             break;
        case 6: bOK = oReg.Write ( lpszName, (LPCTSTR)strText );    break;
        case 7: bOK = oReg.Write ( lpszName, aBytes, nBytes );      break;
        case 8: bOK = oReg.DeleteValue ( lpszName );                break;
      }
      CString strOp;
      strOp.Format ( _T("; %d %s=%d %s"), nOp, lpszName, bOK ? 1 : 0, (LPCTSTR)str );
      strLog += strOp;
    }
    return strLog;
}

static CString UseReference ( const PrivateRegistry& oRegistry, unsigned nSeed, bool bReadOnly )
{
    ReferenceStore oReg ( oRegistry, bReadOnly );
    return oReg.IsReady() ? UseStore ( oReg, nSeed, bReadOnly ) : CString ( _T("no registry") );
}
static CString UseInstalled ( unsigned nSeed, bool bReadOnly )
{
    CSettingsStoreSP oSP;
    return UseStore ( oSP.Create ( FALSE, bReadOnly ), nSeed, bReadOnly );
}

// A toolbar program's frame: two toolbars, as a user has arranged them or not
class StoreFrame : public CFrameWndEx
{
public:
    CMFCToolBar m_aTools[2];
    bool Make ( )
    {
        if ( !Create ( nullptr, _T("StoreFrame"), WS_OVERLAPPEDWINDOW, CRect(100, 100, 700, 500) ) )
          return false;
        EnableDocking ( CBRS_ALIGN_ANY );
        for ( int i = 0; i < 2; i++ )
        {
          if ( !m_aTools[i].Create ( this, AFX_DEFAULT_TOOLBAR_STYLE, 401 + i ) )
            return false;
          for ( UINT n = 0; n < 4; n++ )
            m_aTools[i].InsertButton ( CMFCToolBarButton ( 501 + 10*i + n, -1, _T("B") ) );
          m_aTools[i].EnableDocking ( CBRS_ALIGN_ANY );
          DockPane ( &m_aTools[i] );
        }
        RecalcLayout ( );
        return true;
    }
    CString Snapshot ( )
    {
        CString strAll, str;
        for ( CMFCToolBar& oBar : m_aTools )
        {
          str.Format ( _T("%d: side %08X buttons"), oBar.GetDlgCtrlID(), oBar.GetCurrentAlignment() );
          strAll += str;
          for ( int i = 0; i < oBar.GetCount(); i++ )
          {
            str.Format ( _T(" %u"), oBar.GetItemID ( i ) );
            strAll += str;
          }
          strAll += oBar.GetStyle() & WS_VISIBLE ? _T(" shown\n") : _T(" hidden\n");
        }
        return strAll;
    }
};
class StoreFrameHost
{
public:
    StoreFrame *m_p = new StoreFrame;
   ~StoreFrameHost ( )
    {
        if ( m_p->GetSafeHwnd() )
          m_p->DestroyWindow ( );       // and deletes it
        else
          delete m_p;
    }
    StoreFrame& operator * ( ) { return *m_p; }
    StoreFrame* operator-> ( ) { return  m_p; }
};

void RunSettingsStoreSuite()
{
    TF_CASE("settings store: answers as the registry does, 4000 uses")
    {
        PrivateRegistry oRegistry;
        Installed       oInstalled;
        int nBad = 0, nOpen = 0;
        for ( unsigned n = 0; n < 4000; n++ )
        {
          const CString strRegistry = UseReference ( oRegistry, n, n % 3 == 0 );
          const CString strStore    = UseInstalled ( n, n % 3 == 0 );
          nOpen += strRegistry.Find ( _T(";") ) > 0;
          if ( strRegistry != strStore && nBad++ < 5 )
            _tprintf ( _T("use %u\nregistry %s\nstore    %s\n"), n, (LPCTSTR)strRegistry, (LPCTSTR)strStore );
        }
        TF_CHECK(nOpen > 2000);
        TF_CHECK_EQ(nBad, 0);
        // and still does when its settings have been in a body
        P3PmsgItem oBody = NewBody ( );
        TF_CHECK(CP2PmsgSettingsStore_Serialise ( oBody ) > 0);
        TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise ( NewBody() ), 0);
        TF_CHECK(CP2PmsgSettingsStore_Deserialise ( oBody ) > 0);
        for ( unsigned n = 0; n < 1000; n++ )
        {
          if ( UseReference ( oRegistry, n, true ) != UseInstalled ( n, true ) )
            nBad++;
        }
        TF_CHECK_EQ(nBad, 0);
    }

    TF_CASE("settings store: MFC's other overloads, limits and misuse")
    {
        Installed oInstalled;
        {
          CSettingsStoreSP oSP;
          CSettingsStore&  oReg = oSP.Create ( FALSE, FALSE );
          TF_CHECK(!oReg.Write ( _T("n"), 1 ));                            // nothing open
          TF_CHECK(!oReg.Open ( _T("") ) && !oReg.CreateKey ( _T("\\") ));
          TF_CHECK(oReg.CreateKey ( _T("SOFTWARE\\MscsSuiteStore\\App\\") ));
          CStringList oList, oListRead;
          oList.AddTail ( _T("one") );
          oList.AddTail ( _T("two") );
          const CRect oRect ( 1, -2, 3, 4 );
          TF_CHECK(oReg.Write ( _T("list"), oList ) && oReg.Write ( _T("rect"), oRect ));
          CRect oRectRead;
          TF_CHECK(oReg.Read ( _T("list"), oListRead ) && oListRead.GetCount() == 2 && oListRead.GetTail() == _T("two"));
          TF_CHECK(oReg.Read ( _T("rect"), oRectRead ) && oRectRead == oRect);
          TF_CHECK(!oReg.Read ( _T("list"), oRectRead ) || oRectRead != oRect);
          // Limits
          const CString strName ( _T('n'), CP2PmsgSettingsStore_MaxName );
          TF_CHECK(oReg.Write ( strName, 5 ) && !oReg.Write ( strName + _T("n"), 5 ));
          TF_CHECK(oReg.Write ( _T("long"), (LPCTSTR)CString ( _T('t'), CControl_TextMax ) ));
          TF_CHECK(!oReg.Write ( _T("long"), (LPCTSTR)CString ( _T('t'), CControl_TextMax+1 ) ));
          std::vector<BYTE> vBig ( CP2PmsgSettingsStore_MaxBytes + 1, (BYTE)7 );
          TF_CHECK(!oReg.Write ( _T("big"), vBig.data(), (UINT)vBig.size() ));
          TF_CHECK(oReg.Write ( _T("big"), vBig.data(), (UINT)vBig.size()-1 ));
          TF_CHECK(oReg.CreateKey ( CString ( _T('k'), CP2PmsgSettingsStore_MaxPath ) ));
          TF_CHECK(!oReg.CreateKey ( CString ( _T('k'), CP2PmsgSettingsStore_MaxPath+1 ) ));
          // The longest of each goes through a body
          P3PmsgItem oBody = NewBody ( );
          TF_CHECK_EQ(CP2PmsgSettingsStore_Serialise(oBody), 2);
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(NewBody()), 0);
          TF_CHECK(!oReg.Open ( _T("SOFTWARE\\MscsSuiteStore\\App") ));
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(oBody), 2);
          TF_CHECK(oReg.Open ( _T("SOFTWARE\\MscsSuiteStore\\App") ));
          int     nRead = 0;
          CString strRead;
          BYTE   *p = nullptr;
          UINT    n = 0;
          TF_CHECK(oReg.Read ( strName, nRead ) && nRead == 5);
          TF_CHECK(oReg.Read ( _T("long"), strRead ) && strRead.GetLength() == CControl_TextMax);
          TF_CHECK(oReg.Read ( _T("big"), &p, &n ) && n == vBig.size()-1 && memcmp ( p, vBig.data(), n ) == 0);
          delete [] p;
          // Its key is deleted while it is open
          CSettingsStoreSP oOther;
          TF_CHECK(oOther.Create ( FALSE, FALSE ).DeleteKey ( _T("SOFTWARE\\MscsSuiteStore") ));
          TF_CHECK(!oReg.Write ( _T("n"), 1 ) && !oReg.Read ( strName, nRead ));
          TF_CHECK(!oReg.Open ( _T("SOFTWARE\\MscsSuiteStore\\App") ));
        }
        {
          CSettingsStoreSP oSP;
          CSettingsStore&  oReg = oSP.Create ( FALSE, TRUE );               // read only
          TF_CHECK(!oReg.CreateKey ( _T("SOFTWARE\\MscsSuiteStore") ) && !oReg.DeleteKey ( CString ( _T('k'), 1024 ) ));
          TF_CHECK(oReg.Open ( CString ( _T('k'), 1024 ) ) && !oReg.Write ( _T("n"), 1 ) && !oReg.DeleteValue ( _T("n") ));
        }
    }

    TF_CASE("settings store: takes no more than a body can hold")
    {
        // Many small values, then large ones: what was taken always fits
        for ( int nCase = 0; nCase < 4; nCase++ )
        {
          Installed        oInstalled;
          CSettingsStoreSP oSP;
          CSettingsStore&  oReg = oSP.Create ( FALSE, FALSE );
          std::vector<BYTE> vData ( nCase == 2 ? 1000000 : nCase == 3 ? 5000 : 1, (BYTE)9 );
          CString strName;
          int  n     = 0;
          bool bFull = false;
          while ( n < 200000 && !bFull )
          {
            strName.Format ( _T("SOFTWARE\\MscsSuiteStore\\%d"), n / ( nCase == 0 ? 1 : 1000 ) );
            bFull = !oReg.CreateKey ( strName );
            strName.Format ( _T("%d"), n );
            bFull = bFull || !oReg.Write ( strName, vData.data(), (UINT)vData.size() );
            n += !bFull;
          }
          TF_CHECK(bFull && n >= ( nCase == 2 ? 6 : nCase == 3 ? 1000 : 10000 ));
          strName.Format ( _T("%d"), n );
          TF_CHECK(!oReg.Write ( strName, vData.data(), (UINT)vData.size() ));
          P3PmsgItem oBody = NewBody ( );
          const int nKeys = CP2PmsgSettingsStore_Serialise ( oBody );
          TF_CHECK(nKeys > 0);
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(oBody), nKeys);
          // There is room again when something goes
          TF_CHECK(oReg.DeleteKey ( _T("SOFTWARE\\MscsSuiteStore") ));
          TF_CHECK(oReg.CreateKey ( _T("SOFTWARE\\MscsSuiteStore") ) && oReg.Write ( strName, vData.data(), (UINT)vData.size() ));
        }
    }

    TF_CASE("settings store: what is not the program's stays in the registry")
    {
        // Read only, from the user's own registry, as MFC does
        TCHAR szDelay[32] = { };
        DWORD nDelay = sizeof(szDelay);
        TF_CHECK(::RegGetValue ( HKEY_CURRENT_USER, _T("Control Panel\\Desktop"), _T("MenuShowDelay"), RRF_RT_REG_SZ, nullptr, szDelay, &nDelay ) == ERROR_SUCCESS);
        Installed        oInstalled;
        CSettingsStoreSP oSP, oWriter, oMachine;
        CSettingsStore&  oReg = oSP.Create ( FALSE, TRUE );
        CString str;
        for ( int i = 0; i < 2; i++ )
        {
          TF_CHECK(oReg.Open ( _T("Control Panel\\Desktop") ));
          TF_CHECK(oReg.Read ( _T("MenuShowDelay"), str ) && str == szDelay);
          TF_CHECK(!oReg.Open ( _T("SOFTWARE\\MscsSuiteStore") ) && !oReg.Read ( _T("MenuShowDelay"), str ));
        }
        TF_CHECK(!oWriter.Create ( FALSE, FALSE ).Open ( _T("Control Panel\\Desktop") ));
        CSettingsStore& oAll = oMachine.Create ( TRUE, TRUE );
        TF_CHECK(oAll.Open ( _T("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion") ));
        TF_CHECK(oAll.Read ( _T("CurrentBuild"), str ) && !str.IsEmpty());
        P3PmsgItem oBody = NewBody ( );
        TF_CHECK_EQ(CP2PmsgSettingsStore_Serialise(oBody), 0);
    }

    TF_CASE("settings store: a body by hand, replaced and left alone")
    {
        Installed oInstalled;
        P3PmsgItem oKey = KeyEntry ( L"SOFTWARE\\MscsSuiteStore\\App" );
        oKey.r_Desc() += ValueEntry ( L"n",    P3PmsgData((UINT32)0xfffffffe) );
        oKey.r_Desc() += ValueEntry ( L"m",    P3PmsgData((INT32)-2) );
        oKey.r_Desc() += ValueEntry ( L"s",    P3PmsgData(L"text") );
        oKey.r_Desc() += ValueEntry ( L"none", P3PmsgData() );
        oKey.r_Desc() += P3PmsgItem ( L"Value", P3PmsgData(L"default") );
        oKey.r_Desc() += P3PmsgItem ( L"Later", P3PmsgData(L"?") );
        P3PmsgItem oBody = NewBody ( );
        oBody.r_Desc() += oKey;
        oBody.r_Desc() += P3PmsgItem ( L"Later", P3PmsgData(L"?") );
        for ( int i = 0; i < 2; i++ )
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(oBody), 1);
        CSettingsStoreSP oSP;
        CSettingsStore&  oReg = oSP.Create ( FALSE, FALSE );
        TF_CHECK(oReg.Open ( _T("SOFTWARE") ) && oReg.Open ( _T("software\\mscssuitestore\\app") ));
        DWORD   dw = 0;
        int     n  = 0;
        CString str;
        BYTE   *p = nullptr;
        UINT    nBytes = 0;
        TF_CHECK(oReg.Read ( _T("N"), dw ) && dw == 0xfffffffe && oReg.Read ( _T("m"), n ) && n == -2);
        TF_CHECK(oReg.Read ( _T("s"), str ) && str == _T("text"));
        TF_CHECK(oReg.Read ( _T(""), str ) && str == _T("default"));
        TF_CHECK(!oReg.Read ( _T("none"), &p, &nBytes ) && oReg.DeleteValue ( _T("none") ));
        // Written twice, the body is replaced, and gives the same again
        P3PmsgItem oOut = NewBody ( ), oAgain = NewBody ( );
        for ( int i = 0; i < 2; i++ )
        {
          TF_CHECK_EQ(CP2PmsgSettingsStore_Serialise(oOut), 1);
          TF_CHECK_EQ(CControl_ChildCount(oOut), 1);
        }
        // Another body leaves nothing of this one
        P3PmsgItem oOther = NewBody ( );
        oOther.r_Desc() += KeyEntry ( L"SOFTWARE\\Else" );
        TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(oOther), 1);
        TF_CHECK(!oReg.Open ( _T("SOFTWARE\\MscsSuiteStore\\App") ) && oReg.Open ( _T("SOFTWARE\\Else") ));
        // Refused bodies change nothing
        std::vector<P3PmsgItem> vBad;
        auto Bad = [&]( const P3PmsgItem& oItem )
        {
            P3PmsgItem b = NewBody ( );
            b.r_Desc() += KeyEntry ( L"SOFTWARE\\New" );
            b.r_Desc() += oItem;
            vBad.push_back ( b );
        };
        auto BadValue = [&]( const P3PmsgItem& oItem )
        {
            P3PmsgItem k = KeyEntry ( L"SOFTWARE\\K" );
            k.r_Desc() += ValueEntry ( L"a", P3PmsgData((INT32)1) );
            k.r_Desc() += oItem;
            Bad ( k );
        };
        Bad ( KeyEntry ( L"software\\NEW\\" ) );                           // twice
        Bad ( KeyEntry ( L"" ) );
        Bad ( KeyEntry ( L"\\\\" ) );
        Bad ( KeyEntry ( CStringW ( L'k', CP2PmsgSettingsStore_MaxPath+1 ) ) );
        Bad ( P3PmsgItem ( L"Key", P3PmsgData() ) );
        Bad ( P3PmsgItem ( L"Key", P3PmsgData((INT32)1) ) );
        BadValue ( ValueEntry ( L"A", P3PmsgData((INT32)2) ) );            // twice
        BadValue ( ValueEntry ( CStringW ( L'n', CP2PmsgSettingsStore_MaxName+1 ), P3PmsgData((INT32)2) ) );
        BadValue ( ValueEntry ( L"b", P3PmsgData(1.5) ) );
        BadValue ( ValueEntry ( L"b", P3PmsgData((INT64)1 << 40) ) );
        P3PmsgItem oNameless ( L"Value", P3PmsgData((INT32)2) );
        oNameless.r_Attr().DeclareItem ( L"name", P3PmsgData((INT32)2), true );
        BadValue ( oNameless );
        P3PmsgItem oNewer = NewBody ( );
        oNewer.r_Attr().DeclareItem ( L"v", P3PmsgData((INT32)2), true );
        vBad.push_back ( oNewer );
        for ( const P3PmsgItem& b : vBad )
        {
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(b), -1);
          TF_CHECK(oReg.Open ( _T("SOFTWARE\\Else") ) && !oReg.Open ( _T("SOFTWARE\\New") ));
        }
    }

    TF_CASE("settings store: a CWinAppEx program's toolbars, saved and loaded")
    {
        Installed  oInstalled;
        CWinAppEx *pApp = DYNAMIC_DOWNCAST(CWinAppEx, AfxGetApp());
        TF_CHECK(pApp != nullptr);
        if ( pApp )
        {
          LPCTSTR lpszKeyBefore = pApp->m_pszRegistryKey;
          pApp->m_pszRegistryKey = _T("MscsSuiteStore");
          pApp->EnableLoadWindowPlacement ( FALSE );                       // which would show the frame
          CString strDefault, strArranged;
          {
            StoreFrameHost oFrame;
            TF_CHECK(oFrame->Make());
            strDefault = oFrame->Snapshot ( );
            oFrame->m_aTools[1].RemoveButton ( 2 );
            oFrame->m_aTools[1].RemoveButton ( 0 );
            oFrame->DockPane ( &oFrame->m_aTools[1], AFX_IDW_DOCKBAR_LEFT );
            oFrame->ShowPane ( &oFrame->m_aTools[0], FALSE, FALSE, FALSE );
            oFrame->RecalcLayout ( );
            strArranged = oFrame->Snapshot ( );
            TF_CHECK(strArranged != strDefault);
            TF_CHECK(!pApp->IsStateExists ( _T("Test") ));
            TF_CHECK(pApp->SaveState ( &*oFrame, _T("Test") ));
            TF_CHECK(pApp->IsStateExists ( _T("Test") ));
          }
          P3PmsgItem oBody = NewBody ( );
          const int nKeys = CP2PmsgSettingsStore_Serialise ( oBody );
          TF_CHECK(nKeys >= 5);
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(NewBody()), 0);
          {
            StoreFrameHost oFrame;                                         // no settings
            TF_CHECK(oFrame->Make());
            pApp->LoadState ( &*oFrame, _T("Test") );
            TF_CHECK(oFrame->Snapshot() == strDefault);
          }
          TF_CHECK_EQ(CP2PmsgSettingsStore_Deserialise(oBody), nKeys);
          {
            StoreFrameHost oFrame;
            TF_CHECK(oFrame->Make());
            TF_CHECK(pApp->LoadState ( &*oFrame, _T("Test") ));
            const CString strLoaded = oFrame->Snapshot ( );
            TF_CHECK(strLoaded == strArranged);
            if ( strLoaded != strArranged )
              _tprintf ( _T("arranged\n%sloaded\n%s"), (LPCTSTR)strArranged, (LPCTSTR)strLoaded );
          }
          // The program's own values come too, and CleanState clears all
          TF_CHECK(pApp->WriteInt ( _T("mine"), 42 ) && pApp->GetInt ( _T("mine"), 0 ) == 42);
          TF_CHECK(pApp->CleanState ( _T("Test") ) && !pApp->IsStateExists ( _T("Test") ));
          TF_CHECK_EQ(pApp->GetInt ( _T("mine"), 0 ), 0);
          TF_CHECK(!IsInUserRegistry ( _T("SOFTWARE\\MscsSuiteStore") ));
          pApp->m_pszRegistryKey = lpszKeyBefore;
          pApp->EnableLoadWindowPlacement ( TRUE );
        }
    }
}
