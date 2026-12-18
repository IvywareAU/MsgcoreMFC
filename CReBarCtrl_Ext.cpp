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
//  Implementation for CReBarCtrl extensions
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CReBarCtrl_Ext.h"
#include "CControl_Body.h"
#include <set>
#include <vector>

namespace
{
    constexpr int nStates = RBBS_BREAK | RBBS_HIDDEN;

    struct Entry
    {
        int nID    = 0;
        int nWidth = 0;
        int nState = 0;
    };
    using Entries = std::vector<Entry>;

    //
    //  NOTES: The size common controls 5 knows too: it refuses the longer
    //         structure of version 6, and the program chooses the version
    REBARBANDINFO
    BandInfo ( UINT fMask )
    {
        REBARBANDINFO oInfo = { };
        oInfo.cbSize = REBARBANDINFO_V6_SIZE;
        oInfo.fMask  = fMask;
        return oInfo;
    }

    bool
    Capture ( CReBarCtrl& oBar, Entries& vEntries )
    {
        vEntries.clear ( );
        const int nCount = (int)oBar.GetBandCount ( );
        for ( int i = 0; i < nCount; i++ )
        {
          REBARBANDINFO oInfo = BandInfo ( RBBIM_ID | RBBIM_STYLE | RBBIM_SIZE | RBBIM_CHILD );
          if ( !oBar.GetBandInfo ( i, &oInfo ) )
            return false;
          Entry oEntry;
          oEntry.nID    = (int)oInfo.wID;
          if ( oEntry.nID == 0 && oInfo.hwndChild )
            oEntry.nID  = ::GetDlgCtrlID ( oInfo.hwndChild );
          oEntry.nWidth = max ( 0, min ( (int)oInfo.cx, CReBarCtrl_MaxWidth ) );
          oEntry.nState = (int)( oInfo.fStyle & nStates );
          vEntries.push_back ( oEntry );
        }
        return true;
    }

    bool
    IsUnique ( const Entries& vEntries )
    {
        std::set<int> oIDs;
        for ( const Entry& oEntry : vEntries )
          if ( !oIDs.insert ( oEntry.nID ).second )
            return false;
        return true;
    }

    bool
    HasAll ( const Entries& vHave, const Entries& vWanted )
    {
        std::set<int> oIDs;
        for ( const Entry& oEntry : vHave )
          oIDs.insert ( oEntry.nID );
        for ( const Entry& oEntry : vWanted )
          if ( !oIDs.count ( oEntry.nID ) )
            return false;
        return true;
    }

    //
    //  NOTES: RB_SHOWBAND rather than the style: it shows or hides the child
    //         window, and CReBar acts on it
    bool
    SetBand ( CReBarCtrl& oBar, int nIndex, const Entry& oWanted )
    {
        REBARBANDINFO oInfo = BandInfo ( RBBIM_STYLE | RBBIM_SIZE );
        if ( !oBar.GetBandInfo ( nIndex, &oInfo ) )
          return false;
        const UINT fBreak = (UINT)oWanted.nState & RBBS_BREAK;
        if ( ( oInfo.fStyle & RBBS_BREAK ) != fBreak || (int)oInfo.cx != oWanted.nWidth )
        {
          oInfo.fStyle = ( oInfo.fStyle & ~RBBS_BREAK ) | fBreak;
          oInfo.cx     = (UINT)oWanted.nWidth;
          if ( !oBar.SetBandInfo ( nIndex, &oInfo ) )
            return false;
        }
        const bool bHide = ( oWanted.nState & RBBS_HIDDEN ) != 0;
        return bHide == ( ( oInfo.fStyle & RBBS_HIDDEN ) != 0 ) ||
               oBar.ShowBand ( nIndex, !bHide ) != FALSE;
    }

    //
    //  Arranges the rebar as the entries say
    //  NOTES: vNow follows what the rebar has
    bool
    Apply ( CReBarCtrl& oBar, const Entries& vWanted )
    {
        Entries vNow;
        if ( !Capture ( oBar, vNow ) )
          return false;
        const int nWanted = (int)vWanted.size ( );
        for ( int i = 0; i < nWanted; i++ )
        {
          int nAt = i;
          while ( nAt < (int)vNow.size() && vNow[nAt].nID != vWanted[i].nID )
            ++nAt;
          if ( nAt == (int)vNow.size() )
            return false;
          if ( nAt != i )
          {
            if ( !oBar.MoveBand ( nAt, i ) )
              return false;
            const Entry oMoved = vNow[nAt];
            vNow.erase  ( vNow.begin()+nAt );
            vNow.insert ( vNow.begin()+i, oMoved );
          }
          if ( !SetBand ( oBar, i, vWanted[i] ) )
            return false;
        }
        for ( int i = nWanted; i < (int)vNow.size(); i++ )
          if ( !( vNow[i].nState & RBBS_HIDDEN ) && !oBar.ShowBand ( i, FALSE ) )
            return false;
        return true;
    }

    bool
    Parse ( const P3PmsgItem& oItemBar, Entries& vEntries )
    {
        vEntries.clear ( );
        if ( !CControl_CheckLayoutVersion ( oItemBar, CReBarCtrl_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemBar );
        if ( nCount < 0 || nCount > CReBarCtrl_SerialiseMax )
          return false;
        if ( nCount == 0 )
          return true;
        P3PmsgCurs oCurs ( oItemBar.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          if ( !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oItem = oCurs.r_item ( );
          Entry oEntry;
          bool  bWidth = false;
          bool  bState = false;
          if ( !CControl_ReadInt     ( oItem.r_data(), oEntry.nID )             ||
               !CControl_ReadAttrInt ( oItem, L"cx", oEntry.nWidth, bWidth )    ||
               !CControl_ReadAttrInt ( oItem, L"state", oEntry.nState, bState ) ||
               !bWidth || oEntry.nWidth < 0 || oEntry.nWidth > CReBarCtrl_MaxWidth ||
               ( oEntry.nState & ~nStates )                                        )
            return false;
          vEntries.push_back ( oEntry );
        }
        return IsUnique ( vEntries );
    }
}

//
//  Serialises a rebar's layout
//
//  Parameters:  CReBarCtrl& oCReBarCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemBar
//               Serialisation item; layout in CReBarCtrl_Ext.h.  Its entries
//               are replaced
//
//  Returns:     int
//               Entries written, or
//               -1 for too many, or two bands with the same ID (nothing
//               written), or when the body could not be built
MsgcoreMFC_EXT int
CReBarCtrl_Serialise ( CReBarCtrl& oCReBarCtrl, P3PmsgItem& oItemBar )
{
    Entries vEntries;
    if ( !oCReBarCtrl.GetSafeHwnd()                             ||
         oCReBarCtrl.GetBandCount() > CReBarCtrl_SerialiseMax   ||
         !Capture ( oCReBarCtrl, vEntries ) || !IsUnique ( vEntries ) )
      return -1;
    const UINT uDpi = CWnd_LayoutDpi ( oCReBarCtrl.GetSafeHwnd() );
    try
    {
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemBar.IsDescendant() )
        oItemBar.r_Desc().Truncate ( );
      for ( const Entry& oEntry : vEntries )
      {
        P3PmsgItem oItem ( L"Band", P3PmsgData((INT32)oEntry.nID) );
        const int nWidth = min ( CControl_ToLogical ( oEntry.nWidth, uDpi ), CReBarCtrl_MaxWidth );
        oItem.r_Attr().DeclareItem ( L"cx",    P3PmsgData((INT32)nWidth), true );
        oItem.r_Attr().DeclareItem ( L"state", P3PmsgData((INT32)oEntry.nState), true );
        oItemBar.r_Desc() += oItem;
      }
      CControl_WriteLayoutVersion ( oItemBar, CReBarCtrl_LayoutVersion );
      return (int)vEntries.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a rebar's layout
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply the control refuses part way is
//         rolled back.
//
//  Parameters:  CReBarCtrl& oCReBarCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemBar
//               Serialisation item, as written by CReBarCtrl_Serialise
//
//  Returns:     int
//               Entries in the body, or
//               -1 when refused, and the rebar left as it was
MsgcoreMFC_EXT int
CReBarCtrl_Deserialise ( CReBarCtrl& oCReBarCtrl, const P3PmsgItem& oItemBar )
{
    if ( !oCReBarCtrl.GetSafeHwnd() )
      return -1;
    Entries vEntries;
    bool    bValidated = false;
    try
    {
      bValidated = Parse ( oItemBar, vEntries );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    Entries vPrevious;
    if ( !bValidated || !Capture ( oCReBarCtrl, vPrevious ) ||
         !IsUnique ( vPrevious ) || !HasAll ( vPrevious, vEntries ) )
      return -1;
    const UINT uDpi = CWnd_LayoutDpi ( oCReBarCtrl.GetSafeHwnd() );
    for ( Entry& oEntry : vEntries )
      oEntry.nWidth = CControl_ToDevice ( oEntry.nWidth, uDpi );

    oCReBarCtrl.SetRedraw ( FALSE );
    const bool bApplied = Apply ( oCReBarCtrl, vEntries );
    if ( !bApplied )
      Apply ( oCReBarCtrl, vPrevious );
    oCReBarCtrl.SetRedraw ( TRUE );
    oCReBarCtrl.Invalidate ( );
    return bApplied ? (int)vEntries.size() : -1;
}
