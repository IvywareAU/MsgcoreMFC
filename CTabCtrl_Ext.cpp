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
//  Implementation for CTabCtrl extensions
//

#include "StdAfx.h"
#include "CTabCtrl_Ext.h"
#include "CControl_Body.h"

#include <vector>

namespace
{
    struct Tab
    {
        CString   strText;
        DWORD_PTR dwItemData = 0;
        int       nImage     = -1;     // for a rollback only: not in the body
    };
    struct State
    {
        std::vector<Tab> vTabs;
        int              nCurSel = -1;
    };

    //
    //  Reads one tab
    //  NOTES: A tab control cannot say how long a text is, and cuts it to the
    //         buffer it is given, so the buffer grows until there is room to
    //         spare.  Past nMaxText it could not be put in a body anyway
    bool
    ReadTab ( CTabCtrl& oCTabCtrl, int nIndex, Tab& oTab )
    {
        constexpr int nMaxText = 32768;
        std::vector<TCHAR> vText;
        for ( int nSize = 256; nSize <= nMaxText; nSize *= 2 )
        {
          vText.assign ( nSize, 0 );
          TCITEM oItem     = { };
          oItem.mask       = TCIF_TEXT | TCIF_PARAM | TCIF_IMAGE;
          oItem.pszText    = vText.data ( );
          oItem.cchTextMax = nSize;
          if ( !oCTabCtrl.GetItem ( nIndex, &oItem ) )
            return false;
          // NOTES: The control may answer with a pointer of its own
          const int nLength = oItem.pszText ? (int)_tcsnlen ( oItem.pszText, nSize ) : 0;
          if ( nLength < nSize - 1 )
          {
            oTab.strText    = CString ( oItem.pszText, nLength );
            oTab.dwItemData = (DWORD_PTR)oItem.lParam;
            oTab.nImage     = oItem.iImage;
            return true;
          }
        }
        return false;
    }

    bool
    Capture ( CTabCtrl& oCTabCtrl, State& oState )
    {
        oState = State ( );
        const int nCount = oCTabCtrl.GetItemCount ( );
        for ( int i = 0; i < nCount; i++ )
        {
          Tab oTab;
          if ( !ReadTab ( oCTabCtrl, i, oTab ) )
            return false;
          oState.vTabs.push_back ( oTab );
        }
        oState.nCurSel = oCTabCtrl.GetCurSel ( );
        return true;
    }

    bool
    SameTabs ( const State& oA, const State& oB )
    {
        if ( oA.vTabs.size() != oB.vTabs.size() )
          return false;
        for ( size_t i = 0; i < oA.vTabs.size(); i++ )
          if ( oA.vTabs[i].strText    != oB.vTabs[i].strText    ||
               oA.vTabs[i].dwItemData != oB.vTabs[i].dwItemData    )
            return false;
        return true;
    }

    bool
    Apply ( CTabCtrl& oCTabCtrl, const State& oState, bool bTabs )
    {
        if ( bTabs )
        {
          oCTabCtrl.DeleteAllItems ( );
          for ( int i = 0; i < (int)oState.vTabs.size(); i++ )
          {
            const Tab& oTab = oState.vTabs[i];
            TCITEM oItem  = { };
            oItem.mask    = TCIF_TEXT | TCIF_PARAM | TCIF_IMAGE;
            oItem.pszText = const_cast<LPTSTR>( (LPCTSTR)oTab.strText );
            oItem.lParam  = (LPARAM)oTab.dwItemData;
            oItem.iImage  = oTab.nImage;
            if ( oCTabCtrl.InsertItem ( i, &oItem ) != i )
              return false;
          }
        }
        // NOTES: Always: a control makes its first tab current by itself.
        //        The return value is the previous tab, so ask instead
        if ( oCTabCtrl.GetCurSel ( ) != oState.nCurSel )
          oCTabCtrl.SetCurSel ( oState.nCurSel );
        return oCTabCtrl.GetCurSel ( ) == oState.nCurSel;
    }

    //
    //  Reads and validates a body
    //  NOTES: Rules 3 and 4 (FixMe.md): every count, type and range is
    //         checked here, and the body is only read
    bool
    Parse ( const P3PmsgItem& oItemTabs, State& oState )
    {
        oState = State ( );
        if ( !CControl_CheckLayoutVersion ( oItemTabs, CTabCtrl_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemTabs );
        if ( nCount < 0 || nCount > CTabCtrl_SerialiseMax )
          return false;
        if ( nCount > 0 )
        {
          P3PmsgCurs oCurs ( oItemTabs.r_Desc() );
          for ( int i = 0; i < nCount; i++ )
          {
            if ( !oCurs.Goto ( i ) )
              return false;
            const P3PmsgItem& oItem = oCurs.r_item ( );
            Tab oTab;
            if ( !CControl_ReadText     ( oItem, oTab.strText )              ||
                 !CControl_ReadItemData ( oItem.r_data(), oTab.dwItemData )    )
              return false;
            oState.vTabs.push_back ( oTab );
          }
        }
        bool bPresent = false;
        return CControl_ReadAttrInt ( oItemTabs, L"CurSel", oState.nCurSel, bPresent ) &&
               oState.nCurSel >= -1 && oState.nCurSel < nCount;
    }
}

//
//  Serialises a tab control's tabs
//
//  Parameters:  CTabCtrl& oCTabCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemTabs
//               Serialisation item; layout in CTabCtrl_Ext.h.  Its entries
//               are replaced.
//
//  Returns:     int
//               Tabs written, or
//               -1 for too many (nothing written), or when the body could
//               not be built
MsgcoreMFC_EXT int
CTabCtrl_Serialise ( CTabCtrl& oCTabCtrl, P3PmsgItem& oItemTabs )
{
    if ( !oCTabCtrl.GetSafeHwnd() || oCTabCtrl.GetItemCount() > CTabCtrl_SerialiseMax )
      return -1;
    State oState;
    if ( !Capture ( oCTabCtrl, oState ) )
      return -1;
    try
    {
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemTabs.IsDescendant() )
        oItemTabs.r_Desc().Truncate ( );
      for ( const Tab& oTab : oState.vTabs )
        oItemTabs.r_Desc() += CControl_TextItem ( oTab.strText, CControl_ItemData(oTab.dwItemData) );
      oItemTabs.r_Attr().DeclareItem ( L"CurSel", P3PmsgData((INT32)oState.nCurSel), true );
      CControl_WriteLayoutVersion ( oItemTabs, CTabCtrl_LayoutVersion );
      return (int)oState.vTabs.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a tab control's tabs
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply the control refuses part way is
//         rolled back.
//
//  Parameters:  CTabCtrl& oCTabCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemTabs
//               Serialisation item, as written by CTabCtrl_Serialise
//
//  Returns:     int
//               Tabs the control now has (0 for an empty body), or
//               -1 when refused, and the control left as it was
MsgcoreMFC_EXT int
CTabCtrl_Deserialise ( CTabCtrl& oCTabCtrl, const P3PmsgItem& oItemTabs )
{
    if ( !oCTabCtrl.GetSafeHwnd() )
      return -1;
    State oState;
    bool  bValidated = false;
    try
    {
      bValidated = Parse ( oItemTabs, oState );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;

    // NOTES: What cannot be read could not be put back, so it is not replaced
    State oPrevious;
    if ( !Capture ( oCTabCtrl, oPrevious ) )
      return -1;
    const bool bTabs = !SameTabs ( oState, oPrevious );
    oCTabCtrl.SetRedraw ( FALSE );
    const bool bApplied = Apply ( oCTabCtrl, oState, bTabs );
    if ( !bApplied )
      Apply ( oCTabCtrl, oPrevious, bTabs );
    oCTabCtrl.SetRedraw ( TRUE );
    oCTabCtrl.Invalidate ( );
    return bApplied ? (int)oState.vTabs.size() : -1;
}
