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
        oItemCombo.r_Desc() += CControl_TextItem ( strLBText, CControl_ItemData(oCComboBox.GetItemData(i)) );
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

///////////////////////////////////////////////////////////////////////////////
//  CComboBoxEx serialisation
//  NOTES: Layout in CComboBox_Ext.h
namespace
{
    struct ExEntry
    {
        CString   strText;
        DWORD_PTR dwItemData = 0;
        int       nImage     = -1;     // -1 none, or the program is asked
        int       nSelected  = -1;     // the image while selected
        int       nOverlay   = 0;
        int       nIndent    = 0;
    };
    struct ExState
    {
        std::vector<ExEntry> vEntries;
        int                  nCurSel = -1;
    };
    constexpr int  c_nMaxImage  = 32767;
    constexpr int  c_nMaxIndent = 255;
    constexpr UINT c_uExFields  = CBEIF_TEXT | CBEIF_LPARAM | CBEIF_IMAGE | CBEIF_SELECTEDIMAGE
                                | CBEIF_OVERLAY | CBEIF_INDENT;

    bool
    Ex_Capture ( CComboBoxEx& oCComboBoxEx, ExState& oState )
    {
        oState = ExState ( );
        const int nCount = oCComboBoxEx.GetCount ( );
        std::vector<TCHAR> vText ( 256 );
        for ( int i = 0; i < nCount; i++ )
        {
          COMBOBOXEXITEM oItem = { };
          // NOTES: The control cuts a text to the buffer and does not say
          //        so: the buffer grows until there is room to spare
          for ( ;; )
          {
            oItem            = { };
            oItem.mask       = c_uExFields;
            oItem.iItem      = i;
            oItem.pszText    = vText.data ( );
            oItem.cchTextMax = (int)vText.size ( );
            if ( !oCComboBoxEx.GetItem ( &oItem ) )
              return false;
            if ( !oItem.pszText || _tcsnlen ( oItem.pszText, vText.size() ) < vText.size() - 1 )
              break;
            if ( vText.size() > (size_t)CControl_TextMax + 1 )
              return false;
            vText.assign ( vText.size() * 2, 0 );
          }
          ExEntry oEntry;
          oEntry.strText    = oItem.pszText;
          oEntry.dwItemData = (DWORD_PTR)oItem.lParam;
          oEntry.nImage     = oItem.iImage;
          oEntry.nSelected  = oItem.iSelectedImage;
          oEntry.nOverlay   = oItem.iOverlay;
          oEntry.nIndent    = oItem.iIndent;
          oState.vEntries.push_back ( oEntry );
        }
        oState.nCurSel = oCComboBoxEx.GetCurSel ( );
        return true;
    }
    bool
    Ex_Apply ( CComboBoxEx& oCComboBoxEx, const ExState& oState )
    {
        oCComboBoxEx.ResetContent ( );
        for ( int i = 0; i < (int)oState.vEntries.size(); i++ )
        {
          const ExEntry& oEntry = oState.vEntries[i];
          COMBOBOXEXITEM oItem  = { };
          oItem.mask           = c_uExFields;
          oItem.iItem          = i;
          oItem.pszText        = const_cast<LPTSTR>( (LPCTSTR)oEntry.strText );
          oItem.lParam         = (LPARAM)oEntry.dwItemData;
          oItem.iImage         = oEntry.nImage;
          oItem.iSelectedImage = oEntry.nSelected;
          oItem.iOverlay       = oEntry.nOverlay;
          oItem.iIndent        = oEntry.nIndent;
          if ( oCComboBoxEx.InsertItem ( &oItem ) != i )
            return false;
        }
        oCComboBoxEx.SetCurSel ( oState.nCurSel );
        return oCComboBoxEx.GetCurSel ( ) == oState.nCurSel;
    }

    //
    //  Reads and validates a body; nImages is one past the highest image
    //  NOTES: Rules 3 and 4 (FixMe.md): the body is only read
    bool
    Ex_Parse ( const P3PmsgItem& oItemCombo, int nImages, ExState& oState )
    {
        oState = ExState ( );
        if ( !CControl_CheckLayoutVersion ( oItemCombo, CComboBox_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemCombo );
        if ( nCount < 0 || nCount > CComboBox_DeserialiseMax )
          return false;
        bool bPresent = false;
        if ( nCount > 0 )
        {
          P3PmsgCurs oCurs ( oItemCombo.r_Desc() );
          for ( int i = 0; i < nCount; i++ )
          {
            if ( !oCurs.Goto ( i ) )
              return false;
            const P3PmsgItem& oItem = oCurs.r_item ( );
            ExEntry oEntry;
            if ( !CControl_ReadText     ( oItem, oEntry.strText )                  ||
                 !CControl_ReadItemData ( oItem.r_data(), oEntry.dwItemData )      ||
                 !CControl_ReadAttrInt  ( oItem, L"img",  oEntry.nImage, bPresent )   )
              return false;
            oEntry.nSelected = oEntry.nImage;
            if ( !CControl_ReadAttrInt  ( oItem, L"simg", oEntry.nSelected, bPresent ) ||
                 !CControl_ReadAttrInt  ( oItem, L"ovl",  oEntry.nOverlay,  bPresent ) ||
                 !CControl_ReadAttrInt  ( oItem, L"ind",  oEntry.nIndent,   bPresent )    )
              return false;
            if ( oEntry.nImage    < -1 || oEntry.nImage    >= nImages ||
                 oEntry.nSelected < -1 || oEntry.nSelected >= nImages ||
                 oEntry.nOverlay  <  0 || oEntry.nOverlay  >  15      ||
                 oEntry.nIndent   <  0 || oEntry.nIndent   >  c_nMaxIndent )
              return false;
            oState.vEntries.push_back ( oEntry );
          }
        }
        return CControl_ReadAttrInt ( oItemCombo, L"CurSel", oState.nCurSel, bPresent ) &&
               oState.nCurSel >= -1 && oState.nCurSel < nCount;
    }
}

//
//  Serialises a CComboBoxEx's contents
//
//  Parameters:  CComboBoxEx& oCComboBoxEx
//               Object to be serialised
//
//               P3PmsgItem& oItemCombo
//               Serialisation item.  Its entries are replaced.
//
//  Returns:     int
//               Entries written, or -1 when the body could not be built
MsgcoreMFC_EXT int
CComboBoxEx_Serialise ( CComboBoxEx& oCComboBoxEx, P3PmsgItem& oItemCombo )
{
    if ( !oCComboBoxEx.GetSafeHwnd() )
      return -1;
    try
    {
      ExState oState;
      if ( !Ex_Capture ( oCComboBoxEx, oState ) )
        return -1;
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemCombo.IsDescendant() )
        oItemCombo.r_Desc().Truncate ( );
      for ( const ExEntry& oEntry : oState.vEntries )
      {
        P3PmsgItem oItem = CControl_TextItem ( oEntry.strText, CControl_ItemData(oEntry.dwItemData) );
        if ( oEntry.nImage != -1 )
          oItem.r_Attr().DeclareItem ( L"img",  P3PmsgData((INT32)oEntry.nImage),    true );
        if ( oEntry.nSelected != oEntry.nImage )
          oItem.r_Attr().DeclareItem ( L"simg", P3PmsgData((INT32)oEntry.nSelected), true );
        if ( oEntry.nOverlay )
          oItem.r_Attr().DeclareItem ( L"ovl",  P3PmsgData((INT32)oEntry.nOverlay),  true );
        if ( oEntry.nIndent )
          oItem.r_Attr().DeclareItem ( L"ind",  P3PmsgData((INT32)oEntry.nIndent),   true );
        oItemCombo.r_Desc() += oItem;
      }
      oItemCombo.r_Attr().DeclareItem ( L"CurSel", P3PmsgData((INT32)oState.nCurSel), true );
      CControl_WriteLayoutVersion ( oItemCombo, CComboBox_LayoutVersion );
      return (int)oState.vEntries.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a CComboBoxEx's contents
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply the control refuses part way is
//         rolled back.
//
//  Parameters:  CComboBoxEx& oCComboBoxEx
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemCombo
//               Serialisation item, as written by CComboBoxEx_Serialise or
//               CComboBox_Serialise
//
//  Returns:     int
//               Entries applied (0 for an empty body), or
//               -1 when the body was rejected and the control left as it was
MsgcoreMFC_EXT int
CComboBoxEx_Deserialise ( CComboBoxEx& oCComboBoxEx, const P3PmsgItem& oItemCombo )
{
    if ( !oCComboBoxEx.GetSafeHwnd() )
      return -1;
    ExState          oState, oPrevious;
    bool             bValidated = false;
    const HIMAGELIST hImages    = (HIMAGELIST)oCComboBoxEx.SendMessage ( CBEM_GETIMAGELIST );
    const int        nImages    = hImages ? ::ImageList_GetImageCount ( hImages ) : c_nMaxImage + 1;
    try
    {
      bValidated = Ex_Parse ( oItemCombo, nImages, oState ) && Ex_Capture ( oCComboBoxEx, oPrevious );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;
    oCComboBoxEx.SetRedraw ( FALSE );
    const bool bApplied = Ex_Apply ( oCComboBoxEx, oState );
    if ( !bApplied )
      Ex_Apply ( oCComboBoxEx, oPrevious );
    oCComboBoxEx.SetRedraw ( TRUE );
    oCComboBoxEx.Invalidate ( );
    return bApplied ? (int)oState.vEntries.size() : -1;
}
