// Copyright © 2007, 2013, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  Implementation for CListCtrl extensions
//

#include "StdAfx.h"

#include "Msgexception.h"
#include "CListCtrl_ext.h"
#include "CControl_Body.h"
#include <vector>

//
//  Formats item in CListCtrl
//
//
//  Parameters:  CListCtrl& oCListCtrl
//               List control for which cell is to be formatted
//
//               bool bFull
//               Full window copy flag
//
//  Returns:     HTREEITEM
//               Moved item as a copy of hItem
int
CListCtrl_FormatItem ( CListCtrl& oCListCtrl, int nRow, int nColumn
                     , LPCTSTR lpszFormat, ... )
{
    // Introduce the locals
    va_list    ap;
    va_start ( ap, lpszFormat );

    TCHAR szText[2048];
    int nSize = vswprintf_s ( szText, ARRAYSIZE(szText), lpszFormat, ap );
    szText[nSize] = 0;

    return oCListCtrl.SetItemText ( nRow, nColumn, szText );
}

void
CListCtrl_ClearTextAllSubItems ( CListCtrl& oCListCtrl, int nItem )
{
    const int nCols = oCListCtrl.GetHeaderCtrl()->GetItemCount();
    for ( int i = 0; i < nCols; i++ )
      oCListCtrl.SetItemText(nItem, i, L"" );
}

void
CListCtrl_ClearTextSubItem ( CListCtrl& oCListCtrl, int nItem, int nSubItem )
{
    oCListCtrl.SetItemText(nItem, nSubItem, L"" );
}

void
CListCtrl_DeleteAllColumns ( CListCtrl& oCListCtrl )
{
    oCListCtrl.DeleteAllItems();
    const int nCols = oCListCtrl.GetHeaderCtrl()->GetItemCount();
    for ( int i = 0; i < nCols; i++ )
      oCListCtrl.DeleteColumn ( 0 );
}

MsgcoreMFC_EXT void
CListCtrl_DeselectAllItems ( CListCtrl& oCListCtrl )
{
    POSITION pos = oCListCtrl.GetFirstSelectedItemPosition();
    while ( pos )
    {
      const int index = oCListCtrl.GetNextSelectedItem( pos );
      oCListCtrl.SetItemState ( index, 0, /*LVIS_FOCUS |*/ LVIS_SELECTED);
    }
}

//
//  CListCtrl style management
//  NOTES:

DWORD
CListCtrl_GridLines ( CListCtrl& oCListCtrl, BOOL bEoD )
{
    DWORD dwExtendedStyle = oCListCtrl.GetExtendedStyle ( ) ;
    if ( bEoD )
      dwExtendedStyle = oCListCtrl.SetExtendedStyle ( dwExtendedStyle |  LVS_EX_GRIDLINES );
    else
      dwExtendedStyle = oCListCtrl.SetExtendedStyle ( dwExtendedStyle & ~LVS_EX_GRIDLINES );
    return dwExtendedStyle;
}

//
//  Fetches column header label
//
//  Parameters:  CHeaderCtrl *pHeader
//               Header control for which column text is to be retreived
//
//               int nColumn
//               Column, zero based
//
//  Returns:     LPCTSTR
//               Column label
MsgcoreMFC_EXT BOOL
CHeaderCtrl_GetItemText ( CHeaderCtrl *pHeader, int nColumn, CString& strItemText )
{
    TCHAR  lpBuffer[256] = { 0 };

    HDITEM hdi;
    hdi.mask       = HDI_TEXT;
    hdi.pszText    = lpBuffer;
    hdi.cchTextMax = ARRAYSIZE(lpBuffer);

    if ( !pHeader -> GetItem(nColumn, &hdi) )
      return FALSE;
    strItemText =  hdi.pszText;
    return TRUE;
}

//
//  Locates column with designated column key
//
//  Parameters:  CHeaderCtrl *pHeader
//               List control header whose items are to be searched
//
//               DWORD_PTR
//               Item key to be located
//
//   Result:     int
//               Index of located item
//                 0+.. Column index (zero based)
//                -1... Not located
MsgcoreMFC_EXT int
CHeaderCtrl_FindItemLPARAM ( CHeaderCtrl *pHeader, LPARAM lParam )
{
    ASSERT(lParam);
    int    nItems  = pHeader ? pHeader->GetItemCount() : 0;
    HDITEM oHDITEM;
    for ( int nc = 0; nc < nItems; nc++ )
    {
      ZeroMemory ( &oHDITEM, sizeof(oHDITEM) );
      oHDITEM.mask = HDI_LPARAM;
      pHeader -> GetItem ( nc, &oHDITEM );
      if ( oHDITEM.lParam == lParam )
        return nc;
    }
    // Not located
    return -1;
}

//
//  Sets column header LPARAM
//
//  Parameters:  CHeaderCtrl *pHeader
//               Header control header LPARAM is to be set
//
//               LPARAM
//               Value to be set
//
//   Result:     BOOL
//               Result
//                 0.. Failed
//                 ?.. Success
MsgcoreMFC_EXT BOOL
CHeaderCtrl_SetItemLPARAM( CHeaderCtrl *pHeader, int nColm, LPARAM lParam )
{
    HDITEM oHDITEM;
           oHDITEM.mask   = HDI_LPARAM;
           oHDITEM.lParam = lParam;
    const BOOL bResult = pHeader -> SetItem ( nColm, &oHDITEM );
    ASSERT(bResult);
    return bResult;
}

//
//  Generates list control column for each passed P3PmsgItem
//
//  Parameters:  ClistCtrl& oCListCtrl
//               List control in which columns are to be generated
//
//               const P3PmsgItem& oItemColumns
//               P3PmsgItem containing list of columns to be generated
BOOL
CListCtrl_MakeColumns ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemColumns )
{
    P3PmsgCurs oCurs((P3PmsgDesc&)oItemColumns.r_Desc());
    int        nCol = oCListCtrl.GetHeaderCtrl()->GetItemCount();
    for ( int i = 0; oCurs.Goto(i); i++ )
    {
        if ( !oCurs.IsItem() )
          continue;
        CString strName = oCurs.r_item().c_name();
        oCListCtrl.InsertColumn ( nCol, strName, 0, LVSCW_AUTOSIZE_USEHEADER );
        int nWidth = 50;
        switch (oCurs.r_item().r_data().DataType())
        {
          case VBLockData_INT08:  nWidth =  50; break;
          case VBLockData_UINT08: nWidth =  50; break;
          case VBLockData_INT16:  nWidth =  50; break;
          case VBLockData_UINT16: nWidth =  50; break;
          case VBLockData_INT32:  nWidth =  75; break;
          case VBLockData_UINT32: nWidth =  75; break;
          case VBLockData_INT64:  nWidth =  75; break;
          case VBLockData_UINT64: nWidth =  75; break;
          case VBLockData_FLOAT:  nWidth =  75; break;
          case VBLockData_DOUBLE: nWidth =  75; break;
          case VBLockData_BOOL:   nWidth =  75; break;
          case VBLockData_TIME32: nWidth =  75; break;
          case VBLockData_TIME64: nWidth = 125; break;
        }
        //oCListCtrl.SetColumnWidth ( nCol, LVSCW_AUTOSIZE_USEHEADER );
        if ( oCListCtrl.GetColumnWidth(nCol) < nWidth )
          oCListCtrl.SetColumnWidth ( nCol, nWidth );
        nCol++;
    }
    return oCListCtrl.GetHeaderCtrl()->GetItemCount();
}

BOOL
CListCtrl_InsertRow ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemColumns )
{
    P3PmsgItem&   oItemRow = (P3PmsgItem&)oItemColumns;
    CHeaderCtrl  *pHeaderCtrl = oCListCtrl.GetHeaderCtrl();
    CString     strColumnText;
    int           nColumns    = pHeaderCtrl->GetItemCount();
    int           nItems      = 0;
    int           nItem       = oCListCtrl.InsertItem ( oCListCtrl.GetItemCount(), L"" );
    for ( int nSubItem = 0; nSubItem < nColumns; nSubItem++ )
    {
      CHeaderCtrl_GetItemText ( pHeaderCtrl, nSubItem, strColumnText );
      if ( strColumnText.IsEmpty() )
        continue;
      LPCTSTR lpszColumnText = strColumnText;
      P3PmsgItem oItem = oItemRow.r_Desc().SelectObject(lpszColumnText);
      //  The ROW was tested where the ITEM was meant, so a column that the
      //  row does not carry fell through to oItem.r_data() on a void field.
      //  The row is the loop invariant and is never void here, so the guard
      //  could not fire.
      if ( oItem.IsVoid() )
        continue;
      oCListCtrl.SetItemText ( nItem, nSubItem, oItem.r_data().ToString() );
      nItems++;
    }
    return nItems;
}

//
//  Swaps existing CListCtrl items (aka rows)
//
//  Parameters:  ClistCtrl& oCListCtrl
//               List control in which items are to be swapped
//
//               int nItem1
//               Forst item in pair to be swapped
//
//               int nItem2
//               Second item in pair to be swapped
// 
//   Result:     BOOL
//                 TRUE... OK
//                 FALSE.. Failed
BOOL
CListCtrl_SwapItems ( CListCtrl& oCListCtrl, int nItem1, int nItem2)
{
    // Loop for all sub items
    CHeaderCtrl *pHeader = oCListCtrl.GetHeaderCtrl();
    int          nItems  = pHeader ? pHeader->GetItemCount() : 1;
    for ( int i = 0; i < nItems; i++ )
    {
      // Fetch swap item1 details
      LVITEM oItem1;
             oItem1.iItem    =  nItem1;
             oItem1.iSubItem =  i;
             oItem1.mask     = ~0u & ~TVIF_TEXT;
      if ( !oCListCtrl.GetItem(&oItem1) )
        return FALSE;
      // Fetch swap item2 details
      LVITEM oItem2;
             oItem2.iItem    = nItem2;
             oItem2.iSubItem = i;
             oItem2.mask     = ~0u & ~TVIF_TEXT;
      if ( !oCListCtrl.GetItem(&oItem2) )
        return FALSE;
      // Swap attributes
      oItem1.iItem = nItem2;
      if ( !oCListCtrl.SetItem(&oItem1) )
        return FALSE;
      oItem2.iItem = nItem1;
      if ( !oCListCtrl.SetItem(&oItem2) )
        return FALSE;
      // Swap text
      CString strText = oCListCtrl.GetItemText ( nItem1, i );
		  oCListCtrl.SetItemText ( nItem1, i, oCListCtrl.GetItemText(nItem2,i) );
		  oCListCtrl.SetItemText ( nItem2, i, strText );
    }
    return TRUE;
}

///////////////////////////////////////////////////////////////////////////////
//  P2Pmsg - CListCtrl serialisation helpers
//  NOTES: Static function for serialising and deserialising header sizing etc
BOOL
CListCtrl_SerialiseHeader   ( CListCtrl& oCListCtrl, P3PmsgItem& oItemHeader )
{
#define MAX_COLS     512
#define MAX_COLWIDTH 32767             // Widest column a body may set, in pixels
    int iaWidths[MAX_COLS+1];

    // Process all columns
    // NOTES: A list with more than MAX_COLS columns is written as its first
    //        MAX_COLS.  The count was once written unclamped, so the blob
    //        was sized from it and read past the end of iaWidths.
    int nCols = oCListCtrl.GetHeaderCtrl()->GetItemCount();
    if ( nCols < 0 )
      nCols = 0;
    if ( nCols > MAX_COLS )
      nCols = MAX_COLS;
    for ( int i = 0; i < nCols; i++ )
      iaWidths[i+1] = oCListCtrl.GetColumnWidth ( i );
    iaWidths[0] = nCols++;
    oItemHeader.r_data() = P3PmsgData ( (void*)iaWidths,nCols*sizeof(iaWidths[0]) );
    CControl_WriteLayoutVersion ( oItemHeader, CListCtrl_HeaderLayoutVersion );

    // Tidy up, and
    return TRUE;
}

BOOL
CListCtrl_DeserialiseHeader ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemHeader )
{
    // NOTES: The body may have come from another process, so nothing in it
    //        is trusted: the stored column count is checked against the
    //        bytes actually stored, and the blob is copied out rather than
    //        read in place (the payload is not aligned, finding F-S5-3).
    //      : The whole body is validated before any width is applied.  A
    //        body that does not validate leaves the control unchanged.
    //      : Columns the body has and the control does not are ignored, and
    //        columns the control has and the body does not keep their width.
    try
    {
      if ( !CControl_CheckLayoutVersion ( oItemHeader, CListCtrl_HeaderLayoutVersion ) )
        return FALSE;
      const P3PmsgData& oData = oItemHeader.r_data();
      if ( oData.DataType() < VBLockData_BLOB08    ||
           oData.DataType() > VBLockData_BLOB32var    )
        return FALSE;
      int    iaWidths[MAX_COLS+1];
      size_t nBytes = oData.c_vBlobCopy ( iaWidths, sizeof(iaWidths) );
      if ( nBytes < sizeof(iaWidths[0]) || nBytes % sizeof(iaWidths[0]) )
        return FALSE;
      int nStored = (int)(nBytes / sizeof(iaWidths[0])) - 1;
      int nCols   = iaWidths[0];
      if ( nCols < 0 || nCols > nStored )
        return FALSE;
      for ( int i = 0; i < nCols; i++ )
        if ( iaWidths[i+1] < 0 || iaWidths[i+1] > MAX_COLWIDTH )
          return FALSE;

      // Apply
      int nHave = oCListCtrl.GetHeaderCtrl()->GetItemCount();
      for ( int i = 0; i < nCols && i < nHave; i++ )
        oCListCtrl.SetColumnWidth ( i, iaWidths[i+1] );
      return TRUE;
    } catch ( ... ) {}

    // Tidy up, and
    return FALSE;
}

///////////////////////////////////////////////////////////////////////////////
//  P2Pmsg - CListCtrl content serialisation
//  NOTES: Body layout is documented in CListCtrl_Ext.h.  The state is read
//         into CListCtrl_State first, from the control (capture) or from a
//         body (parse), and applied from there, so validation, apply and
//         roll-back share one shape.

struct CListCtrl_Column
{
    CString strText;
    int     nWidth = 0;
    int     nFmt   = LVCFMT_LEFT;
    int     nPos   = -1;
};
struct CListCtrl_Row
{
    CString              strText;
    DWORD_PTR            dwItemData = 0;
    bool                 bSelected  = false;
    std::vector<CString> vSubItems;    // columns 1.., possibly fewer
};
struct CListCtrl_State
{
    std::vector<CListCtrl_Column> vColumns;
    bool                          bOrder = false;   // every column has nPos
    std::vector<CListCtrl_Row>    vRows;
    int                           nFocus = -1;
};

static int
CListCtrl_ColumnCount ( CListCtrl& oCListCtrl )
{
    CHeaderCtrl *pHeader = oCListCtrl.GetHeaderCtrl ( );
    if ( !pHeader || !pHeader->GetSafeHwnd() )
      return 0;
    return pHeader -> GetItemCount ( );
}

static void
CListCtrl_Capture ( CListCtrl& oCListCtrl, CListCtrl_State& oState )
{
    oState = CListCtrl_State ( );

    // Columns
    const int nCols = CListCtrl_ColumnCount ( oCListCtrl );
    for ( int c = 0; c < nCols; c++ )
    {
      TCHAR    szText[1024] = { 0 };
      LVCOLUMN oColumn      = { 0 };
      oColumn.mask       = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
      oColumn.pszText    = szText;
      oColumn.cchTextMax = ARRAYSIZE(szText);
      CListCtrl_Column oCol;
      if ( oCListCtrl.GetColumn ( c, &oColumn ) )
      {
        oCol.strText = szText;
        oCol.nWidth  = oColumn.cx;
        oCol.nFmt    = oColumn.fmt & LVCFMT_JUSTIFYMASK;
      }
      oState.vColumns.push_back ( oCol );
    }
    if ( nCols > 0 )
    {
      std::vector<int> vOrder ( nCols );
      if ( oCListCtrl.GetColumnOrderArray ( vOrder.data(), nCols ) )
      {
        for ( int p = 0; p < nCols; p++ )
          if ( vOrder[p] >= 0 && vOrder[p] < nCols )
            oState.vColumns[vOrder[p]].nPos = p;
        oState.bOrder = true;
        for ( const CListCtrl_Column& oCol : oState.vColumns )
          if ( oCol.nPos < 0 )
            oState.bOrder = false;
      }
    }

    // Rows
    const int nRows = oCListCtrl.GetItemCount ( );
    for ( int r = 0; r < nRows; r++ )
    {
      CListCtrl_Row oRow;
      oRow.strText    = oCListCtrl.GetItemText ( r, 0 );
      oRow.dwItemData = oCListCtrl.GetItemData ( r );
      oRow.bSelected  = ( oCListCtrl.GetItemState(r, LVIS_SELECTED) & LVIS_SELECTED ) != 0;
      for ( int c = 1; c < nCols; c++ )
        oRow.vSubItems.push_back ( oCListCtrl.GetItemText(r, c) );
      oState.vRows.push_back ( oRow );
    }
    oState.nFocus = oCListCtrl.GetNextItem ( -1, LVNI_FOCUSED );
}

static bool
CListCtrl_Apply ( CListCtrl& oCListCtrl, const CListCtrl_State& oState )
{
    // Clear
    oCListCtrl.DeleteAllItems ( );
    while ( CListCtrl_ColumnCount(oCListCtrl) > 0 )
      if ( !oCListCtrl.DeleteColumn ( 0 ) )
        return false;

    // Columns
    const int nCols = (int)oState.vColumns.size();
    for ( int c = 0; c < nCols; c++ )
    {
      const CListCtrl_Column& oCol = oState.vColumns[c];
      if ( oCListCtrl.InsertColumn ( c, oCol.strText, oCol.nFmt, oCol.nWidth ) != c )
        return false;
    }
    if ( oState.bOrder && nCols > 0 )
    {
      std::vector<int> vOrder ( nCols );
      for ( int c = 0; c < nCols; c++ )
        vOrder[oState.vColumns[c].nPos] = c;
      if ( !oCListCtrl.SetColumnOrderArray ( nCols, vOrder.data() ) )
        return false;
    }

    // Rows
    const int nRows = (int)oState.vRows.size();
    for ( int r = 0; r < nRows; r++ )
    {
      const CListCtrl_Row& oRow = oState.vRows[r];
      if ( oCListCtrl.InsertItem ( LVIF_TEXT | LVIF_PARAM, r, oRow.strText
                                 , 0, 0, 0, (LPARAM)oRow.dwItemData ) != r )
        return false;
      for ( int c = 0; c < (int)oRow.vSubItems.size(); c++ )
        if ( !oCListCtrl.SetItemText ( r, c+1, oRow.vSubItems[c] ) )
          return false;
      if ( oRow.bSelected )
        oCListCtrl.SetItemState ( r, LVIS_SELECTED, LVIS_SELECTED );
    }
    if ( oState.nFocus >= 0 )
      oCListCtrl.SetItemState ( oState.nFocus, LVIS_FOCUSED, LVIS_FOCUSED );
    return true;
}

//
//  Reads and validates a body into a CListCtrl_State
//  NOTES: Rules 3 and 4.  Every count, type and range is checked here, and
//         the body is only read.  Fields this layout does not name are
//         ignored (rule 5).
static bool
CListCtrl_Parse ( const P3PmsgItem& oItemList, CListCtrl_State& oState )
{
    oState = CListCtrl_State ( );
    if ( !CControl_CheckLayoutVersion ( oItemList, CListCtrl_LayoutVersion ) )
      return false;

    // Columns
    P3PmsgObject oObjCols;
    if ( oItemList.IsDescendant() )
      oObjCols = oItemList.r_Desc().SelectObject ( L"Columns" );
    if ( !oObjCols.IsVoid() && P3PmsgItem(oObjCols).IsDescendant() )
    {
      P3PmsgItem oCols ( oObjCols );
      const int nCols = CControl_ChildCount ( oCols );
      if ( nCols < 0 || nCols > CListCtrl_DeserialiseMaxColumns )
        return false;
      int nWithPos = 0;
      P3PmsgCurs oCurs ( oCols.r_Desc() );
      for ( int c = 0; c < nCols; c++ )
      {
        if ( !oCurs.Goto(c) )
          return false;
        const P3PmsgItem& oItem = oCurs.r_item ( );
        CListCtrl_Column oCol;
        if ( !CControl_ReadText ( oItem, oCol.strText )        ||
             !CControl_ReadInt ( oItem.r_data(), oCol.nWidth ) ||
             oCol.nWidth < 0 || oCol.nWidth > CListCtrl_DeserialiseMaxWidth )
          return false;
        bool bPresent = false;
        if ( !CControl_ReadAttrInt ( oItem, L"fmt", oCol.nFmt, bPresent ) )
          return false;
        if ( oCol.nFmt != LVCFMT_LEFT  &&
             oCol.nFmt != LVCFMT_RIGHT &&
             oCol.nFmt != LVCFMT_CENTER   )
          return false;
        if ( !CControl_ReadAttrInt ( oItem, L"pos", oCol.nPos, bPresent ) )
          return false;
        if ( bPresent )
        {
          if ( oCol.nPos < 0 || oCol.nPos >= nCols )
            return false;
          nWithPos++;
        }
        else
          oCol.nPos = -1;
        oState.vColumns.push_back ( oCol );
      }

      // Positions: all or none, and a permutation
      if ( nWithPos != 0 && nWithPos != nCols )
        return false;
      if ( nWithPos == nCols && nCols > 0 )
      {
        std::vector<bool> vSeen ( nCols, false );
        for ( const CListCtrl_Column& oCol : oState.vColumns )
        {
          if ( vSeen[oCol.nPos] )
            return false;
          vSeen[oCol.nPos] = true;
        }
        oState.bOrder = true;
      }
    }
    const int nCols = (int)oState.vColumns.size();

    // Rows
    P3PmsgObject oObjRows;
    if ( oItemList.IsDescendant() )
      oObjRows = oItemList.r_Desc().SelectObject ( L"Rows" );
    if ( !oObjRows.IsVoid() && P3PmsgItem(oObjRows).IsDescendant() )
    {
      P3PmsgItem oRows ( oObjRows );
      const int nRows = CControl_ChildCount ( oRows );
      if ( nRows < 0 || nRows > CListCtrl_DeserialiseMaxRows )
        return false;
      oState.vRows.reserve ( nRows );
      P3PmsgCurs oCurs ( oRows.r_Desc() );
      for ( int r = 0; r < nRows; r++ )
      {
        if ( !oCurs.Goto(r) )
          return false;
        const P3PmsgItem& oItem = oCurs.r_item ( );
        CListCtrl_Row oRow;
        if ( !CControl_ReadText     ( oItem, oRow.strText )              ||
             !CControl_ReadItemData ( oItem.r_data(), oRow.dwItemData ) )
          return false;
        int  nSel     = 0;
        bool bPresent = false;
        if ( !CControl_ReadAttrInt ( oItem, L"sel", nSel, bPresent ) )
          return false;
        oRow.bSelected = nSel != 0;
        if ( oItem.IsDescendant() )
        {
          const int nSubs = CControl_ChildCount ( oItem );
          if ( nSubs < 0 || nSubs > ( nCols > 0 ? nCols-1 : 0 ) )
            return false;
          P3PmsgCurs oSubs ( oItem.r_Desc() );
          for ( int c = 0; c < nSubs; c++ )
          {
            if ( !oSubs.Goto(c) )
              return false;
            CString strSub;
            if ( !CControl_ReadText ( oSubs.r_item(), strSub ) )
              return false;
            oRow.vSubItems.push_back ( strSub );
          }
        }
        oState.vRows.push_back ( oRow );
      }
    }

    // Focus
    bool bPresent = false;
    if ( !CControl_ReadAttrInt ( oItemList, L"Focus", oState.nFocus, bPresent ) )
      return false;
    if ( oState.nFocus < -1 || oState.nFocus >= (int)oState.vRows.size() )
      return false;
    return true;
}

//
//  Serialises CListCtrl contents: columns, rows, selection and focus
//
//  Parameters:  CListCtrl& oCListCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemList
//               Serialisation item.  Its Columns and Rows are replaced.
//
//  Returns:     int
//               Rows written, or -1 when the body could not be built (for
//               example a list too large for one message)
int
CListCtrl_Serialise ( CListCtrl& oCListCtrl, P3PmsgItem& oItemList )
{
    CListCtrl_State oState;
    CListCtrl_Capture ( oCListCtrl, oState );
    try
    {
      // Columns
      // NOTES: Columns and Rows are always written, even empty, so a body
      //        always says "no rows" rather than leaving it to absence
      P3PmsgItem oCols ( L"Columns", P3PmsgData() );
      for ( const CListCtrl_Column& oCol : oState.vColumns )
      {
        P3PmsgItem oItem = CControl_TextItem ( oCol.strText, P3PmsgData((INT32)oCol.nWidth) );
        oItem.r_Attr().DeclareItem ( L"fmt", P3PmsgData((INT32)oCol.nFmt), true );
        if ( oState.bOrder )
          oItem.r_Attr().DeclareItem ( L"pos", P3PmsgData((INT32)oCol.nPos), true );
        oCols.r_Desc() += oItem;
      }

      // Rows
      P3PmsgItem oRows ( L"Rows", P3PmsgData() );
      for ( const CListCtrl_Row& oRow : oState.vRows )
      {
        P3PmsgItem oItem = CControl_TextItem ( oRow.strText, P3PmsgData(oRow.dwItemData) );
        if ( oRow.bSelected )
          oItem.r_Attr().DeclareItem ( L"sel", P3PmsgData((INT32)1), true );
        for ( const CString& strSub : oRow.vSubItems )
          oItem.r_Desc() += CControl_TextItem ( strSub, P3PmsgData() );
        oRows.r_Desc() += oItem;
      }

      // Replace
      if ( oItemList.IsDescendant() )
        oItemList.r_Desc().Truncate ( );
      oItemList.r_Desc() += oCols;
      oItemList.r_Desc() += oRows;
      oItemList.r_Attr().DeclareItem ( L"Focus", P3PmsgData((INT32)oState.nFocus), true );
      CControl_WriteLayoutVersion ( oItemList, CListCtrl_LayoutVersion );
      return (int)oState.vRows.size();
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises CListCtrl contents
//  NOTES: The body REPLACES the control's columns and rows: applying the
//         same body twice leaves the same state as applying it once.
//       : The whole body is validated before the control is touched.  A
//         body that does not validate leaves the control as it was, and an
//         apply the control refuses part way is rolled back.
//       : The body is only read.
//
//  Parameters:  CListCtrl& oCListCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemList
//               Serialisation item, as written by CListCtrl_Serialise
//
//  Returns:     int
//               Rows applied, or -1 when the body was rejected and the
//               control left as it was
int
CListCtrl_Deserialise ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemList )
{
    CListCtrl_State oState;
    bool            bValidated = false;
    try
    {
      bValidated = CListCtrl_Parse ( oItemList, oState );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;

    // Apply, restoring the previous state if the control refuses a step
    CListCtrl_State oPrevious;
    CListCtrl_Capture ( oCListCtrl, oPrevious );
    oCListCtrl.SetRedraw ( FALSE );
    bool bApplied = CListCtrl_Apply ( oCListCtrl, oState );
    if ( !bApplied )
      CListCtrl_Apply ( oCListCtrl, oPrevious );
    oCListCtrl.SetRedraw ( TRUE );
    oCListCtrl.Invalidate ( );
    return bApplied ? (int)oState.vRows.size() : -1;
}
