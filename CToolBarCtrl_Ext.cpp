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
//  Implementation for CToolBarCtrl extensions
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CToolBarCtrl_Ext.h"
#include "CControl_Body.h"
#include <map>
#include <utility>
#include <vector>

namespace
{
    constexpr int nStates = TBSTATE_CHECKED | TBSTATE_ENABLED | TBSTATE_HIDDEN | TBSTATE_INDETERMINATE
                          | TBSTATE_WRAP | TBSTATE_ELLIPSES | TBSTATE_MARKED;

    struct Entry
    {
        int  nID    = 0;
        bool bSep   = false;
        int  nWidth = 0;               // separators only
        int  nState = TBSTATE_ENABLED;
        bool IsPlain ( ) const { return bSep && nID == 0; }
        std::pair<int,bool> Key ( ) const { return { nID, bSep }; }
    };
    using Entries = std::vector<Entry>;

    bool
    Capture ( CToolBarCtrl& oBar, Entries& vEntries )
    {
        vEntries.clear ( );
        const int nCount = oBar.GetButtonCount ( );
        for ( int i = 0; i < nCount; i++ )
        {
          TBBUTTON oButton = { };
          if ( !oBar.GetButton ( i, &oButton ) )
            return false;
          Entry oEntry;
          oEntry.nID    = oButton.idCommand;
          oEntry.bSep   = ( oButton.fsStyle & BTNS_SEP ) != 0;
          oEntry.nWidth = oEntry.bSep ? oButton.iBitmap : 0;
          oEntry.nState = oButton.fsState & nStates;
          vEntries.push_back ( oEntry );
        }
        return true;
    }

    //
    //  Whether the toolbar has every button the entries name
    bool
    HasAll ( const Entries& vHave, const Entries& vWanted )
    {
        std::map<std::pair<int,bool>, int> oCounts;
        for ( const Entry& oEntry : vHave )
          ++oCounts[oEntry.Key()];
        for ( const Entry& oEntry : vWanted )
          if ( !oEntry.IsPlain() && --oCounts[oEntry.Key()] < 0 )
            return false;
        return true;
    }

    //
    //  By index: several buttons may share an ID
    bool
    SetState ( CToolBarCtrl& oBar, int nIndex, int nState )
    {
        TBBUTTON oButton = { };
        if ( !oBar.GetButton ( nIndex, &oButton ) )
          return false;
        if ( ( oButton.fsState & nStates ) == nState )
          return true;
        TBBUTTONINFO oInfo = { };
        oInfo.cbSize  = sizeof(oInfo);
        oInfo.dwMask  = TBIF_BYINDEX | TBIF_STATE;
        oInfo.fsState = (BYTE)( nState | ( oButton.fsState & ~nStates ) );
        return oBar.SetButtonInfo ( nIndex, &oInfo ) != FALSE;
    }

    //
    //  Arranges the toolbar as the entries say
    //  NOTES: Buttons are moved, never deleted, so each keeps its picture,
    //         text and data.  vNow follows what the toolbar has
    bool
    Apply ( CToolBarCtrl& oBar, const Entries& vWanted )
    {
        Entries vNow;
        if ( !Capture ( oBar, vNow ) )
          return false;
        const int nWanted = (int)vWanted.size ( );
        for ( int i = 0; i < nWanted; i++ )
        {
          const Entry& oWanted = vWanted[i];
          int nAt = i;
          while ( nAt < (int)vNow.size() && vNow[nAt].Key() != oWanted.Key() )
            ++nAt;
          if ( nAt == (int)vNow.size() )
          {
            if ( !oWanted.IsPlain() )
              return false;
            TBBUTTON oSep = { };
            oSep.fsStyle  = BTNS_SEP;
            oSep.fsState  = (BYTE)oWanted.nState;
            oSep.iBitmap  = oWanted.nWidth;
            if ( !oBar.InsertButton ( i, &oSep ) )
              return false;
            vNow.insert ( vNow.begin()+i, oWanted );
            continue;
          }
          if ( nAt != i )
          {
            if ( !oBar.MoveButton ( nAt, i ) )
              return false;
            const Entry oMoved = vNow[nAt];
            vNow.erase  ( vNow.begin()+nAt );
            vNow.insert ( vNow.begin()+i, oMoved );
          }
          // NOTES: A separator's width can only be given when it is inserted
          if ( oWanted.bSep && vNow[i].nWidth != oWanted.nWidth )
          {
            TBBUTTON oSep = { };
            if ( !oBar.GetButton ( i, &oSep ) )
              return false;
            oSep.iBitmap = oWanted.nWidth;
            if ( !oBar.InsertButton ( i, &oSep ) || !oBar.DeleteButton ( i+1 ) )
              return false;
            vNow[i].nWidth = oWanted.nWidth;
          }
          if ( !SetState ( oBar, i, oWanted.nState ) )
            return false;
        }
        for ( int i = (int)vNow.size()-1; i >= nWanted; i-- )
          if ( vNow[i].IsPlain() ? !oBar.DeleteButton ( i )
                                 : !SetState ( oBar, i, vNow[i].nState | TBSTATE_HIDDEN ) )
            return false;
        return true;
    }

    bool
    Parse ( const P3PmsgItem& oItemBar, Entries& vEntries )
    {
        vEntries.clear ( );
        if ( !CControl_CheckLayoutVersion ( oItemBar, CToolBarCtrl_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemBar );
        if ( nCount < 0 || nCount > CToolBarCtrl_SerialiseMax )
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
          bool  bState = false;
          if ( !CControl_ReadInt     ( oItem.r_data(), oEntry.nID )               ||
               !CControl_ReadAttrInt ( oItem, L"state", oEntry.nState, bState )   ||
               !CControl_ReadAttrInt ( oItem, L"sep", oEntry.nWidth, oEntry.bSep ) ||
               ( oEntry.nState & ~nStates )                                       ||
               oEntry.nWidth < 0 || oEntry.nWidth > CToolBarCtrl_MaxWidth            )
            return false;
          vEntries.push_back ( oEntry );
        }
        return true;
    }
}

//
//  Serialises a toolbar's layout
//
//  Parameters:  CToolBarCtrl& oCToolBarCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemBar
//               Serialisation item; layout in CToolBarCtrl_Ext.h.  Its
//               entries are replaced
//
//  Returns:     int
//               Entries written, or
//               -1 for too many (nothing written), or when the body could
//               not be built
MsgcoreMFC_EXT int
CToolBarCtrl_Serialise ( CToolBarCtrl& oCToolBarCtrl, P3PmsgItem& oItemBar )
{
    Entries vEntries;
    if ( !oCToolBarCtrl.GetSafeHwnd()                                ||
         oCToolBarCtrl.GetButtonCount() > CToolBarCtrl_SerialiseMax  ||
         !Capture ( oCToolBarCtrl, vEntries )                           )
      return -1;
    const UINT uDpi = CWnd_LayoutDpi ( oCToolBarCtrl.GetSafeHwnd() );
    try
    {
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemBar.IsDescendant() )
        oItemBar.r_Desc().Truncate ( );
      for ( const Entry& oEntry : vEntries )
      {
        P3PmsgItem oItem ( oEntry.bSep ? L"Sep" : L"Button", P3PmsgData((INT32)oEntry.nID) );
        oItem.r_Attr().DeclareItem ( L"state", P3PmsgData((INT32)oEntry.nState), true );
        if ( oEntry.bSep )
        {
          const int nWidth = max ( 0, min ( CControl_ToLogical ( oEntry.nWidth, uDpi ), CToolBarCtrl_MaxWidth ) );
          oItem.r_Attr().DeclareItem ( L"sep", P3PmsgData((INT32)nWidth), true );
        }
        oItemBar.r_Desc() += oItem;
      }
      CControl_WriteLayoutVersion ( oItemBar, CToolBarCtrl_LayoutVersion );
      return (int)vEntries.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a toolbar's layout
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply the control refuses part way is
//         rolled back.
//
//  Parameters:  CToolBarCtrl& oCToolBarCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemBar
//               Serialisation item, as written by CToolBarCtrl_Serialise
//
//  Returns:     int
//               Entries in the body, or
//               -1 when refused, and the toolbar left as it was
MsgcoreMFC_EXT int
CToolBarCtrl_Deserialise ( CToolBarCtrl& oCToolBarCtrl, const P3PmsgItem& oItemBar )
{
    if ( !oCToolBarCtrl.GetSafeHwnd() )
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
    if ( !bValidated || !Capture ( oCToolBarCtrl, vPrevious ) || !HasAll ( vPrevious, vEntries ) )
      return -1;
    const UINT uDpi = CWnd_LayoutDpi ( oCToolBarCtrl.GetSafeHwnd() );
    for ( Entry& oEntry : vEntries )
      oEntry.nWidth = CControl_ToDevice ( oEntry.nWidth, uDpi );

    oCToolBarCtrl.SetRedraw ( FALSE );
    const bool bApplied = Apply ( oCToolBarCtrl, vEntries );
    if ( !bApplied )
      Apply ( oCToolBarCtrl, vPrevious );
    oCToolBarCtrl.SetRedraw ( TRUE );
    oCToolBarCtrl.Invalidate ( );
    return bApplied ? (int)vEntries.size() : -1;
}
