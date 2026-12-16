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
//  Implementation for CHotKeyCtrl extensions
//

#include "StdAfx.h"
#include "CHotKeyCtrl_Ext.h"
#include "CControl_Body.h"

//
//  Serialise and deserialise a hot key control
//  NOTES: Rules 1 to 4 (FixMe.md)
//
//  Parameters:  CHotKeyCtrl& oCHotKey
//               Object to be serialised, or deserialised into
//
//               P3PmsgItem& oItemHotKey
//               Serialisation item; layout in CHotKeyCtrl_Ext.h
//
//  Returns:     BOOL
//               TRUE, or FALSE when the control is not a window, the body
//               could not be built, or it was rejected and the control left
//               as it was
MsgcoreMFC_EXT BOOL
CHotKeyCtrl_Serialise ( CHotKeyCtrl& oCHotKey, P3PmsgItem& oItemHotKey )
{
    if ( !::IsWindow ( oCHotKey.GetSafeHwnd() ) )
      return FALSE;
    const WORD wHotKey = (WORD)oCHotKey.SendMessage ( HKM_GETHOTKEY );
    try
    {
      oItemHotKey.r_Attr().DeclareItem ( L"Key",  P3PmsgData((INT32)LOBYTE(wHotKey)),            true );
      oItemHotKey.r_Attr().DeclareItem ( L"Mods", P3PmsgData((INT32)( HIBYTE(wHotKey) & 0x0F )), true );
      CControl_WriteLayoutVersion ( oItemHotKey, CHotKeyCtrl_LayoutVersion );
      return TRUE;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return FALSE;
}
MsgcoreMFC_EXT BOOL
CHotKeyCtrl_Deserialise ( CHotKeyCtrl& oCHotKey, const P3PmsgItem& oItemHotKey )
{
    if ( !::IsWindow ( oCHotKey.GetSafeHwnd() ) )
      return FALSE;
    int  nKey = 0, nMods = 0;
    bool bValidated = false;
    try
    {
      bool bPresent = false;
      bValidated = CControl_CheckLayoutVersion ( oItemHotKey, CHotKeyCtrl_LayoutVersion ) &&
                   CControl_ReadAttrInt ( oItemHotKey, L"Key",  nKey,  bPresent )         &&
                   CControl_ReadAttrInt ( oItemHotKey, L"Mods", nMods, bPresent )         &&
                   nKey >= 0 && nKey <= 0xFF && nMods >= 0 && nMods <= 0x0F;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return FALSE;
    oCHotKey.SendMessage ( HKM_SETHOTKEY, MAKEWORD(nKey, nMods) );
    return TRUE;
}
