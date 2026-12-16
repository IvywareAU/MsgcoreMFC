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
//  Implementation for CIPAddressCtrl extensions
//

#include "StdAfx.h"
#include "CIPAddressCtrl_Ext.h"
#include "CControl_Body.h"

namespace
{
    //
    //  Reads "a.b.c.d" and nothing else
    //  NOTES: No leading zeros: other readers take them for octal
    bool
    ParseAddress ( const CString& strAddress, DWORD& dwAddress )
    {
        const int nLength = strAddress.GetLength ( );
        int       nAt     = 0;
        dwAddress = 0;
        for ( int nField = 0; nField < 4; nField++ )
        {
          if ( nField && ( nAt >= nLength || strAddress[nAt++] != _T('.') ) )
            return false;
          int nValue = 0, nDigits = 0;
          while ( nAt < nLength && strAddress[nAt] >= _T('0') && strAddress[nAt] <= _T('9') )
          {
            if ( ++nDigits > 3 || ( nDigits > 1 && nValue == 0 ) )
              return false;
            nValue = nValue * 10 + ( strAddress[nAt++] - _T('0') );
          }
          if ( !nDigits || nValue > 255 )
            return false;
          dwAddress = dwAddress << 8 | (DWORD)nValue;
        }
        return nAt == nLength;
    }
}

//
//  Serialise and deserialise an IP address control
//  NOTES: Rules 1 to 4 (FixMe.md)
//
//  Parameters:  CIPAddressCtrl& oCIPAddress
//               Object to be serialised, or deserialised into
//
//               P3PmsgItem& oItemAddress
//               Serialisation item; layout in CIPAddressCtrl_Ext.h
//
//  Returns:     BOOL
//               TRUE, or FALSE when the control is not a window, holds part
//               of an address, the body could not be built, or it was
//               rejected and the control left as it was
MsgcoreMFC_EXT BOOL
CIPAddressCtrl_Serialise ( CIPAddressCtrl& oCIPAddress, P3PmsgItem& oItemAddress )
{
    if ( !::IsWindow ( oCIPAddress.GetSafeHwnd() ) )
      return FALSE;
    DWORD         dwAddress = 0;
    const LRESULT nFields   = oCIPAddress.SendMessage ( IPM_GETADDRESS, 0, (LPARAM)&dwAddress );
    if ( nFields != 0 && nFields != 4 )
      return FALSE;
    CString strAddress;
    if ( nFields == 4 )
      strAddress.Format ( _T("%u.%u.%u.%u"), dwAddress >> 24, dwAddress >> 16 & 0xFF
                        , dwAddress >> 8 & 0xFF, dwAddress & 0xFF );
    try
    {
      oItemAddress.r_Attr().DeclareItem ( L"Address", P3PmsgData((LPCWSTR)strAddress), true );
      CControl_WriteLayoutVersion ( oItemAddress, CIPAddressCtrl_LayoutVersion );
      return TRUE;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return FALSE;
}
MsgcoreMFC_EXT BOOL
CIPAddressCtrl_Deserialise ( CIPAddressCtrl& oCIPAddress, const P3PmsgItem& oItemAddress )
{
    if ( !::IsWindow ( oCIPAddress.GetSafeHwnd() ) )
      return FALSE;
    CString strAddress;
    DWORD   dwAddress  = 0;
    bool    bValidated = false;
    try
    {
      bool bRead = CControl_CheckLayoutVersion ( oItemAddress, CIPAddressCtrl_LayoutVersion );
      if ( bRead && oItemAddress.IsAttributed() )
      {
        P3PmsgObject oObj = oItemAddress.r_Attr().SelectObject ( L"Address" );
        if ( !oObj.IsVoid() )
        {
          P3PmsgField oField ( oObj );
          bRead = CControl_ReadWstr ( oField.r_data(), strAddress, 15 );
        }
      }
      bValidated = bRead;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return FALSE;
    if ( strAddress.IsEmpty() )
    {
      oCIPAddress.ClearAddress ( );
      return TRUE;
    }
    if ( !ParseAddress ( strAddress, dwAddress ) )
      return FALSE;
    // NOTES: The control answers 0 for an address outside the program's
    //        field ranges, but has by then set the fields that were in
    //        range.  So the four edits inside it are kept and put back,
    //        which also restores an address the user has half typed
    HWND    aField[4] = { };
    CString aText[4];
    int     nFields   = 0;
    for ( HWND h = ::GetWindow ( oCIPAddress.m_hWnd, GW_CHILD ); h && nFields < 4; h = ::GetWindow ( h, GW_HWNDNEXT ) )
    {
      TCHAR szText[8] = { 0 };
      ::GetWindowText ( h, szText, ARRAYSIZE(szText) );
      aField[nFields]  = h;
      aText[nFields++] = szText;
    }
    if ( oCIPAddress.SendMessage ( IPM_SETADDRESS, 0, (LPARAM)dwAddress ) != 0 )
      return TRUE;
    for ( int i = 0; i < nFields; i++ )
      ::SetWindowText ( aField[i], aText[i] );
    return FALSE;
}
