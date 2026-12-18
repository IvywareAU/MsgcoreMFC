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
//  Implementation for CListBox extensions
//

#include "StdAfx.h"
#include "CListBox_Ext.h"
#include "CControl_Body.h"

#include <vector>

namespace
{
    struct Entry
    {
        CString   strText;
        DWORD_PTR dwItemData = 0;
        bool      bSelected  = false;
        bool      bDisabled  = false;
        int       nCheck     = BST_UNCHECKED;
    };
    struct State
    {
        std::vector<Entry> vEntries;
        int                nCaret = -1;
    };

    //
    //  What the control can show
    struct Traits
    {
        bool           bStrings;     // entries are text
        bool           bMultiple;    // any number may be selected
        int            nMaxSel;      // 0, 1, or CListBox_DeserialiseMax
        CCheckListBox *pCheck;       // null for a plain list box
        bool           bThreeState;
        explicit Traits ( CListBox& oCListBox )
        {
            const DWORD dwStyle = oCListBox.GetStyle ( );
            bStrings  = !( dwStyle & ( LBS_OWNERDRAWFIXED | LBS_OWNERDRAWVARIABLE ) ) ||
                         ( dwStyle & LBS_HASSTRINGS ) != 0;
            bMultiple = ( dwStyle & ( LBS_MULTIPLESEL | LBS_EXTENDEDSEL ) ) != 0;
            if ( dwStyle & LBS_NOSEL )
              bMultiple = false;
            nMaxSel   = ( dwStyle & LBS_NOSEL ) ? 0 : bMultiple ? CListBox_DeserialiseMax : 1;
            pCheck    = DYNAMIC_DOWNCAST ( CCheckListBox, &oCListBox );
            // NOTES: The same test CCheckListBox::SetCheck makes
            const UINT nCheckStyle = pCheck ? pCheck->GetCheckStyle ( ) : 0;
            bThreeState = pCheck && nCheckStyle != BS_CHECKBOX && nCheckStyle != BS_AUTOCHECKBOX;
        }
    };

    void
    Capture ( CListBox& oCListBox, const Traits& oTraits, State& oState )
    {
        oState = State ( );
        const int nCount  = oCListBox.GetCount ( );
        const int nCurSel = oTraits.nMaxSel == 1 ? oCListBox.GetCurSel ( ) : -1;
        for ( int i = 0; i < nCount; i++ )
        {
          Entry oEntry;
          oCListBox.GetText ( i, oEntry.strText );
          oEntry.dwItemData = oCListBox.GetItemData ( i );
          oEntry.bSelected  = oTraits.bMultiple ? oCListBox.GetSel ( i ) > 0 : i == nCurSel;
          if ( oTraits.pCheck )
          {
            oEntry.nCheck    = oTraits.pCheck -> GetCheck ( i );
            oEntry.bDisabled = !oTraits.pCheck -> IsEnabled ( i );
          }
          oState.vEntries.push_back ( oEntry );
        }
        // NOTES: An empty box still answers 0
        const int nCaret = oCListBox.GetCaretIndex ( );
        if ( nCaret >= 0 && nCaret < nCount )
          oState.nCaret = nCaret;
    }

    bool
    Apply ( CListBox& oCListBox, const Traits& oTraits, const State& oState )
    {
        oCListBox.ResetContent ( );
        const int nCount = (int)oState.vEntries.size ( );
        for ( int i = 0; i < nCount; i++ )
        {
          const Entry& oEntry = oState.vEntries[i];
          // NOTES: InsertString, unlike AddString, does not sort
          if ( oCListBox.InsertString ( -1, oEntry.strText ) != i       ||
               oCListBox.SetItemData ( i, oEntry.dwItemData ) == LB_ERR    )
            return false;
          if ( oTraits.pCheck )
          {
            if ( oEntry.nCheck != BST_UNCHECKED )
              oTraits.pCheck -> SetCheck ( i, oEntry.nCheck );
            if ( oEntry.bDisabled )
              oTraits.pCheck -> Enable ( i, FALSE );
          }
        }

        // Selection, once every entry is in
        for ( int i = 0; i < nCount; i++ )
          if ( oState.vEntries[i].bSelected )
          {
            if ( ( oTraits.bMultiple ? oCListBox.SetSel ( i, TRUE )
                                     : oCListBox.SetCurSel ( i )   ) == LB_ERR )
              return false;
          }
        if ( oTraits.bMultiple && nCount > 0 )
          oCListBox.SetCaretIndex ( oState.nCaret >= 0 ? oState.nCaret : 0, FALSE );
        return true;
    }

    //
    //  Reads and validates a body
    //  NOTES: Rules 3 and 4 (FixMe.md): every count, type and range is
    //         checked here, and the body is only read
    bool
    Parse ( const P3PmsgItem& oItemList, const Traits& oTraits, State& oState )
    {
        oState = State ( );
        if ( !CControl_CheckLayoutVersion ( oItemList, CListBox_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemList );
        if ( nCount < 0 || nCount > CListBox_DeserialiseMax )
          return false;

        // Entries
        bool bPresent = false;
        if ( nCount > 0 )
        {
          oState.vEntries.reserve ( nCount );
          P3PmsgCurs oCurs ( oItemList.r_Desc() );
          for ( int i = 0; i < nCount; i++ )
          {
            if ( !oCurs.Goto ( i ) )
              return false;
            const P3PmsgItem& oItem = oCurs.r_item ( );
            Entry oEntry;
            int   nSel = 0, nDisabled = 0;
            if ( !CControl_ReadText     ( oItem, oEntry.strText )                  ||
                 !CControl_ReadItemData ( oItem.r_data(), oEntry.dwItemData )      ||
                 !CControl_ReadAttrInt  ( oItem, L"sel", nSel,          bPresent ) ||
                 !CControl_ReadAttrInt  ( oItem, L"chk", oEntry.nCheck, bPresent ) ||
                 !CControl_ReadAttrInt  ( oItem, L"dis", nDisabled,     bPresent )    )
              return false;
            if ( oEntry.nCheck < BST_UNCHECKED || oEntry.nCheck > BST_INDETERMINATE )
              return false;
            if ( !oTraits.pCheck && ( oEntry.nCheck != BST_UNCHECKED || nDisabled ) )
              return false;
            if ( oEntry.nCheck == BST_INDETERMINATE && !oTraits.bThreeState )
              return false;
            oEntry.bSelected = nSel != 0;
            oEntry.bDisabled = nDisabled != 0;
            oState.vEntries.push_back ( oEntry );
          }
        }

        // Selection and caret
        int nCurSel = -1;
        if ( !CControl_ReadAttrInt ( oItemList, L"CurSel", nCurSel,       bPresent ) ||
             !CControl_ReadAttrInt ( oItemList, L"Caret",  oState.nCaret, bPresent )    )
          return false;
        if ( nCurSel       < -1 || nCurSel       >= nCount ||
             oState.nCaret < -1 || oState.nCaret >= nCount    )
          return false;
        if ( nCurSel >= 0 )
          oState.vEntries[nCurSel].bSelected = true;
        int nSelected = 0;
        for ( const Entry& oEntry : oState.vEntries )
          if ( oEntry.bSelected )
            ++nSelected;
        return nSelected <= oTraits.nMaxSel;
    }
}

//
//  Serialises a list box's or check list box's contents
//
//  Parameters:  CListBox& oCListBox
//               Object to be serialised
//
//               P3PmsgItem& oItemList
//               Serialisation item; layout in CListBox_Ext.h.  Its entries
//               are replaced.
//
//  Returns:     int
//               Entries written, or
//               -1 for a box whose entries are not text (nothing written),
//               or when the body could not be built
MsgcoreMFC_EXT int
CListBox_Serialise ( CListBox& oCListBox, P3PmsgItem& oItemList )
{
    if ( !oCListBox.GetSafeHwnd() )
      return -1;
    const Traits oTraits ( oCListBox );
    if ( !oTraits.bStrings )
      return -1;
    State oState;
    Capture ( oCListBox, oTraits, oState );
    try
    {
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemList.IsDescendant() )
        oItemList.r_Desc().Truncate ( );
      int nCurSel = -1;
      for ( size_t i = 0; i < oState.vEntries.size(); i++ )
      {
        const Entry& oEntry = oState.vEntries[i];
        P3PmsgItem oItem = CControl_TextItem ( oEntry.strText, CControl_ItemData(oEntry.dwItemData) );
        if ( oEntry.bSelected && oTraits.bMultiple )
          oItem.r_Attr().DeclareItem ( L"sel", P3PmsgData((INT32)1), true );
        else if ( oEntry.bSelected )
          nCurSel = (int)i;
        if ( oEntry.nCheck != BST_UNCHECKED )
          oItem.r_Attr().DeclareItem ( L"chk", P3PmsgData((INT32)oEntry.nCheck), true );
        if ( oEntry.bDisabled )
          oItem.r_Attr().DeclareItem ( L"dis", P3PmsgData((INT32)1), true );
        oItemList.r_Desc() += oItem;
      }
      oItemList.r_Attr().DeclareItem ( L"CurSel", P3PmsgData((INT32)nCurSel),       true );
      oItemList.r_Attr().DeclareItem ( L"Caret",  P3PmsgData((INT32)oState.nCaret), true );
      CControl_WriteLayoutVersion ( oItemList, CListBox_LayoutVersion );
      return (int)oState.vEntries.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a list box's or check list box's contents
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply the control refuses part way is
//         rolled back.
//
//  Parameters:  CListBox& oCListBox
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemList
//               Serialisation item, as written by CListBox_Serialise
//
//  Returns:     int
//               Entries applied (0 for an empty body), or
//               -1 when refused, and the control left as it was
MsgcoreMFC_EXT int
CListBox_Deserialise ( CListBox& oCListBox, const P3PmsgItem& oItemList )
{
    if ( !oCListBox.GetSafeHwnd() )
      return -1;
    const Traits oTraits ( oCListBox );
    if ( !oTraits.bStrings )
      return -1;
    State oState;
    bool  bValidated = false;
    try
    {
      bValidated = Parse ( oItemList, oTraits, oState );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;

    State oPrevious;
    Capture ( oCListBox, oTraits, oPrevious );
    oCListBox.SetRedraw ( FALSE );
    const bool bApplied = Apply ( oCListBox, oTraits, oState );
    if ( !bApplied )
      Apply ( oCListBox, oTraits, oPrevious );
    oCListBox.SetRedraw ( TRUE );
    oCListBox.Invalidate ( );
    return bApplied ? (int)oState.vEntries.size() : -1;
}
