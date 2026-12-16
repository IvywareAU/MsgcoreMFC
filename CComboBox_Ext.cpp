// Copyright © 2006, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  Implementation for CComboBox extensions
//

#include "StdAfx.h"
#include "CComboBox_Ext.h"
#include "CControl_Body.h"
#include <vector>

//
//  Fetches text for selected item in CComboBox
//
//  Parameters:  CComboBox oCComboBox
//               Control from which selected text is to be retrieved
//
//  Returns:     CString
//               Selected text
CString
CComboBox_GetCurSelText ( CComboBox& oCComboBox )
{
    CString strSelectedText;
    int idx = oCComboBox.GetCurSel ( );
    if ( idx >= 0 )
      oCComboBox.GetLBText ( idx, strSelectedText );
    return strSelectedText;
}

DWORD_PTR
CComboBox_GetCurSelData ( CComboBox& oCComboBox )
{
    CString strSelectedText;
    int idx = oCComboBox.GetCurSel ( );
    if ( idx >= 0 )
      return oCComboBox.GetItemData ( idx );
    return ~(DWORD_PTR)0;
}

//
//  Inserts item and associated data in CComboBox
//
//  Parameters:  CComboBox oCComboBox
//               Control into which item is to be inserted
//
//  Returns:     int
//               Inserted index as per CComboBox::InsertString()
int
CComboBox_InsertStringData ( CComboBox& oCComboBox
                           , LPCTSTR lpszString, DWORD_PTR dwItemData )
{
    int idx = oCComboBox.InsertString ( -1, lpszString );
    if ( idx >= 0 )
      idx = oCComboBox.SetItemData ( idx, dwItemData );
    return idx;
}

///////////////////////////////////////////////////////////////////////////////
//  CComboBox serialisation 

//
//  Serialises CComboBox contents
//
//  Parameters:  CComboBox& oCComboBox
//               Object to be serialised
//
//               P3PmsgItem& oItemCombo
//               Serialisation item
//
//  Returns:     int
//               Entries serialised, or -1 when the body could not be built
MsgcoreMFC_EXT int
CComboBox_Serialise ( CComboBox& oCComboBox, P3PmsgItem& oItemCombo )
{
    try
    {
      // Drop all existing entries
      // NOTES: Only when there are some: r_Desc() on an item with no
      //        descendants creates an empty Desc that Msgcore's debug checks
      //        then report (refer CControl_ChildCount)
      if ( oItemCombo.IsDescendant() )
        oItemCombo.r_Desc().Truncate ( );
      CString strLBText;
      for ( int i = 0; i < oCComboBox.GetCount(); i++ )
      {
        oCComboBox.GetLBText ( i, strLBText );
        oItemCombo.r_Desc() += CControl_TextItem ( strLBText, P3PmsgData(oCComboBox.GetItemData(i)) );
      }
      // Current selection, and layout version
      // NOTES: Declared with update, so serialising into the same item again
      //        replaces the selection rather than keeping the first one
      P3PmsgData oData((INT32)oCComboBox.GetCurSel());
      oItemCombo.r_Attr().DeclareItem(L"CurSel",oData,true);
      CControl_WriteLayoutVersion ( oItemCombo, CComboBox_LayoutVersion );
      return oCComboBox.GetCount();
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}
//
//  Captures a CComboBox's contents so a failed apply can be undone
struct CComboBox_Entry
{
    CString   strText;
    DWORD_PTR dwItemData;
};
static void
CComboBox_Capture ( CComboBox& oCComboBox
                  , std::vector<CComboBox_Entry>& vEntries, int& nCurSel )
{
    vEntries.clear ( );
    for ( int i = 0; i < oCComboBox.GetCount(); i++ )
    {
      CComboBox_Entry oEntry;
      oCComboBox.GetLBText ( i, oEntry.strText );
      oEntry.dwItemData = oCComboBox.GetItemData ( i );
      vEntries.push_back ( oEntry );
    }
    nCurSel = oCComboBox.GetCurSel ( );
}
static bool
CComboBox_Apply ( CComboBox& oCComboBox
                , const std::vector<CComboBox_Entry>& vEntries, int nCurSel )
{
    oCComboBox.ResetContent ( );
    for ( const CComboBox_Entry& oEntry : vEntries )
      if ( CComboBox_InsertStringData ( oCComboBox, oEntry.strText
                                      , oEntry.dwItemData ) < 0 )
        return false;
    oCComboBox.SetCurSel ( nCurSel );
    return true;
}

//
//  Deserialises CComboBox contents
//  NOTES: The body REPLACES what the control shows: applying the same
//         body twice leaves the same state as applying it once, and a
//         body with no entries clears the control.
//       : The whole body is validated before the control is touched.  A
//         body that does not validate leaves the control as it was.
//       : The body is only read.  Nothing is declared or changed in it,
//         because it may be a message received from another process.
//
//  Parameters:  CComboBox& oCComboBox
//               Object to be deserialised into
//
//               P3PmsgItem& oItemCombo
//               Serialisation item, as written by CComboBox_Serialise
//
//  Returns:     int
//               Entries applied (0 for an empty body), or
//               -1 when the body was rejected and the control left as it was
MsgcoreMFC_EXT int
CComboBox_Deserialise ( CComboBox& oCComboBox, const P3PmsgItem& oItemCombo )
{
    std::vector<CComboBox_Entry> vEntries;
    int                          nCurSel   = -1;
    bool                         bValidated = false;
    try
    {
      // Validate layout version
      if ( !CControl_CheckLayoutVersion ( oItemCombo, CComboBox_LayoutVersion ) )
        return -1;

      // Validate entries
      int nCount = CControl_ChildCount ( oItemCombo );
      if ( nCount < 0 || nCount > CComboBox_DeserialiseMax )
        return -1;
      vEntries.reserve ( nCount );
      if ( nCount > 0 )
      {
        P3PmsgCurs oCurs(oItemCombo.r_Desc());
        for ( int i = 0; i < nCount && oCurs.Goto(i); i++ )
        {
          CComboBox_Entry oEntry;
          const P3PmsgItem& oItem = oCurs.r_item ( );
          if ( !CControl_ReadText     ( oItem, oEntry.strText )              ||
               !CControl_ReadItemData ( oItem.r_data(), oEntry.dwItemData )    )
            return -1;
          vEntries.push_back ( oEntry );
        }
      }
      if ( (int)vEntries.size() != nCount )
        return -1;

      // Validate selection
      // NOTES: Absent means no selection.  Present must name an entry, or
      //        be -1 as CComboBox_Serialise writes for no selection.
      bool bCurSel = false;
      if ( !CControl_ReadAttrInt ( oItemCombo, L"CurSel", nCurSel, bCurSel ) )
        return -1;
      if ( nCurSel < -1 || nCurSel >= nCount )
        return -1;
      bValidated = true;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel

    // Unwound by an exception rather than validated
    if ( !bValidated )
      return -1;

    // Apply, restoring the previous contents if the control refuses an entry
    std::vector<CComboBox_Entry> vPrevious;
    int                          nPrevious = -1;
    CComboBox_Capture ( oCComboBox, vPrevious, nPrevious );
    oCComboBox.SetRedraw ( FALSE );
    bool bApplied = CComboBox_Apply ( oCComboBox, vEntries, nCurSel );
    if ( !bApplied )
      CComboBox_Apply ( oCComboBox, vPrevious, nPrevious );
    oCComboBox.SetRedraw ( TRUE );
    oCComboBox.Invalidate ( );
    return bApplied ? (int)vEntries.size() : -1;
}
