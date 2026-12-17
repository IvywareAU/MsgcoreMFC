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
//  Implementation for CP2PmsgSettingsStore
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CP2PmsgSettingsStore.h"
#include "CControl_Body.h"
#include <map>
#include <mutex>
#include <vector>

namespace
{
    struct NoCase                                // as the registry compares
    {
        bool
        operator ( ) ( const CString& a, const CString& b ) const
        {
            return ::CompareStringOrdinal ( a, a.GetLength(), b, b.GetLength(), TRUE ) == CSTR_LESS_THAN;
        }
    };
    enum class Kind { Number, Text, Bytes };
    struct Value
    {
        Kind              eKind   = Kind::Number;
        DWORD             dwValue = 0;
        CString           strValue;
        std::vector<BYTE> vBytes;
    };
    typedef std::map<CString,Value,NoCase>  Values;
    typedef std::map<CString,Values,NoCase> Keys;

    // NOTES: MFC makes a store object for each use, from any UI thread, so
    //        the settings cannot be in the object
    Keys                 g_oKeys;
    std::recursive_mutex g_oLock;
    typedef std::lock_guard<std::recursive_mutex> Locked;

    //
    //  About the bytes of a body, so that there is always one for what is kept
    //  NOTES: 200 for an item was too few, 260 enough (SettingsStoreSuite)
    constexpr size_t nItemCost = 320;            // an item with its attribute
    size_t               g_nCost = 0;            // of g_oKeys
    size_t
    Cost ( const CString& strName, const Value& oValue )
    {
        return nItemCost + sizeof(WCHAR)*( (size_t)strName.GetLength() + oValue.strValue.GetLength() )
                         + oValue.vBytes.size();
    }
    size_t
    Cost ( const CString& strPath, const Values& oValues )
    {
        size_t nCost = nItemCost + sizeof(WCHAR)*strPath.GetLength();
        for ( const auto& oValue : oValues )
          nCost += Cost ( oValue.first, oValue.second );
        return nCost;
    }
    size_t
    Cost ( const Keys& oKeys )
    {
        size_t nCost = 0;
        for ( const auto& oKey : oKeys )
          nCost += Cost ( oKey.first, oKey.second );
        return nCost;
    }

    //
    //  Adds a key, when there is none and it fits
    bool
    AddKey ( const CString& strPath )
    {
        if ( g_oKeys.count ( strPath ) )
          return true;
        const size_t nCost = Cost ( strPath, Values() );
        if ( g_nCost + nCost > (size_t)CP2PmsgSettingsStore_MaxTotal )
          return false;
        g_oKeys.emplace ( strPath, Values() );
        g_nCost += nCost;
        return true;
    }

    //
    //  A path without leading, trailing and doubled backslashes
    //  NOTES: Empty when it is no path to a key, or too long
    CString
    CleanPath ( LPCTSTR lpszPath )
    {
        CString strPath;
        if ( !lpszPath || _tcsnlen ( lpszPath, 2*CP2PmsgSettingsStore_MaxPath ) >= 2*CP2PmsgSettingsStore_MaxPath )
          return strPath;
        for ( LPCTSTR lpsz = lpszPath; *lpsz; lpsz++ )
          if ( *lpsz != _T('\\') || ( !strPath.IsEmpty() && strPath[strPath.GetLength()-1] != _T('\\') ) )
            strPath += *lpsz;
        strPath.TrimRight ( _T('\\') );
        if ( strPath.GetLength() > CP2PmsgSettingsStore_MaxPath )
          strPath.Empty ( );
        return strPath;
    }

    bool
    IsBelow ( const CString& strPath, const CString& strParent )
    {
        const int nParent = strParent.GetLength ( );
        return strPath.GetLength() > nParent && strPath[nParent] == _T('\\') &&
               ::CompareStringOrdinal ( strPath, nParent, strParent, nParent, TRUE ) == CSTR_EQUAL;
    }

    //
    //  The first key below a path, which need not be there itself
    //  NOTES: They are together in the map: all begin with the path and '\'
    Keys::iterator
    FirstBelow ( const CString& strPath )
    {
        const auto it = g_oKeys.lower_bound ( strPath + _T('\\') );
        return it != g_oKeys.end() && IsBelow ( it->first, strPath ) ? it : g_oKeys.end ( );
    }

    bool
    KeyExists ( const CString& strPath )
    {
        return !strPath.IsEmpty() &&
               ( g_oKeys.count ( strPath ) || FirstBelow ( strPath ) != g_oKeys.end() );
    }

    const Value*
    FindValue ( const CString& strPath, LPCTSTR lpszName, Kind eKind )
    {
        const auto itKey = g_oKeys.find ( strPath );
        if ( strPath.IsEmpty() || itKey == g_oKeys.end() )
          return nullptr;
        const auto itValue = itKey->second.find ( CString ( lpszName ) );
        return itValue != itKey->second.end() && itValue->second.eKind == eKind ? &itValue->second : nullptr;
    }

    bool
    ReadValue ( const P3PmsgData& oData, Value& oValue )
    {
        const UCHAR uType = oData.DataType ( );
        if ( uType == VBLockData_NULL )
        {
          oValue.eKind = Kind::Bytes;
          return true;
        }
        if ( uType >= VBLockData_WSTR08 && uType <= VBLockData_WSTR32var )
        {
          oValue.eKind = Kind::Text;
          return CControl_ReadWstr ( oData, oValue.strValue, CControl_TextMax );
        }
        if ( uType >= VBLockData_BLOB08 && uType <= VBLockData_BLOB32var )
        {
          oValue.eKind = Kind::Bytes;
          const size_t nSize = oData.c_size ( );
          if ( nSize > (size_t)CP2PmsgSettingsStore_MaxBytes )
            return false;
          oValue.vBytes.resize ( nSize );
          return nSize == 0 || oData.c_vBlobCopy ( oValue.vBytes.data(), nSize ) == nSize;
        }
        INT64 iValue    = 0;
        bool  bUnsigned = false;
        switch ( uType )
        {
          case VBLockData_INT08:  case VBLockData_UINT08:
          case VBLockData_INT16:  case VBLockData_UINT16:
          case VBLockData_INT32:  case VBLockData_UINT32:
            if ( !oData.ReadAnyInt ( iValue, bUnsigned ) )
              return false;
            oValue.dwValue = (DWORD)iValue;
            return true;
        }
        return false;
    }

    bool
    ParseKey ( const P3PmsgItem& oItem, Keys& oKeys )
    {
        const UCHAR uType = oItem.r_data().DataType ( );
        CString strPath;
        if ( uType < VBLockData_WSTR08 || uType > VBLockData_WSTR32var ||
             !CControl_ReadWstr ( oItem.r_data(), strPath, CP2PmsgSettingsStore_MaxPath ) )
          return false;
        strPath = CleanPath ( strPath );
        if ( strPath.IsEmpty() )
          return false;
        const auto oKey = oKeys.emplace ( strPath, Values() );
        if ( !oKey.second )
          return false;
        Values&   oValues = oKey.first->second;
        const int nCount  = CControl_ChildCount ( oItem );
        if ( nCount <= 0 )
          return nCount == 0;
        P3PmsgCurs oCurs ( oItem.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          if ( !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oChild = oCurs.r_item ( );
          if ( wcscmp ( oChild.r_name().c_name(), L"Value" ) != 0 )
            continue;
          CString strName;
          if ( oChild.IsAttributed() )
          {
            P3PmsgObject oObj = oChild.r_Attr().SelectObject ( L"name" );
            if ( !oObj.IsVoid() )
            {
              P3PmsgField oField ( oObj );
              if ( !CControl_ReadWstr ( oField.r_data(), strName, CP2PmsgSettingsStore_MaxName ) )
                return false;
            }
          }
          Value oValue;
          if ( !ReadValue ( oChild.r_data(), oValue ) ||
               !oValues.emplace ( strName, std::move ( oValue ) ).second )
            return false;
        }
        return true;
    }

    bool
    Parse ( const P3PmsgItem& oItemSettings, Keys& oKeys )
    {
        if ( !CControl_CheckLayoutVersion ( oItemSettings, CP2PmsgSettingsStore_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemSettings );
        if ( nCount <= 0 )
          return nCount == 0;
        P3PmsgCurs oCurs ( oItemSettings.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          if ( !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oItem = oCurs.r_item ( );
          if ( wcscmp ( oItem.r_name().c_name(), L"Key" ) == 0 && !ParseKey ( oItem, oKeys ) )
            return false;
        }
        return true;
    }

    P3PmsgData
    ValueData ( const Value& oValue )
    {
        switch ( oValue.eKind )
        {
          case Kind::Number:
            return P3PmsgData ( (UINT32)oValue.dwValue );
          case Kind::Text:
            return P3PmsgData ( (LPCWSTR)CStringW ( oValue.strValue ) );
        }
        if ( oValue.vBytes.empty() )
          return P3PmsgData ( );
        return P3PmsgData ( oValue.vBytes.data(), oValue.vBytes.size(), VBLockData_BLOB32 );
    }
}

//
//  MFC's settings store, with the settings kept here
//  NOTES: The overloads not overridden (int, CRect, CObject) go through these
//       : What stays in the registry is left to the base class: a store for
//         the machine (bAdmin), and the key a read-only store has opened under
//         Control Panel, which is Windows' and not the program's
class CP2PmsgSettingsStore : public CSettingsStore
{
      DECLARE_DYNCREATE(CP2PmsgSettingsStore)

    public:
      using CSettingsStore::Read;
      using CSettingsStore::Write;

      BOOL
        CreateKey   ( LPCTSTR lpszPath ) override;
      BOOL
        Open        ( LPCTSTR lpszPath ) override;
      void
        Close       ( ) override;
      BOOL
        DeleteValue ( LPCTSTR lpszValue ) override;
      BOOL
        DeleteKey   ( LPCTSTR lpszPath, BOOL bAdmin = FALSE ) override;
      BOOL
        Write       ( LPCTSTR lpszValueName, DWORD dwVal ) override;
      BOOL
        Write       ( LPCTSTR lpszValueName, LPCTSTR lpszVal ) override;
      BOOL
        Write       ( LPCTSTR lpszValueName, LPBYTE pData, UINT nBytes ) override;
      BOOL
        Read        ( LPCTSTR lpszValueName, DWORD& dwValue ) override;
      BOOL
        Read        ( LPCTSTR lpszValueName, CString& strValue ) override;
      BOOL
        Read        ( LPCTSTR lpszValueName, BYTE** ppData, UINT* pcbData ) override;

    protected:
      bool
        InRegistry  ( ) const { return m_bAdmin || m_bWindows; }
      BOOL
        Store       ( LPCTSTR lpszValueName, Value&& oValue );

      CString m_strKey;                          // the key open, or empty
      bool    m_bWindows = false;                // one of Windows' is open
};
IMPLEMENT_DYNCREATE(CP2PmsgSettingsStore, CSettingsStore)

BOOL
CP2PmsgSettingsStore::CreateKey ( LPCTSTR lpszPath )
{
    if ( m_bAdmin )
      return CSettingsStore::CreateKey ( lpszPath );
    Close ( );
    if ( m_bReadOnly )
      return FALSE;
    const CString strPath = CleanPath ( lpszPath );
    if ( strPath.IsEmpty() )
      return FALSE;
    Locked oLocked ( g_oLock );
    // NOTES: With its parents, which stay when it is deleted
    for ( int nEnd = strPath.Find ( _T('\\') ); nEnd > 0; nEnd = strPath.Find ( _T('\\'), nEnd+1 ) )
      if ( !AddKey ( strPath.Left ( nEnd ) ) )
        return FALSE;
    if ( !AddKey ( strPath ) )
      return FALSE;
    m_strKey = strPath;
    return TRUE;
}

BOOL
CP2PmsgSettingsStore::Open ( LPCTSTR lpszPath )
{
    if ( m_bAdmin )
      return CSettingsStore::Open ( lpszPath );
    Close ( );
    const CString strPath = CleanPath ( lpszPath );
    if ( m_bReadOnly && IsBelow ( strPath, CString ( _T("Control Panel") ) ) )
    {
      m_bWindows = CSettingsStore::Open ( lpszPath ) != FALSE;
      return m_bWindows;
    }
    Locked oLocked ( g_oLock );
    if ( !KeyExists ( strPath ) )
      return FALSE;
    m_strKey = strPath;
    return TRUE;
}

void
CP2PmsgSettingsStore::Close ( )
{
    m_strKey.Empty ( );
    if ( !InRegistry() )
      return;
    CSettingsStore::Close ( );
    // NOTES: As it was made: Open is from there
    if ( m_bWindows )
      m_reg.m_hKey = HKEY_CURRENT_USER;
    m_bWindows = false;
}

BOOL
CP2PmsgSettingsStore::DeleteValue ( LPCTSTR lpszValue )
{
    if ( InRegistry() )
      return CSettingsStore::DeleteValue ( lpszValue );
    Locked oLocked ( g_oLock );
    const auto it = g_oKeys.find ( m_strKey );
    if ( m_bReadOnly || m_strKey.IsEmpty() || it == g_oKeys.end() )
      return FALSE;
    const auto itValue = it->second.find ( CString ( lpszValue ) );
    if ( itValue == it->second.end() )
      return FALSE;
    g_nCost -= Cost ( itValue->first, itValue->second );
    it->second.erase ( itValue );
    return TRUE;
}

//
//  Deletes a key and all below it
//  NOTES: FALSE when there is none: MFC deletes its tear-off menus by number
//         until that happens
BOOL
CP2PmsgSettingsStore::DeleteKey ( LPCTSTR lpszPath, BOOL bAdmin )
{
    if ( bAdmin )
      return CSettingsStore::DeleteKey ( lpszPath, bAdmin );
    if ( m_bReadOnly )
      return FALSE;
    Close ( );
    const CString strPath = CleanPath ( lpszPath );
    if ( strPath.IsEmpty() )
      return FALSE;
    Locked oLocked ( g_oLock );
    bool bDeleted = g_oKeys.erase ( strPath ) != 0;
    for ( auto it = FirstBelow ( strPath ); it != g_oKeys.end() && IsBelow ( it->first, strPath ); )
    {
      it = g_oKeys.erase ( it );
      bDeleted = true;
    }
    g_nCost = Cost ( g_oKeys );
    return bDeleted;
}

BOOL
CP2PmsgSettingsStore::Store ( LPCTSTR lpszValueName, Value&& oValue )
{
    const CString strName ( lpszValueName );     // NULL is the default value
    if ( m_bReadOnly || strName.GetLength() > CP2PmsgSettingsStore_MaxName )
      return FALSE;
    Locked oLocked ( g_oLock );
    if ( !KeyExists ( m_strKey ) || !AddKey ( m_strKey ) )   // deleted since, or none open
      return FALSE;
    Values&      oValues = g_oKeys[m_strKey];
    const auto   it      = oValues.find ( strName );
    const size_t nOld    = it == oValues.end() ? 0 : Cost ( it->first, it->second );
    const size_t nNew    = Cost ( strName, oValue );
    if ( nNew > nOld && g_nCost - nOld + nNew > (size_t)CP2PmsgSettingsStore_MaxTotal )
      return FALSE;
    oValues.insert_or_assign ( strName, std::move ( oValue ) );
    g_nCost = g_nCost - nOld + nNew;
    return TRUE;
}

BOOL
CP2PmsgSettingsStore::Write ( LPCTSTR lpszValueName, DWORD dwVal )
{
    if ( InRegistry() )
      return CSettingsStore::Write ( lpszValueName, dwVal );
    Value oValue;
    oValue.dwValue = dwVal;
    return Store ( lpszValueName, std::move ( oValue ) );
}

BOOL
CP2PmsgSettingsStore::Write ( LPCTSTR lpszValueName, LPCTSTR lpszVal )
{
    if ( InRegistry() )
      return CSettingsStore::Write ( lpszValueName, lpszVal );
    if ( !lpszVal || _tcsnlen ( lpszVal, CControl_TextMax+1 ) > (size_t)CControl_TextMax )
      return FALSE;
    Value oValue;
    oValue.eKind    = Kind::Text;
    oValue.strValue = lpszVal;
    return Store ( lpszValueName, std::move ( oValue ) );
}

BOOL
CP2PmsgSettingsStore::Write ( LPCTSTR lpszValueName, LPBYTE pData, UINT nBytes )
{
    if ( InRegistry() )
      return CSettingsStore::Write ( lpszValueName, pData, nBytes );
    if ( ( !pData && nBytes != 0 ) || nBytes > (UINT)CP2PmsgSettingsStore_MaxBytes )
      return FALSE;
    Value oValue;
    oValue.eKind = Kind::Bytes;
    try
    {
      oValue.vBytes.assign ( pData, pData + nBytes );
    }
    catch ( const std::bad_alloc& )
    {
      return FALSE;
    }
    return Store ( lpszValueName, std::move ( oValue ) );
}

BOOL
CP2PmsgSettingsStore::Read ( LPCTSTR lpszValueName, DWORD& dwValue )
{
    if ( InRegistry() )
      return CSettingsStore::Read ( lpszValueName, dwValue );
    Locked oLocked ( g_oLock );
    const Value* pValue = FindValue ( m_strKey, lpszValueName, Kind::Number );
    if ( pValue )
      dwValue = pValue->dwValue;
    return pValue != nullptr;
}

BOOL
CP2PmsgSettingsStore::Read ( LPCTSTR lpszValueName, CString& strValue )
{
    if ( InRegistry() )
      return CSettingsStore::Read ( lpszValueName, strValue );
    strValue.Empty ( );
    Locked oLocked ( g_oLock );
    const Value* pValue = FindValue ( m_strKey, lpszValueName, Kind::Text );
    if ( pValue )
      strValue = pValue->strValue;
    return pValue != nullptr;
}

//
//  NOTES: The caller deletes *ppData.  No bytes is FALSE, as from the
//         registry: MFC's callers take TRUE to mean there is data
BOOL
CP2PmsgSettingsStore::Read ( LPCTSTR lpszValueName, BYTE** ppData, UINT* pcbData )
{
    if ( InRegistry() )
      return CSettingsStore::Read ( lpszValueName, ppData, pcbData );
    ENSURE(ppData != NULL && pcbData != NULL);
    *ppData  = nullptr;
    *pcbData = 0;
    Locked oLocked ( g_oLock );
    const Value* pValue = FindValue ( m_strKey, lpszValueName, Kind::Bytes );
    if ( !pValue || pValue->vBytes.empty() )
      return FALSE;
    *ppData  = new BYTE [pValue->vBytes.size()];
    *pcbData = (UINT)pValue->vBytes.size ( );
    memcpy ( *ppData, pValue->vBytes.data(), pValue->vBytes.size() );
    return TRUE;
}

//
//  Makes this the store MFC creates, or MFC's own again
//
//  Parameters:  BOOL bInstall
//               FALSE for the registry
//
//  Returns:     BOOL
//               Valid flag
MsgcoreMFC_EXT BOOL
CP2PmsgSettingsStore_Install ( BOOL bInstall )
{
    return CSettingsStoreSP::SetRuntimeClass ( bInstall ? RUNTIME_CLASS(CP2PmsgSettingsStore) : nullptr );
}

//
//  Serialises all settings kept
//
//  Parameters:  P3PmsgItem& oItemSettings
//               Serialisation item; layout in CP2PmsgSettingsStore.h.  Its
//               entries are replaced
//
//  Returns:     int
//               Keys written, or
//               -1 when the body could not be built
MsgcoreMFC_EXT int
CP2PmsgSettingsStore_Serialise ( P3PmsgItem& oItemSettings )
{
    try
    {
      Locked oLocked ( g_oLock );
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemSettings.IsDescendant() )
        oItemSettings.r_Desc().Truncate ( );
      int nKeys = 0;
      for ( const auto& oKey : g_oKeys )
      {
        // NOTES: A parent with no values is implied by what is below it
        if ( oKey.second.empty() && FirstBelow ( oKey.first ) != g_oKeys.end() )
          continue;
        nKeys++;
        P3PmsgItem oItem ( L"Key", P3PmsgData((LPCWSTR)CStringW ( oKey.first )) );
        for ( const auto& oValue : oKey.second )
        {
          P3PmsgItem oItemValue ( L"Value", ValueData ( oValue.second ) );
          if ( !oValue.first.IsEmpty() )
            oItemValue.r_Attr().DeclareItem ( L"name", P3PmsgData((LPCWSTR)CStringW ( oValue.first )), true );
          oItem.r_Desc() += oItemValue;
        }
        oItemSettings.r_Desc() += oItem;
      }
      CControl_WriteLayoutVersion ( oItemSettings, CP2PmsgSettingsStore_LayoutVersion );
      return nKeys;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Replaces all settings kept
//
//  Parameters:  const P3PmsgItem& oItemSettings
//               Serialisation item, as written by CP2PmsgSettingsStore_Serialise
//
//  Returns:     int
//               Keys in the body, or
//               -1 when it is rejected, and the settings left as they were
MsgcoreMFC_EXT int
CP2PmsgSettingsStore_Deserialise ( const P3PmsgItem& oItemSettings )
{
    try
    {
      Keys oKeys;
      if ( !Parse ( oItemSettings, oKeys ) )
        return -1;
      const int nKeys = (int)oKeys.size ( );
      Locked oLocked ( g_oLock );
      g_oKeys.swap ( oKeys );
      g_nCost = Cost ( g_oKeys );
      return nKeys;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}
