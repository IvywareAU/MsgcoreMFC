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
//  Implementation for CHeaderCtrl extensions
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CHeaderCtrl_Ext.h"
#include "CControl_Body.h"
#include <vector>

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

namespace
{
    struct Layout
    {
        std::vector<int> vWidths;
        std::vector<int> vOrder;       // empty when not known
        std::vector<int> vSort;        // the same
    };

    bool
    Capture ( CHeaderCtrl& oCHeaderCtrl, Layout& oLayout )
    {
        oLayout = Layout ( );
        const int nCount = oCHeaderCtrl.GetItemCount ( );
        if ( nCount < 0 )
          return false;
        for ( int i = 0; i < nCount; i++ )
        {
          HDITEM oItem = { };
          oItem.mask   = HDI_WIDTH | HDI_FORMAT;
          if ( !oCHeaderCtrl.GetItem ( i, &oItem ) )
            return false;
          oLayout.vWidths.push_back ( oItem.cxy );
          oLayout.vSort.push_back ( (oItem.fmt & HDF_SORTUP)   ?  1 :
                                    (oItem.fmt & HDF_SORTDOWN) ? -1 : 0 );
        }
        oLayout.vOrder.resize ( nCount );
        return nCount == 0 || oCHeaderCtrl.GetOrderArray ( oLayout.vOrder.data(), nCount );
    }

    //
    //  Applies what the layout has, changing only what differs
    bool
    Apply ( CHeaderCtrl& oCHeaderCtrl, const Layout& oLayout, const Layout& oNow )
    {
        const size_t nHave = oNow.vWidths.size ( );
        const bool   bSame = oLayout.vWidths.size() == nHave;
        for ( size_t i = 0; i < oLayout.vWidths.size() && i < nHave; i++ )
        {
          HDITEM oItem = { };
          if ( oLayout.vWidths[i] != oNow.vWidths[i] )
          {
            oItem.mask = HDI_WIDTH;
            oItem.cxy  = oLayout.vWidths[i];
            if ( !oCHeaderCtrl.SetItem ( (int)i, &oItem ) )
              return false;
          }
          if ( bSame && !oLayout.vSort.empty() && oLayout.vSort[i] != oNow.vSort[i] )
          {
            oItem.mask = HDI_FORMAT;
            if ( !oCHeaderCtrl.GetItem ( (int)i, &oItem ) )
              return false;
            oItem.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
            if ( oLayout.vSort[i] )
              oItem.fmt |= oLayout.vSort[i] > 0 ? HDF_SORTUP : HDF_SORTDOWN;
            if ( !oCHeaderCtrl.SetItem ( (int)i, &oItem ) )
              return false;
          }
        }
        if ( bSame && !oLayout.vOrder.empty() && oLayout.vOrder != oNow.vOrder )
          return oCHeaderCtrl.SetOrderArray ( (int)nHave, const_cast<int*>(oLayout.vOrder.data()) ) != FALSE;
        return true;
    }

    //
    //  Reads an optional attribute of exactly nCount ints
    //
    //  Returns:     bool
    //               Valid flag.  vInts is left empty when it is absent
    bool
    ReadInts ( const P3PmsgItem& oItem, LPCWSTR lpszName, size_t nCount, std::vector<int>& vInts )
    {
        vInts.clear ( );
        if ( !oItem.IsAttributed() )
          return true;
        P3PmsgObject oObj = oItem.r_Attr().SelectObject ( lpszName );
        if ( oObj.IsVoid() )
          return true;
        P3PmsgField oField ( oObj );
        const P3PmsgData& oData = oField.r_data ( );
        if ( oData.DataType() < VBLockData_BLOB08 || oData.DataType() > VBLockData_BLOB32var )
          return false;
        // NOTES: One more than expected, so that a longer blob is seen
        std::vector<int> vRead ( nCount + 1 );
        if ( oData.c_vBlobCopy ( vRead.data(), vRead.size()*sizeof(int) ) != nCount*sizeof(int) )
          return false;
        vRead.pop_back ( );
        vInts = vRead;
        return true;
    }

    //
    //  Reads and validates a body
    //  NOTES: Rules 3 and 4 (FixMe.md).  The body may have come from another
    //         process: the stored count is checked against the bytes actually
    //         stored, and the blob is copied out rather than read in place
    //         (the payload is not aligned, finding F-S5-3)
    bool
    Parse ( const P3PmsgItem& oItemHeader, Layout& oLayout )
    {
        oLayout = Layout ( );
        if ( !CControl_CheckLayoutVersion ( oItemHeader, CHeaderCtrl_LayoutVersion ) )
          return false;
        const P3PmsgData& oData = oItemHeader.r_data ( );
        if ( oData.DataType() < VBLockData_BLOB08 || oData.DataType() > VBLockData_BLOB32var )
          return false;
        std::vector<int> vInts ( CHeaderCtrl_SerialiseMax + 1 );
        const size_t nBytes = oData.c_vBlobCopy ( vInts.data(), vInts.size()*sizeof(int) );
        if ( nBytes < sizeof(int) || nBytes % sizeof(int) )
          return false;
        const int nStored = (int)(nBytes / sizeof(int)) - 1;
        const int nCount  = vInts[0];
        if ( nCount < 0 || nCount > nStored )
          return false;
        oLayout.vWidths.assign ( vInts.begin()+1, vInts.begin()+1+nCount );
        for ( int nWidth : oLayout.vWidths )
          if ( nWidth < 0 || nWidth > CHeaderCtrl_MaxWidth )
            return false;

        if ( !ReadInts ( oItemHeader, L"Order", nCount, oLayout.vOrder ) ||
             !ReadInts ( oItemHeader, L"Sort",  nCount, oLayout.vSort  )    )
          return false;
        std::vector<bool> vSeen ( nCount, false );
        for ( int nColumn : oLayout.vOrder )
        {
          if ( nColumn < 0 || nColumn >= nCount || vSeen[nColumn] )
            return false;
          vSeen[nColumn] = true;
        }
        for ( int nSort : oLayout.vSort )
          if ( nSort < -1 || nSort > 1 )
            return false;
        return true;
    }
}

//
//  Serialises a header's layout
//
//  Parameters:  CHeaderCtrl& oCHeaderCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemHeader
//               Serialisation item; layout in CHeaderCtrl_Ext.h.  Its data
//               is replaced
//
//  Returns:     BOOL
//               FALSE when the body could not be built
MsgcoreMFC_EXT BOOL
CHeaderCtrl_Serialise ( CHeaderCtrl& oCHeaderCtrl, P3PmsgItem& oItemHeader )
{
    Layout oLayout;
    if ( !oCHeaderCtrl.GetSafeHwnd() || !Capture ( oCHeaderCtrl, oLayout ) )
      return FALSE;
    const int nAll   = (int)oLayout.vWidths.size ( );
    const int nCount = min ( nAll, CHeaderCtrl_SerialiseMax );
    const UINT uDpi = CWnd_LayoutDpi ( oCHeaderCtrl.GetSafeHwnd() );
    std::vector<int> vInts ( 1, nCount );
    for ( int i = 0; i < nCount; i++ )
      vInts.push_back ( max ( 0, min ( CControl_ToLogical ( oLayout.vWidths[i], uDpi ), CHeaderCtrl_MaxWidth ) ) );
    try
    {
      oItemHeader.r_data() = P3PmsgData ( (void*)vInts.data(), vInts.size()*sizeof(int) );
      if ( nCount > 0 && nCount == nAll )
      {
        const size_t nBytes = nCount * sizeof(int);
        oItemHeader.r_Attr().DeclareItem ( L"Order", P3PmsgData((void*)oLayout.vOrder.data(), nBytes), true );
        oItemHeader.r_Attr().DeclareItem ( L"Sort",  P3PmsgData((void*)oLayout.vSort.data(),  nBytes), true );
      }
      // NOTES: None may be left from an earlier save
      else if ( oItemHeader.IsAttributed() )
      {
        oItemHeader.r_Attr().Delete ( L"Order" );
        oItemHeader.r_Attr().Delete ( L"Sort" );
      }
      CControl_WriteLayoutVersion ( oItemHeader, CHeaderCtrl_LayoutVersion );
      return TRUE;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return FALSE;
}

//
//  Deserialises a header's layout
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply that is refused part way is
//         rolled back.
//
//  Parameters:  CHeaderCtrl& oCHeaderCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemHeader
//               Serialisation item, as written by CHeaderCtrl_Serialise
//
//  Returns:     BOOL
//               FALSE when refused, and the control left as it was
MsgcoreMFC_EXT BOOL
CHeaderCtrl_Deserialise ( CHeaderCtrl& oCHeaderCtrl, const P3PmsgItem& oItemHeader )
{
    if ( !oCHeaderCtrl.GetSafeHwnd() )
      return FALSE;
    Layout oLayout;
    bool   bValidated = false;
    try
    {
      bValidated = Parse ( oItemHeader, oLayout );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    Layout oPrevious;
    if ( !bValidated || !Capture ( oCHeaderCtrl, oPrevious ) )
      return FALSE;
    const UINT uDpi = CWnd_LayoutDpi ( oCHeaderCtrl.GetSafeHwnd() );
    for ( int& nWidth : oLayout.vWidths )
      nWidth = CControl_ToDevice ( nWidth, uDpi );

    if ( Apply ( oCHeaderCtrl, oLayout, oPrevious ) )
      return TRUE;
    Layout oPartly;
    if ( Capture ( oCHeaderCtrl, oPartly ) )
      Apply ( oCHeaderCtrl, oPrevious, oPartly );
    return FALSE;
}
