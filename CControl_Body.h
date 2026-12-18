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
//  Internal helpers for reading control save/restore bodies
//  NOTES: Not exported and not installed.  Shared by the C*_Ext.cpp files
//         whose _Deserialise reads a body that may have come from another
//         process (FixMe.md, the rules for a pair).
//       : Every reader here only READS: nothing is declared or changed in
//         the body (rule 4), and every type is checked before a value is
//         taken from it (rule 3).
//

#pragma   once
#include "P2Pmsg.h"
#include "CWnd_Ext.h"

//
//  Reads a small integer cell
//  NOTES: Accepts the integer types up to 32 bits, signed or not.  Msgcore's
//         typed accessors (c_int, c_uint) each accept exactly one type and
//         throw on any other, so the value is taken with ReadAnyInt after
//         the type has been checked here.  A UINT32 above INT_MAX does not
//         fit an int and is refused rather than wrapped.
inline bool
CControl_ReadInt ( const P3PmsgData& oData, int& nValue )
{
    switch ( oData.DataType() )
    {
      case VBLockData_INT08:  case VBLockData_UINT08:
      case VBLockData_INT16:  case VBLockData_UINT16:
      case VBLockData_INT32:  case VBLockData_UINT32:
      {
        INT64 iValue    = 0;
        bool  bUnsigned = false;
        if ( !oData.ReadAnyInt ( iValue, bUnsigned ) ||
             iValue < INT_MIN || iValue > INT_MAX       )
          return false;
        nValue = (int)iValue;
        return true;
      }
    }
    return false;
}

//
//  Item data as a body holds it: UINT64, in a 32-bit build too
//  (MsgcoreUiLayouts, "item data"). P3PmsgData(DWORD_PTR) alone gives UINT32
//  there, so the canonical body differed between the two builds.
inline P3PmsgData
CControl_ItemData ( DWORD_PTR dwItemData )
{
    return P3PmsgData ( (UINT64)dwItemData );
}

//
//  Reads an item-data cell as written from a DWORD_PTR
//  NOTES: The writer stores UINT64 in every build (CControl_ItemData), and
//         any integer type a peer chose is accepted, so is a UINT32 that a
//         32-bit MsgcoreMFC before 4.0.2 wrote.
//         A NULL cell reads as 0.  A negative value, or 64-bit data that
//         does not fit this build's DWORD_PTR, is refused.
inline bool
CControl_ReadItemData ( const P3PmsgData& oData, DWORD_PTR& dwItemData )
{
    switch ( oData.DataType() )
    {
      case VBLockData_NULL:
        dwItemData = 0;
        return true;
      case VBLockData_INT08:  case VBLockData_UINT08:
      case VBLockData_INT16:  case VBLockData_UINT16:
      case VBLockData_INT32:  case VBLockData_UINT32:
      case VBLockData_INT64:
      {
        INT64 iValue    = 0;
        bool  bUnsigned = false;
        if ( !oData.ReadAnyInt ( iValue, bUnsigned ) || iValue < 0 ||
             (UINT64)iValue > (UINT64)(DWORD_PTR)~(DWORD_PTR)0      )
          return false;
        dwItemData = (DWORD_PTR)iValue;
        return true;
      }
      case VBLockData_UINT64:
      {
        UINT64 uValue = oData.c_uint64 ( );
        if ( uValue > (UINT64)(DWORD_PTR)~(DWORD_PTR)0 )
          return false;
        dwItemData = (DWORD_PTR)uValue;
        return true;
      }
    }
    return false;
}

//
//  Counts an item's children without creating a Desc it does not have
//  NOTES: r_Desc() on an item with no descendants creates an empty P3PmsgDesc
//         beside it, which Msgcore's debug AssertValid then reports as not
//         sharing the item's heap (P3PmsgObject::AssertCommon).  Reading a
//         body must not leave anything behind in it (rule 4), so ask first.
inline int
CControl_ChildCount ( const P3PmsgItem& oItem )
{
    if ( !oItem.IsDescendant() )
      return 0;
    return (int)oItem.r_Desc().GetCount();
}

//
//  Reads an optional integer attribute of an item
//
//  Returns:     bool
//               Valid flag: false when the attribute is present but is not
//               a small integer.  bPresent says whether it was there at all;
//               when it was not, nValue is left as the caller set it.
inline bool
CControl_ReadAttrInt ( const P3PmsgItem& oItem, LPCWSTR lpszName
                     , int& nValue, bool& bPresent )
{
    bPresent = false;
    if ( !oItem.IsAttributed() )
      return true;
    P3PmsgObject oObj = oItem.r_Attr().SelectObject ( lpszName );
    if ( oObj.IsVoid() )
      return true;
    bPresent = true;
    P3PmsgField oField ( oObj );
    return CControl_ReadInt ( oField.r_data(), nValue );
}

//
//  Checks a body's layout version, attribute @v
//  NOTES: Rule 5.  _Serialise writes @v.  A body without one was written
//         before layouts were versioned and reads as version 1.  A version
//         above nCurrent is a newer layout this build cannot read, and is
//         refused rather than half understood.
inline bool
CControl_CheckLayoutVersion ( const P3PmsgItem& oItem, int nCurrent )
{
    int  nVersion = 1;
    bool bPresent = false;
    if ( !CControl_ReadAttrInt ( oItem, L"v", nVersion, bPresent ) )
      return false;
    return nVersion >= 1 && nVersion <= nCurrent;
}

//
//  Reads a wide-string cell
//  NOTES: Accepts the WSTR types only (c_wstr() throws on any other), and a
//         NULL cell as the empty string.  The length comes from the stored
//         size, never from a terminator the sender may have left out, and
//         stops at the first NUL: no control can show one.
//       : nMaxChars bounds the result.  A longer string is refused, not
//         truncated (rule 3).
inline bool
CControl_ReadWstr ( const P3PmsgData& oData, CString& strValue, int nMaxChars )
{
    const UCHAR uType = oData.DataType ( );
    if ( uType == VBLockData_NULL )
    {
      strValue.Empty ( );
      return true;
    }
    if ( uType < VBLockData_WSTR08 || uType > VBLockData_WSTR32var )
      return false;
    const size_t nUnits = oData.c_size ( ) / sizeof(WCHAR);
    LPCWSTR lpsz = oData.c_wstr ( );
    const size_t nChars = lpsz ? wcsnlen ( lpsz, nUnits ) : 0;
    if ( nChars > (size_t)nMaxChars )
      return false;
    strValue = CString ( lpsz, (int)nChars );
    return true;
}

//
//  An item that stands for an entry of a control: its name is the text
//  NOTES: Msgcore refuses a name of more than 63 characters, and an entry's
//         text can be a path or a sentence.  So a longer text is written in
//         full as attribute text, and the name is its first 63 characters.
//         A text that fits is written as a name alone, as it always was
//       : Throws, as Msgcore does, for a text of more than CControl_TextMax
//         characters, the most one of its wide strings can hold
constexpr int CControl_NameMax = 63;
constexpr int CControl_TextMax = 32767;
inline P3PmsgItem
CControl_TextItem ( const CString& strText, const P3PmsgData& oData )
{
    if ( strText.GetLength() <= CControl_NameMax )
      return P3PmsgItem ( (LPCTSTR)strText, oData );
    // NOTES: Not cut through a surrogate pair
    int nName = CControl_NameMax;
    if ( IS_HIGH_SURROGATE ( strText[nName-1] ) )
      --nName;
    P3PmsgItem oItem ( (LPCTSTR)strText.Left ( nName ), oData );
    oItem.r_Attr().DeclareItem ( L"text", P3PmsgData((LPCTSTR)strText), true );
    return oItem;
}

//
//  Reads the text of an item written by CControl_TextItem
//
//  Returns:     bool
//               Valid flag: false when attribute text is there but is not a
//               wide string of at most CControl_TextMax characters
inline bool
CControl_ReadText ( const P3PmsgItem& oItem, CString& strText )
{
    if ( oItem.IsAttributed() )
    {
      P3PmsgObject oObj = oItem.r_Attr().SelectObject ( L"text" );
      if ( !oObj.IsVoid() )
      {
        P3PmsgField oField ( oObj );
        return CControl_ReadWstr ( oField.r_data(), strText, CControl_TextMax );
      }
    }
    strText = oItem.r_name().c_name();
    return true;
}

//
//  An edit control's text, as children named Text
//  NOTES: One Text, or as many as a text over CControl_TextMax characters
//         needs, in order.  A part never ends inside a surrogate pair
//       : Throws, as Msgcore does, when the body cannot be built
inline void
CControl_WriteTextParts ( P3PmsgItem& oItem, const CString& strText )
{
    const int nLength = strText.GetLength ( );
    int       nAt     = 0;
    do
    {
      int nPart = min ( nLength - nAt, CControl_TextMax );
      if ( nAt + nPart < nLength && IS_HIGH_SURROGATE ( strText[nAt+nPart-1] ) )
        --nPart;
      const CStringW strPart ( strText.Mid ( nAt, nPart ) );
      oItem.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData((LPCWSTR)strPart) );
      nAt += nPart;
    } while ( nAt < nLength );
}

//
//  Reads a text written by CControl_WriteTextParts
//
//  Returns:     bool
//               Valid flag: false when a part is not a wide string or the
//               whole is longer than nMaxChars.  bPresent says whether there
//               was any part; with none the text is empty
inline bool
CControl_ReadTextParts ( const P3PmsgItem& oItem, CString& strText, int nMaxChars, bool& bPresent )
{
    strText.Empty ( );
    bPresent = false;
    const int nCount = CControl_ChildCount ( oItem );
    if ( nCount <= 0 )
      return nCount == 0;
    P3PmsgCurs oCurs ( oItem.r_Desc() );
    for ( int i = 0; i < nCount; i++ )
    {
      if ( !oCurs.Goto ( i ) )
        return false;
      const P3PmsgItem& oPart = oCurs.r_item ( );
      if ( wcscmp ( oPart.r_name().c_name(), L"Text" ) != 0 )
        continue;
      bPresent = true;
      CString strPart;
      if ( !CControl_ReadWstr ( oPart.r_data(), strPart, nMaxChars - strText.GetLength() ) )
        return false;
      strText += strPart;
    }
    return true;
}

//
//  Finds a named child of an item without creating a Desc it does not have
//  NOTES: Returns a void object when there is no such child
inline P3PmsgObject
CControl_FindChild ( const P3PmsgItem& oItem, LPCWSTR lpszName )
{
    if ( !oItem.IsDescendant() )
      return P3PmsgObject ( );
    return oItem.r_Desc().SelectObject ( lpszName );
}

//
//  Writes a body's layout version, attribute @v
inline void
CControl_WriteLayoutVersion ( P3PmsgItem& oItem, int nCurrent )
{
    oItem.r_Attr().DeclareItem ( L"v", P3PmsgData((INT32)nCurrent), true );
}

//
//  Lengths in a body are logical: 1/96 inch (MsgcoreUiLayouts R10)
//  NOTES: _Serialise converts what it captured with CControl_ToLogical, and
//         _Deserialise converts what it parsed, after the body's own range
//         checks, with CControl_ToDevice; capture, apply and roll back stay
//         in device pixels.  Both round to nearest, as MulDiv does.  0 stays
//         0.  A marker such as a last status-bar edge of -1 is the caller's
//         to keep.
//       : uDpi comes from CWnd_LayoutDpi, once per call, for the control
inline int
CControl_ToLogical ( int nDevice, UINT uDpi )
{
    if ( uDpi == CWnd_LayoutDpiLogical || uDpi == 0 )
      return nDevice;
    return ::MulDiv ( nDevice, (int)CWnd_LayoutDpiLogical, (int)uDpi );
}

inline int
CControl_ToDevice ( int nLogical, UINT uDpi )
{
    if ( uDpi == CWnd_LayoutDpiLogical || uDpi == 0 )
      return nLogical;
    return ::MulDiv ( nLogical, (int)uDpi, (int)CWnd_LayoutDpiLogical );
}
