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
//  Implementation for CStatusBarCtrl extensions
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CStatusBarCtrl_Ext.h"
#include "CControl_Body.h"
#include <vector>

namespace
{
    struct Part
    {
        CString strText;
        int     nEdge  = -1;
        int     nStyle = 0;
        bool operator== ( const Part& o ) const
          { return strText == o.strText && nEdge == o.nEdge && nStyle == o.nStyle; }
    };
    using Parts = std::vector<Part>;

    //
    //  Takes a bar out of simple mode for as long as this lives
    //  NOTES: In simple mode SB_GETTEXT gives the simple text for every part
    class PartsMode
    {
      public:
        explicit PartsMode ( CStatusBarCtrl& oBar )
          : m_oBar ( oBar ), m_bSimple ( oBar.IsSimple ( ) != FALSE )
        {
          if ( m_bSimple )
          {
            m_oBar.SetRedraw ( FALSE );
            m_oBar.SetSimple ( FALSE );
          }
        }
       ~PartsMode ( )
        {
          if ( m_bSimple )
          {
            m_oBar.SetSimple ( TRUE );
            m_oBar.SetRedraw ( TRUE );
            m_oBar.Invalidate ( );
          }
        }
        PartsMode ( const PartsMode& ) = delete;
        PartsMode& operator= ( const PartsMode& ) = delete;
      private:
        CStatusBarCtrl& m_oBar;
        const bool      m_bSimple;
    };

    //
    //  Reads a bar's parts; fails for one that is owner-drawn
    bool
    Capture ( CStatusBarCtrl& oBar, Parts& vParts )
    {
        vParts.clear ( );
        int       aEdges[CStatusBarCtrl_SerialiseMax] = { 0 };
        const int nCount = oBar.GetParts ( CStatusBarCtrl_SerialiseMax, aEdges );
        if ( nCount < 1 || nCount > CStatusBarCtrl_SerialiseMax )
          return false;
        for ( int i = 0; i < nCount; i++ )
        {
          Part oPart;
          // NOTES: Asked for its length first, which also tells the style: an
          //        owner-drawn part answers a request for its text with data
          const int nLength = oBar.GetTextLength ( i, &oPart.nStyle );
          if ( oPart.nStyle & SBT_OWNERDRAW )
            return false;
          if ( nLength > 0 )
          {
            std::vector<TCHAR> vText ( (size_t)nLength + 1, 0 );
            oBar.GetText ( vText.data(), i );
            oPart.strText = CString ( vText.data(), (int)_tcsnlen ( vText.data(), nLength ) );
          }
          oPart.nEdge = aEdges[i];
          vParts.push_back ( oPart );
        }
        return true;
    }

    //
    //  Whether a bar can show these parts (the rules in the header)
    bool
    IsValid ( const Parts& vParts )
    {
        constexpr int nStyles = SBT_NOBORDERS | SBT_POPOUT | SBT_RTLREADING;
        if ( vParts.empty() || vParts.size() > CStatusBarCtrl_SerialiseMax )
          return false;
        int nBefore = 0;
        for ( size_t i = 0; i < vParts.size(); i++ )
        {
          const Part& oPart = vParts[i];
          if ( ( oPart.nStyle & ~nStyles ) ||
               ( oPart.nStyle & SBT_NOBORDERS && oPart.nStyle & SBT_POPOUT ) )
            return false;
          if ( oPart.nEdge == -1 && i + 1 == vParts.size() )
            continue;
          if ( oPart.nEdge < nBefore || oPart.nEdge > CStatusBarCtrl_MaxEdge )
            return false;
          nBefore = oPart.nEdge;
        }
        return true;
    }

    bool
    Apply ( CStatusBarCtrl& oBar, const Parts& vParts )
    {
        Parts vNow;
        if ( !Capture ( oBar, vNow ) )
          return false;
        std::vector<int> vEdges;
        bool bEdges = vNow.size() != vParts.size();
        for ( size_t i = 0; i < vParts.size(); i++ )
        {
          vEdges.push_back ( vParts[i].nEdge );
          bEdges = bEdges || vNow[i].nEdge != vParts[i].nEdge;
        }
        if ( bEdges && !oBar.SetParts ( (int)vEdges.size(), vEdges.data() ) )
          return false;
        // NOTES: Only a part that differs, so that a clock in one part does
        //        not make the others flicker
        for ( size_t i = 0; i < vParts.size(); i++ )
          if ( i >= vNow.size() || vNow[i].strText != vParts[i].strText
                                || vNow[i].nStyle  != vParts[i].nStyle )
            if ( !oBar.SetText ( vParts[i].strText, (int)i, vParts[i].nStyle ) )
              return false;
        // NOTES: Read back: a bar may cut a text without saying so
        return Capture ( oBar, vNow ) && vNow == vParts;
    }

    bool
    Parse ( const P3PmsgItem& oItemBar, Parts& vParts )
    {
        vParts.clear ( );
        if ( !CControl_CheckLayoutVersion ( oItemBar, CStatusBarCtrl_LayoutVersion ) )
          return false;
        const int nCount = CControl_ChildCount ( oItemBar );
        if ( nCount < 1 || nCount > CStatusBarCtrl_SerialiseMax )
          return false;
        P3PmsgCurs oCurs ( oItemBar.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          if ( !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oItem = oCurs.r_item ( );
          Part oPart;
          bool bPresent = false;
          if ( !CControl_ReadText    ( oItem, oPart.strText )                  ||
               !CControl_ReadInt     ( oItem.r_data(), oPart.nEdge )           ||
               !CControl_ReadAttrInt ( oItem, L"style", oPart.nStyle, bPresent ) )
            return false;
          vParts.push_back ( oPart );
        }
        return IsValid ( vParts );
    }
}

//
//  Serialises a status bar's parts
//
//  Parameters:  CStatusBarCtrl& oCStatusBarCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemBar
//               Serialisation item; layout in CStatusBarCtrl_Ext.h.  Its
//               entries are replaced
//
//  Returns:     int
//               Parts written, or
//               -1 for a bar the layout cannot describe (nothing written),
//               or when the body could not be built
MsgcoreMFC_EXT int
CStatusBarCtrl_Serialise ( CStatusBarCtrl& oCStatusBarCtrl, P3PmsgItem& oItemBar )
{
    if ( !oCStatusBarCtrl.GetSafeHwnd() )
      return -1;
    Parts vParts;
    {
      PartsMode oMode ( oCStatusBarCtrl );
      if ( !Capture ( oCStatusBarCtrl, vParts ) || !IsValid ( vParts ) )
        return -1;
    }
    // NOTES: Logical edges keep their order, and are no larger at 96 DPI or
    //        more.  Below it they are cut to the most the layout allows
    const UINT uDpi = CWnd_LayoutDpi ( oCStatusBarCtrl.GetSafeHwnd() );
    for ( Part& oPart : vParts )
      if ( oPart.nEdge != -1 )
        oPart.nEdge = min ( CControl_ToLogical ( oPart.nEdge, uDpi ), CStatusBarCtrl_MaxEdge );
    try
    {
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemBar.IsDescendant() )
        oItemBar.r_Desc().Truncate ( );
      for ( const Part& oPart : vParts )
      {
        P3PmsgItem oItem = CControl_TextItem ( oPart.strText, P3PmsgData((INT32)oPart.nEdge) );
        if ( oPart.nStyle )
          oItem.r_Attr().DeclareItem ( L"style", P3PmsgData((INT32)oPart.nStyle), true );
        oItemBar.r_Desc() += oItem;
      }
      CControl_WriteLayoutVersion ( oItemBar, CStatusBarCtrl_LayoutVersion );
      return (int)vParts.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a status bar's parts
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply the bar refuses part way is
//         rolled back.
//
//  Parameters:  CStatusBarCtrl& oCStatusBarCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemBar
//               Serialisation item, as written by CStatusBarCtrl_Serialise
//
//  Returns:     int
//               Parts the bar now has, or
//               -1 when refused, and the bar left as it was
MsgcoreMFC_EXT int
CStatusBarCtrl_Deserialise ( CStatusBarCtrl& oCStatusBarCtrl, const P3PmsgItem& oItemBar )
{
    if ( !oCStatusBarCtrl.GetSafeHwnd() )
      return -1;
    Parts vParts;
    bool  bValidated = false;
    try
    {
      bValidated = Parse ( oItemBar, vParts );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;
    const UINT uDpi = CWnd_LayoutDpi ( oCStatusBarCtrl.GetSafeHwnd() );
    for ( Part& oPart : vParts )
      if ( oPart.nEdge != -1 )
        oPart.nEdge = CControl_ToDevice ( oPart.nEdge, uDpi );
    PartsMode oMode ( oCStatusBarCtrl );
    Parts     vPrevious;
    if ( !Capture ( oCStatusBarCtrl, vPrevious ) )
      return -1;
    if ( Apply ( oCStatusBarCtrl, vParts ) )
      return (int)vParts.size ( );
    Apply ( oCStatusBarCtrl, vPrevious );
    return -1;
}
