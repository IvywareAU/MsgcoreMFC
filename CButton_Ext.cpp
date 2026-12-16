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
//  Implementation for CButton extensions
//

#include "StdAfx.h"
#include "CButton_Ext.h"
#include "CControl_Body.h"

#include <vector>

namespace
{
    //
    //  The button's kind of check state: 0 none, 2 two-state, 3 three-state
    int
    CheckKind ( HWND hButton )
    {
        switch ( (DWORD)::GetWindowLongW ( hButton, GWL_STYLE ) & BS_TYPEMASK )
        {
          case BS_CHECKBOX:     case BS_AUTOCHECKBOX:
          case BS_RADIOBUTTON:  case BS_AUTORADIOBUTTON:
            return 2;
          case BS_3STATE:       case BS_AUTO3STATE:
            return 3;
        }
        return 0;
    }

    bool
    IsRadio ( HWND hButton )
    {
        const DWORD dwType = (DWORD)::GetWindowLongW ( hButton, GWL_STYLE ) & BS_TYPEMASK;
        return dwType == BS_RADIOBUTTON || dwType == BS_AUTORADIOBUTTON;
    }

    //
    //  The group's buttons, in ID order, or empty when it is not a group
    std::vector<HWND>
    RadioGroup ( CWnd& oParent, UINT nFirstID, UINT nLastID )
    {
        std::vector<HWND> vButtons;
        HWND hParent = oParent.GetSafeHwnd ( );
        if ( !hParent || nFirstID > nLastID || nLastID - nFirstID >= (UINT)CButton_RadioGroupMax )
          return vButtons;
        for ( UINT nID = nFirstID; nID <= nLastID; nID++ )
        {
          HWND hButton = ::GetDlgItem ( hParent, (int)nID );
          if ( !hButton || ::GetParent ( hButton ) != hParent || !IsRadio ( hButton ) )
            return std::vector<HWND> ( );
          vButtons.push_back ( hButton );
        }
        return vButtons;
    }
}

//
//  Serialises a check box's or radio button's check state
//
//  Parameters:  CButton& oCButton
//               Object to be serialised
//
//               P3PmsgItem& oItemButton
//               Serialisation item; layout in CButton_Ext.h
//
//  Returns:     int
//               The check state written (0..2), or
//               -1 for a button with no check state (nothing written)
MsgcoreMFC_EXT int
CButton_Serialise ( CButton& oCButton, P3PmsgItem& oItemButton )
{
    HWND hButton = oCButton.GetSafeHwnd ( );
    if ( !hButton || CheckKind ( hButton ) == 0 )
      return -1;
    const int nCheck = (int)::SendMessageW ( hButton, BM_GETCHECK, 0, 0 );
    oItemButton.r_Attr().DeclareItem ( L"Check", P3PmsgData((INT32)nCheck), true );
    CControl_WriteLayoutVersion ( oItemButton, CButton_LayoutVersion );
    return nCheck;
}

//
//  Deserialises a check box's or radio button's check state
//  NOTES: Rules 1 to 4 (FixMe.md).
//
//  Parameters:  CButton& oCButton
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemButton
//               Serialisation item, as written by CButton_Serialise
//
//  Returns:     int
//               The check state applied (0..2), or
//               -1 when refused, and the button left as it was
MsgcoreMFC_EXT int
CButton_Deserialise ( CButton& oCButton, const P3PmsgItem& oItemButton )
{
    HWND hButton = oCButton.GetSafeHwnd ( );
    const int nKind = hButton ? CheckKind ( hButton ) : 0;
    if ( nKind == 0 )
      return -1;
    int nCheck = BST_UNCHECKED;
    try
    {
      if ( !CControl_CheckLayoutVersion ( oItemButton, CButton_LayoutVersion ) )
        return -1;
      bool bPresent = false;
      if ( !CControl_ReadAttrInt ( oItemButton, L"Check", nCheck, bPresent ) )
        return -1;
    }
    catch ( P2Pevent *pEVT )
    {
      if ( pEVT )
        pEVT -> Cancel ( false );
      return -1;
    }
    if ( nCheck < BST_UNCHECKED || nCheck > BST_INDETERMINATE ||
         ( nCheck == BST_INDETERMINATE && nKind != 3 )          )
      return -1;

    ::SendMessageW ( hButton, BM_SETCHECK, (WPARAM)nCheck, 0 );
    return nCheck;
}

//
//  Serialises which radio button of a group is checked
//
//  Parameters:  CWnd& oParent
//               The buttons' parent
//
//               UINT nFirstID, UINT nLastID
//               The group's IDs, every one a radio button
//
//               P3PmsgItem& oItemGroup
//               Serialisation item; layout in CButton_Ext.h
//
//  Returns:     BOOL
//               TRUE, or FALSE when the IDs are not a group (nothing written)
MsgcoreMFC_EXT BOOL
CButton_SerialiseRadioGroup ( CWnd& oParent, UINT nFirstID, UINT nLastID, P3PmsgItem& oItemGroup )
{
    const std::vector<HWND> vButtons = RadioGroup ( oParent, nFirstID, nLastID );
    if ( vButtons.empty() )
      return FALSE;
    int nSel = -1;
    for ( size_t i = 0; i < vButtons.size() && nSel < 0; i++ )
      if ( ::SendMessageW ( vButtons[i], BM_GETCHECK, 0, 0 ) == BST_CHECKED )
        nSel = (int)i;
    oItemGroup.r_Attr().DeclareItem ( L"Count", P3PmsgData((INT32)vButtons.size()), true );
    oItemGroup.r_Attr().DeclareItem ( L"Sel",   P3PmsgData((INT32)nSel),            true );
    CControl_WriteLayoutVersion ( oItemGroup, CButton_LayoutVersion );
    return TRUE;
}

//
//  Deserialises which radio button of a group is checked
//  NOTES: Rules 1 to 4 (FixMe.md).
//
//  Parameters:  CWnd& oParent
//               The buttons' parent
//
//               UINT nFirstID, UINT nLastID
//               The group's IDs, every one a radio button
//
//               const P3PmsgItem& oItemGroup
//               Serialisation item, as written by CButton_SerialiseRadioGroup
//
//  Returns:     BOOL
//               TRUE when applied, or
//               FALSE when the group or the body is refused, and no button
//               changed
MsgcoreMFC_EXT BOOL
CButton_DeserialiseRadioGroup ( CWnd& oParent, UINT nFirstID, UINT nLastID, const P3PmsgItem& oItemGroup )
{
    const std::vector<HWND> vButtons = RadioGroup ( oParent, nFirstID, nLastID );
    if ( vButtons.empty() )
      return FALSE;
    const int nCount = (int)vButtons.size ( );
    int nSel = -1;
    try
    {
      if ( !CControl_CheckLayoutVersion ( oItemGroup, CButton_LayoutVersion ) )
        return FALSE;
      int  nTheirs  = nCount;
      bool bPresent = false;
      if ( !CControl_ReadAttrInt ( oItemGroup, L"Count", nTheirs, bPresent ) || nTheirs != nCount )
        return FALSE;
      if ( !CControl_ReadAttrInt ( oItemGroup, L"Sel", nSel, bPresent ) )
        return FALSE;
    }
    catch ( P2Pevent *pEVT )
    {
      if ( pEVT )
        pEVT -> Cancel ( false );
      return FALSE;
    }
    if ( nSel < -1 || nSel >= nCount )
      return FALSE;

    for ( int i = 0; i < nCount; i++ )
      ::SendMessageW ( vButtons[i], BM_SETCHECK, i == nSel ? BST_CHECKED : BST_UNCHECKED, 0 );
    return TRUE;
}
