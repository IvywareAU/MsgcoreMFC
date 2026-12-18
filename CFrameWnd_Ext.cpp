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
//  Implementation for CFrameWnd extensions
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CFrameWnd_Ext.h"
#include "CControl_Body.h"
#include <afxadv.h>                    // For CDockState
#include <afxpriv.h>                   // For CControlBarInfo and CDockBar
#include <map>
#include <memory>
#include <set>
#include <vector>

namespace
{
    constexpr int   nMaxPlaces = 4*CFrameWnd_BarStateMax;
    constexpr int   nMaxWidth  = 32767;          // CControlBar's default too
    constexpr DWORD dwFloatStyles = CBRS_ALIGN_ANY | CBRS_FLOAT_MULTI | CBRS_SIZE_DYNAMIC;

    struct Side { int nID; DWORD dwStyle; };
    constexpr Side aSides[4] = { { AFX_IDW_DOCKBAR_TOP,    CBRS_ALIGN_TOP    }
                               , { AFX_IDW_DOCKBAR_BOTTOM, CBRS_ALIGN_BOTTOM }
                               , { AFX_IDW_DOCKBAR_LEFT,   CBRS_ALIGN_LEFT   }
                               , { AFX_IDW_DOCKBAR_RIGHT,  CBRS_ALIGN_RIGHT  } };

    struct Place                                 // nID 0 starts a new row
    {
        int  nID  = 0;
        bool bWas = false;
    };
    struct Site                                  // nID 0 floats
    {
        int    nID   = 0;
        CPoint oAt   = CPoint(0, 0);
        bool   bHorz = true;
        std::vector<Place> vPlaces;
    };
    struct Bar
    {
        int    nID         = 0;
        bool   bVisible    = true;
        int    nWidth      = nMaxWidth;
        bool   bPlaced     = false;              // the rest is for these only
        CPoint oAt         = CPoint(0, 0);
        int    nDock       = 0;
        CRect  oDock       = CRect(0, 0, 0, 0);
        int    nFloatStyle = CBRS_ALIGN_TOP;
        bool   bFloatAt    = false;
        CPoint oFloat      = CPoint(0, 0);
    };
    struct State
    {
        CSize             oScreen = CSize(0, 0); // 0 for this one
        std::vector<Site> vSites;
        std::vector<Bar>  vBars;
    };

    //
    //  NOTES: EnableDocking for the frame sets it, and creating a floating
    //         window without it crashes.  It is protected
    struct FrameAccess : public CFrameWnd
    {
        static bool
        CanFloat ( CFrameWnd& oFrame )
        {
            return oFrame.*( &FrameAccess::m_pFloatingFrameClass ) != nullptr;
        }
    };

    std::vector<CControlBar*>
    AllBars ( CFrameWnd& oFrame )
    {
        std::vector<CControlBar*> vBars;
        POSITION pos = oFrame.m_listControlBars.GetHeadPosition ( );
        while ( pos )
          vBars.push_back ( (CControlBar*)oFrame.m_listControlBars.GetNext ( pos ) );
        return vBars;
    }

    //
    //  The frame's bars by control ID, without the dock bars
    //
    //  Returns:     bool
    //               Valid flag: false when two are alike or one has none
    bool
    MapBars ( CFrameWnd& oFrame, std::map<int,CControlBar*>& oBars )
    {
        oBars.clear ( );
        for ( CControlBar* pBar : AllBars ( oFrame ) )
          if ( !pBar->IsDockBar() )
          {
            const int nID = (WORD)pBar->GetDlgCtrlID ( );
            if ( nID == 0 || !oBars.emplace ( nID, pBar ).second )
              return false;
          }
        return true;
    }

    CDockBar*
    GetSide ( CFrameWnd& oFrame, int nID )
    {
        CControlBar* pBar = oFrame.GetControlBar ( (UINT)nID );
        return pBar && pBar->IsDockBar() ? (CDockBar*)pBar : nullptr;
    }

    int
    Clamp ( LONG nValue )
    {
        return max ( -nMaxWidth, min ( (int)nValue, nMaxWidth ) );
    }

    //
    //  What MFC has gathered, in the body's terms
    //  NOTES: A row ends where the next starts, so MFC's doubled, leading and
    //         trailing ends of row are left out, and so is a site with no bar
    bool
    Capture ( CFrameWnd& oFrame, State& oState )
    {
        oState = State ( );
        std::map<int,CControlBar*> oBars;
        if ( !MapBars ( oFrame, oBars ) || oBars.size() > (size_t)CFrameWnd_BarStateMax )
          return false;
        CDockState oDockState;
        oFrame.GetDockState ( oDockState );
        oState.oScreen = oDockState.GetScreenSize ( );
        for ( int i = 0; i < oDockState.m_arrBarInfo.GetSize(); i++ )
        {
          const CControlBarInfo& oInfo = *(const CControlBarInfo*)oDockState.m_arrBarInfo[i];
          if ( oInfo.m_bDockBar )
          {
            Site oSite;
            oSite.nID   = oInfo.m_bFloating ? 0 : (int)oInfo.m_nBarID;
            oSite.oAt   = CPoint ( Clamp ( oInfo.m_pointPos.x ), Clamp ( oInfo.m_pointPos.y ) );
            oSite.bHorz = oInfo.m_bHorz != FALSE;
            bool bRow = false;
            bool bBar = false;
            for ( int j = 0; j < oInfo.m_arrBarID.GetSize(); j++ )
            {
              const UINT nPlace = oInfo.m_arrBarID[j];
              Place oPlace;
              oPlace.nID  = LOWORD ( nPlace );
              oPlace.bWas = HIWORD ( nPlace ) != 0;
              if ( oPlace.nID == 0 )
              {
                bRow = !oSite.vPlaces.empty ( );
                continue;
              }
              // NOTES: MFC can remember a place for a bar that is gone
              if ( oPlace.bWas && !oBars.count ( oPlace.nID ) )
                continue;
              if ( bRow )
                oSite.vPlaces.push_back ( Place ( ) );
              bRow = false;
              bBar = bBar || !oPlace.bWas;
              oSite.vPlaces.push_back ( oPlace );
            }
            if ( !oSite.vPlaces.empty() && ( bBar || oSite.nID != 0 ) )
              oState.vSites.push_back ( oSite );
            continue;
          }
          Bar oBar;
          oBar.nID      = (int)oInfo.m_nBarID;
          oBar.bVisible = oInfo.m_bVisible != FALSE;
          oBar.nWidth   = max ( 0, min ( (int)oInfo.m_nMRUWidth, nMaxWidth ) );
          oBar.bPlaced  = oInfo.m_bDocking != FALSE;
          if ( oBar.bPlaced )
          {
            const CRect& oDock = oInfo.m_rectMRUDockPos;
            oBar.oAt         = CPoint ( Clamp ( oInfo.m_pointPos.x ), Clamp ( oInfo.m_pointPos.y ) );
            oBar.nDock       = (int)oInfo.m_uMRUDockID;
            oBar.oDock       = CRect  ( Clamp ( oDock.left ),  Clamp ( oDock.top )
                                      , Clamp ( oDock.right ), Clamp ( oDock.bottom ) );
            oBar.nFloatStyle = (int)( oInfo.m_dwMRUFloatStyle & dwFloatStyles );
            oBar.bFloatAt    = oInfo.m_ptMRUFloatPos.x != CW_USEDEFAULT;
            if ( oBar.bFloatAt )
              oBar.oFloat    = CPoint ( Clamp ( oInfo.m_ptMRUFloatPos.x ), Clamp ( oInfo.m_ptMRUFloatPos.y ) );
          }
          oState.vBars.push_back ( oBar );
        }
        return true;
    }

    //
    //  Whether the frame can be arranged as the state says
    //  NOTES: SetDockState does not ask: it asserts, throws half way, or
    //         takes another bar for a dock bar
    bool
    Validate ( CFrameWnd& oFrame, const State& oState )
    {
        std::map<int,CControlBar*> oBars;
        if ( !MapBars ( oFrame, oBars ) )
          return false;
        bool bSides = false;
        for ( const Side& oSide : aSides )
          bSides = bSides || GetSide ( oFrame, oSide.nID );

        std::map<int,const Bar*> oNamed;
        for ( const Bar& oBar : oState.vBars )
        {
          const auto it = oBars.find ( oBar.nID );
          if ( it == oBars.end() || !oNamed.emplace ( oBar.nID, &oBar ).second )
            return false;
          if ( oBar.nDock != 0 && !GetSide ( oFrame, oBar.nDock ) )
            return false;
          // NOTES: MFC docks a floating bar before it moves it
          if ( it->second->IsFloating() && !bSides )
            return false;
        }

        std::set<int> oPlaced;
        std::set<int> oSites;
        for ( const Site& oSite : oState.vSites )
        {
          const bool bFloat  = oSite.nID == 0;
          CDockBar*  pSite   = bFloat ? nullptr : GetSide ( oFrame, oSite.nID );
          DWORD      dwStyle = 0;
          if ( bFloat ? !FrameAccess::CanFloat ( oFrame )
                      : !pSite || !oSites.insert ( oSite.nID ).second )
            return false;
          for ( const Side& oSide : aSides )
            if ( oSide.nID == oSite.nID )
              dwStyle = oSide.dwStyle;
          std::set<int> oHere;
          bool bBar = false;
          for ( const Place& oPlace : oSite.vPlaces )
          {
            if ( oPlace.nID == 0 )
              continue;
            const auto it = oBars.find ( oPlace.nID );
            if ( it == oBars.end() || !oHere.insert ( oPlace.nID ).second )
              return false;
            if ( oPlace.bWas )
              continue;
            bBar = true;
            const CControlBar* pBar   = it->second;
            const auto         itName = oNamed.find ( oPlace.nID );
            if ( itName == oNamed.end() || !itName->second->bPlaced ||
                 !pBar->m_pDockContext  || !oPlaced.insert ( oPlace.nID ).second )
              return false;
            // NOTES: A program may dock a bar where its user may not
            if ( pSite && pBar->m_pDockBar != pSite && !( pBar->m_dwDockStyle & dwStyle ) )
              return false;
          }
          if ( bFloat && !bBar )
            return false;
        }
        for ( const Bar& oBar : oState.vBars )
          if ( !oPlaced.count ( oBar.nID ) && ( oBar.bPlaced || oBars[oBar.nID]->m_pDockBar ) )
            return false;
        return true;
    }

    //
    //  Moves a floating window's place so that it can be reached
    //  NOTES: Only when no part of where its caption starts is on a screen: a
    //         user may well have left it partly outside
    CPoint
    OnScreen ( const CPoint& oAt )
    {
        const int   nCaption = ::GetSystemMetrics ( SM_CYSMCAPTION );
        const CRect oGrip ( oAt.x, oAt.y - nCaption, oAt.x + ::GetSystemMetrics ( SM_CXICON ), oAt.y );
        if ( ::MonitorFromRect ( oGrip, MONITOR_DEFAULTTONULL ) )
          return oAt;
        MONITORINFO oInfo = { };
        oInfo.cbSize = sizeof(oInfo);
        if ( !::GetMonitorInfo ( ::MonitorFromRect ( oGrip, MONITOR_DEFAULTTONEAREST ), &oInfo ) )
          return oAt;
        const CRect oWork ( oInfo.rcWork );
        const int   nFrame = ::GetSystemMetrics ( SM_CXFRAME );
        return CPoint ( max ( (int)oWork.left + nFrame
                            , min ( (int)oAt.x, (int)oWork.right - oGrip.Width() - nFrame ) )
                      , max ( (int)oWork.top + nCaption + nFrame
                            , min ( (int)oAt.y, (int)oWork.bottom - nCaption - nFrame ) ) );
    }

    void
    AddInfo ( CDockState& oDockState, std::unique_ptr<CControlBarInfo> pInfo )
    {
        oDockState.m_arrBarInfo.Add ( pInfo.get() );
        pInfo.release ( );                       // the state deletes it
    }

    //
    //  Arranges the frame as the state says, which must be valid for it
    //  NOTES: Throws when a floating window cannot be created
    void
    Apply ( CFrameWnd& oFrame, const State& oState )
    {
        std::map<int,CControlBar*> oBars;
        MapBars ( oFrame, oBars );

        // NOTES: SetDockState docks a floating bar first, at the side its
        //        style names, and throws when the frame does not have that one
        std::set<int> oNamed;
        for ( const Bar& oBar : oState.vBars )
        {
          oNamed.insert ( oBar.nID );
          CControlBar* pBar = oBars[oBar.nID];
          if ( !pBar->IsFloating() )
            continue;
          CDockBar* pAt = nullptr;
          for ( const Side& oSide : aSides )
          {
            CDockBar* pSide = GetSide ( oFrame, oSide.nID );
            if ( pSide && ( !pAt || ( pBar->m_dwStyle & oSide.dwStyle ) ) )
              pAt = pSide;
          }
          oFrame.DockControlBar ( pBar, pAt );
        }
        // NOTES: It keeps the places bars went back to before; for a bar the
        //        body names, only the body's count now
        for ( CControlBar* pBar : AllBars ( oFrame ) )
          if ( pBar->IsDockBar() )
            for ( const int nID : oNamed )
              ((CDockBar*)pBar)->RemovePlaceHolder ( (CControlBar*)(DWORD_PTR)nID );

        // NOTES: Sites first: a bar is moved within the one it is in
        CDockState oDockState;
        std::map<int,CPoint> oFloatAt;           // first bar's ID -> where its window goes
        if ( oState.oScreen.cx > 0 )
        {
          CSize oScreen = oState.oScreen;
          oDockState.SetScreenSize ( oScreen );
        }
        for ( const Site& oSite : oState.vSites )
        {
          auto pInfo = std::make_unique<CControlBarInfo> ( );
          pInfo->m_nBarID    = oSite.nID ? oSite.nID : AFX_IDW_DOCKBAR_FLOAT;
          pInfo->m_bVisible  = TRUE;
          pInfo->m_bDockBar  = TRUE;
          pInfo->m_bFloating = oSite.nID == 0;
          pInfo->m_bHorz     = oSite.bHorz;
          if ( pInfo->m_bFloating )
          {
            pInfo->m_pointPos = oSite.oAt;
            oDockState.ScalePoint ( pInfo->m_pointPos );
            pInfo->m_pointPos = OnScreen ( pInfo->m_pointPos );
            for ( const Place& oPlace : oSite.vPlaces )
              if ( oPlace.nID != 0 && !oPlace.bWas )
              {
                oFloatAt[oPlace.nID] = pInfo->m_pointPos;
                break;
              }
          }
          pInfo->m_arrBarID.Add ( 0 );
          for ( const Place& oPlace : oSite.vPlaces )
          {
            // NOTES: A bar the body does not name keeps its own places: one
            //        more could be on the side where it is docked now
            if ( oPlace.bWas && !oNamed.count ( oPlace.nID ) )
              continue;
            if ( oPlace.nID == 0 && pInfo->m_arrBarID[pInfo->m_arrBarID.GetUpperBound()] == 0 )
              continue;
            pInfo->m_arrBarID.Add ( (UINT)MAKELONG ( oPlace.nID, oPlace.bWas ? 1 : 0 ) );
          }
          pInfo->m_arrBarID.Add ( 0 );
          AddInfo ( oDockState, std::move ( pInfo ) );
        }
        for ( const Bar& oBar : oState.vBars )
        {
          auto pInfo = std::make_unique<CControlBarInfo> ( );
          pInfo->m_nBarID    = oBar.nID;
          pInfo->m_bVisible  = oBar.bVisible;
          pInfo->m_nMRUWidth = oBar.nWidth;
          pInfo->m_bDocking  = oBar.bPlaced;
          if ( oBar.bPlaced )
          {
            pInfo->m_pointPos        = oBar.oAt;
            pInfo->m_uMRUDockID      = oBar.nDock;
            pInfo->m_rectMRUDockPos  = oBar.oDock;
            pInfo->m_dwMRUFloatStyle = oBar.nFloatStyle;
            pInfo->m_ptMRUFloatPos   = oBar.oFloat;
            // NOTES: Not ScaleRectPos: it keeps the rectangle on the screen,
            //        but this one is within a side, where a bar at the edge
            //        starts just outside
            CPoint oDock = oBar.oDock.TopLeft ( );
            oDockState.ScalePoint ( oDock );
            pInfo->m_rectMRUDockPos.MoveToXY ( oDock );
            oDockState.ScalePoint ( pInfo->m_pointPos );
            oDockState.ScalePoint ( pInfo->m_ptMRUFloatPos );
            if ( !oBar.bFloatAt )
              pInfo->m_ptMRUFloatPos = CPoint ( CW_USEDEFAULT, 0 );
          }
          AddInfo ( oDockState, std::move ( pInfo ) );
        }
        oFrame.SetDockState ( oDockState );
        // NOTES: A show or hide still waiting would undo what was just set,
        //        and SetDockState leaves a bar that may wrap with the width it
        //        has now instead of the one given
        for ( const Bar& oBar : oState.vBars )
        {
          CControlBar* pBar = oBars[oBar.nID];
          pBar->DelayShow ( oBar.bVisible );
          pBar->m_nMRUWidth = (UINT)oBar.nWidth;
        }
        oFrame.RecalcLayout ( );

        // NOTES: SetDockState places a floating window by its border and
        //        caption at the system DPI, and on a monitor at another
        //        scale they are not that size: the window would land a few
        //        pixels off, and further with each load. Where it is now is
        //        measured as a save would, and the rest of the way made up
        if ( oFloatAt.empty() )
          return;
        State oNow;
        if ( !Capture ( oFrame, oNow ) )
          return;
        for ( const Site& oSite : oNow.vSites )
        {
          if ( oSite.nID != 0 )
            continue;
          for ( const Place& oPlace : oSite.vPlaces )
          {
            if ( oPlace.nID == 0 || oPlace.bWas )
              continue;
            const auto it = oFloatAt.find ( oPlace.nID );
            CControlBar* pBar = oBars[oPlace.nID];
            CWnd* pFloat = it != oFloatAt.end() && pBar ? pBar->GetParentFrame ( ) : nullptr;
            const CSize oOff = it != oFloatAt.end() ? it->second - oSite.oAt : CSize ( );
            if ( pFloat && pFloat != &oFrame && oOff != CSize ( ) )
            {
              CRect oRect;
              pFloat->GetWindowRect ( oRect );
              pFloat->SetWindowPos ( nullptr, oRect.left + oOff.cx, oRect.top + oOff.cy, 0, 0
                                   , SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE );
            }
            break;
          }
        }
    }

    bool
    ReadAttr ( const P3PmsgItem& oItem, LPCWSTR lpszName, int nMin, int nMax
             , int& nValue, bool *pbPresent = nullptr )
    {
        bool bPresent = false;
        if ( !CControl_ReadAttrInt ( oItem, lpszName, nValue, bPresent ) ||
             ( bPresent && ( nValue < nMin || nValue > nMax ) )             )
          return false;
        if ( pbPresent )
          *pbPresent = bPresent;
        return true;
    }

    bool
    ReadID ( const P3PmsgItem& oItem, int& nID )
    {
        return CControl_ReadInt ( oItem.r_data(), nID ) && nID > 0 && nID <= 0xffff;
    }

    bool
    IsNamed ( const P3PmsgItem& oItem, LPCWSTR lpszName )
    {
        return wcscmp ( oItem.r_name().c_name(), lpszName ) == 0;
    }

    bool
    ParseSite ( const P3PmsgItem& oItem, Site& oSite )
    {
        int nX = 0, nY = 0, nHorz = 1;
        if ( IsNamed ( oItem, L"Dock" ) )
        {
          if ( !ReadID ( oItem, oSite.nID ) ||
               oSite.nID < AFX_IDW_DOCKBAR_TOP || oSite.nID > AFX_IDW_DOCKBAR_BOTTOM )
            return false;
        }
        else if ( !IsNamed ( oItem, L"Float" )                            ||
                  !ReadAttr ( oItem, L"x", -nMaxWidth, nMaxWidth, nX )    ||
                  !ReadAttr ( oItem, L"y", -nMaxWidth, nMaxWidth, nY )    ||
                  !ReadAttr ( oItem, L"horz", 0, 1, nHorz )                  )
          return false;
        oSite.oAt   = CPoint ( nX, nY );
        oSite.bHorz = nHorz != 0;

        const int nCount = CControl_ChildCount ( oItem );
        if ( nCount < 0 || nCount > nMaxPlaces )
          return false;
        if ( nCount == 0 )
          return true;
        P3PmsgCurs oCurs ( oItem.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          if ( !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oChild = oCurs.r_item ( );
          Place oPlace;
          if ( !IsNamed ( oChild, L"Row" ) )
          {
            oPlace.bWas = IsNamed ( oChild, L"Was" );
            if ( ( !oPlace.bWas && !IsNamed ( oChild, L"Bar" ) ) || !ReadID ( oChild, oPlace.nID ) )
              return false;
          }
          // NOTES: An empty row is no row
          else if ( i == nCount-1 || oSite.vPlaces.empty() || oSite.vPlaces.back().nID == 0 )
            continue;
          oSite.vPlaces.push_back ( oPlace );
        }
        return true;
    }

    bool
    ParseBar ( const P3PmsgItem& oItem, Bar& oBar )
    {
        constexpr int nMin = -nMaxWidth;
        constexpr int nMax =  nMaxWidth;
        int  nVisible = 1, nX = 0, nY = 0, nFloatX = 0, nFloatY = 0;
        int  aDock[4] = { 0, 0, 0, 0 };
        bool bX = false, bY = false, bFloatX = false, bFloatY = false;
        if ( !ReadID   ( oItem, oBar.nID )                                ||
             !ReadAttr ( oItem, L"vis",  0, 1, nVisible )                 ||
             !ReadAttr ( oItem, L"mru",  0, nMax, oBar.nWidth )           ||
             !ReadAttr ( oItem, L"x",    nMin, nMax, nX, &bX )            ||
             !ReadAttr ( oItem, L"y",    nMin, nMax, nY, &bY )            ||
             !ReadAttr ( oItem, L"dock", 0, 0xffff, oBar.nDock )          ||
             !ReadAttr ( oItem, L"dl",   nMin, nMax, aDock[0] )           ||
             !ReadAttr ( oItem, L"dt",   nMin, nMax, aDock[1] )           ||
             !ReadAttr ( oItem, L"dr",   nMin, nMax, aDock[2] )           ||
             !ReadAttr ( oItem, L"db",   nMin, nMax, aDock[3] )           ||
             !ReadAttr ( oItem, L"fstyle", 0, INT_MAX, oBar.nFloatStyle ) ||
             !ReadAttr ( oItem, L"fx",   nMin, nMax, nFloatX, &bFloatX )  ||
             !ReadAttr ( oItem, L"fy",   nMin, nMax, nFloatY, &bFloatY )  ||
             bX != bY || bFloatX != bFloatY                               ||
             aDock[2] < aDock[0] || aDock[3] < aDock[1]                   ||
             ( (DWORD)oBar.nFloatStyle & ~dwFloatStyles )                    )
          return false;
        oBar.bVisible = nVisible != 0;
        oBar.bPlaced  = bX;
        oBar.oAt      = CPoint ( nX, nY );
        oBar.oDock    = CRect ( aDock[0], aDock[1], aDock[2], aDock[3] );
        oBar.bFloatAt = bFloatX;
        oBar.oFloat   = CPoint ( nFloatX, nFloatY );
        return true;
    }

    bool
    Parse ( const P3PmsgItem& oItemBars, State& oState )
    {
        oState = State ( );
        int  nCX = 0, nCY = 0;
        bool bCX = false, bCY = false;
        if ( !CControl_CheckLayoutVersion ( oItemBars, CFrameWnd_BarStateVersion ) ||
             !ReadAttr ( oItemBars, L"cx", 1, nMaxWidth, nCX, &bCX )               ||
             !ReadAttr ( oItemBars, L"cy", 1, nMaxWidth, nCY, &bCY )               ||
             bCX != bCY                                                               )
          return false;
        oState.oScreen = CSize ( nCX, nCY );
        const int nCount = CControl_ChildCount ( oItemBars );
        if ( nCount < 0 || nCount > 2*CFrameWnd_BarStateMax + 4 )
          return false;
        if ( nCount == 0 )
          return true;
        P3PmsgCurs oCurs ( oItemBars.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          if ( !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oItem = oCurs.r_item ( );
          if ( IsNamed ( oItem, L"Bar" ) )
          {
            Bar oBar;
            if ( !ParseBar ( oItem, oBar ) )
              return false;
            oState.vBars.push_back ( oBar );
          }
          else
          {
            Site oSite;
            if ( !ParseSite ( oItem, oSite ) )
              return false;
            oState.vSites.push_back ( oSite );
          }
        }
        return oState.vBars.size() <= (size_t)CFrameWnd_BarStateMax;
    }

    //
    //  Converts every length of a state, to logical units for a body or back
    //  to device pixels (MsgcoreUiLayouts R10)
    //  NOTES: The screen size too: MFC moves places by the ratio of the
    //         screen they were saved on to this one, which this leaves as it
    //         was, while a bar's sizes come back right.  A logical value is
    //         kept within what the layout allows
    void
    Convert ( State& oState, UINT uDpi, bool bToLogical )
    {
        auto f = [&] ( LONG nValue, int nMin )
        {
            if ( !bToLogical )
              return (LONG)CControl_ToDevice ( (int)nValue, uDpi );
            return (LONG)max ( nMin, min ( CControl_ToLogical ( (int)nValue, uDpi ), nMaxWidth ) );
        };
        auto fPoint = [&] ( CPoint& oPoint )
        {
            oPoint.x = f ( oPoint.x, -nMaxWidth );
            oPoint.y = f ( oPoint.y, -nMaxWidth );
        };
        if ( oState.oScreen.cx > 0 )
        {
          oState.oScreen.cx = f ( oState.oScreen.cx, 1 );
          oState.oScreen.cy = f ( oState.oScreen.cy, 1 );
        }
        for ( Site& oSite : oState.vSites )
          fPoint ( oSite.oAt );
        for ( Bar& oBar : oState.vBars )
        {
          // NOTES: CControlBar's default, 32767, is no width: it stays
          if ( oBar.nWidth < nMaxWidth )
            oBar.nWidth = min ( (int)f ( oBar.nWidth, 0 ), nMaxWidth );
          fPoint ( oBar.oAt );
          fPoint ( oBar.oFloat );
          oBar.oDock = CRect ( f ( oBar.oDock.left,  -nMaxWidth ), f ( oBar.oDock.top,    -nMaxWidth )
                             , f ( oBar.oDock.right, -nMaxWidth ), f ( oBar.oDock.bottom, -nMaxWidth ) );
        }
    }

    void
    WriteAttr ( P3PmsgItem& oItem, LPCWSTR lpszName, int nValue )
    {
        oItem.r_Attr().DeclareItem ( lpszName, P3PmsgData((INT32)nValue), true );
    }

    P3PmsgItem
    SiteItem ( const Site& oSite )
    {
        P3PmsgItem oItem ( oSite.nID ? L"Dock" : L"Float", P3PmsgData((INT32)oSite.nID) );
        if ( oSite.nID == 0 )
        {
          WriteAttr ( oItem, L"x",    oSite.oAt.x );
          WriteAttr ( oItem, L"y",    oSite.oAt.y );
          WriteAttr ( oItem, L"horz", oSite.bHorz ? 1 : 0 );
        }
        for ( const Place& oPlace : oSite.vPlaces )
        {
          LPCWSTR lpszName = oPlace.nID == 0 ? L"Row" : oPlace.bWas ? L"Was" : L"Bar";
          oItem.r_Desc() += P3PmsgItem ( lpszName, P3PmsgData((INT32)oPlace.nID) );
        }
        return oItem;
    }

    P3PmsgItem
    BarItem ( const Bar& oBar )
    {
        P3PmsgItem oItem ( L"Bar", P3PmsgData((INT32)oBar.nID) );
        WriteAttr ( oItem, L"vis", oBar.bVisible ? 1 : 0 );
        WriteAttr ( oItem, L"mru", oBar.nWidth );
        if ( !oBar.bPlaced )
          return oItem;
        WriteAttr ( oItem, L"x",      oBar.oAt.x );
        WriteAttr ( oItem, L"y",      oBar.oAt.y );
        WriteAttr ( oItem, L"dock",   oBar.nDock );
        WriteAttr ( oItem, L"dl",     oBar.oDock.left );
        WriteAttr ( oItem, L"dt",     oBar.oDock.top );
        WriteAttr ( oItem, L"dr",     oBar.oDock.right );
        WriteAttr ( oItem, L"db",     oBar.oDock.bottom );
        WriteAttr ( oItem, L"fstyle", oBar.nFloatStyle );
        if ( oBar.bFloatAt )
        {
          WriteAttr ( oItem, L"fx", oBar.oFloat.x );
          WriteAttr ( oItem, L"fy", oBar.oFloat.y );
        }
        return oItem;
    }
}

//
//  Serialises where a frame's control bars are
//
//  Parameters:  CFrameWnd& oCFrameWnd
//               Frame whose bars are to be serialised
//
//               P3PmsgItem& oItemBars
//               Serialisation item; layout in CFrameWnd_Ext.h.  Its entries
//               are replaced
//
//  Returns:     int
//               Bars written, or
//               -1 for too many, two with the same ID or one with none
//               (nothing written), or when the body could not be built
MsgcoreMFC_EXT int
CFrameWnd_SerialiseBarState ( CFrameWnd& oCFrameWnd, P3PmsgItem& oItemBars )
{
    if ( !oCFrameWnd.GetSafeHwnd() )
      return -1;
    try
    {
      State oState;
      if ( !Capture ( oCFrameWnd, oState ) )
        return -1;
      Convert ( oState, CWnd_LayoutDpi ( oCFrameWnd.GetSafeHwnd() ), true );
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemBars.IsDescendant() )
        oItemBars.r_Desc().Truncate ( );
      for ( const Site& oSite : oState.vSites )
        oItemBars.r_Desc() += SiteItem ( oSite );
      for ( const Bar& oBar : oState.vBars )
        oItemBars.r_Desc() += BarItem ( oBar );
      WriteAttr ( oItemBars, L"cx", oState.oScreen.cx );
      WriteAttr ( oItemBars, L"cy", oState.oScreen.cy );
      CControl_WriteLayoutVersion ( oItemBars, CFrameWnd_BarStateVersion );
      return (int)oState.vBars.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises where a frame's control bars are
//  NOTES: Rules 1 to 4 (FixMe.md).  MFC reports a failure part way only by
//         an exception, and the bars are then put back.
//
//  Parameters:  CFrameWnd& oCFrameWnd
//               Frame whose bars are to be arranged
//
//               const P3PmsgItem& oItemBars
//               Serialisation item, as written by CFrameWnd_SerialiseBarState
//
//  Returns:     int
//               Bars in the body, or
//               -1 when refused, and the bars left as they were
MsgcoreMFC_EXT int
CFrameWnd_DeserialiseBarState ( CFrameWnd& oCFrameWnd, const P3PmsgItem& oItemBars )
{
    if ( !oCFrameWnd.GetSafeHwnd() )
      return -1;
    State oState, oPrevious;
    bool  bValidated = false;
    try
    {
      bValidated = Parse ( oItemBars, oState ) && Validate ( oCFrameWnd, oState ) &&
                   Capture ( oCFrameWnd, oPrevious );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;
    Convert ( oState, CWnd_LayoutDpi ( oCFrameWnd.GetSafeHwnd() ), false );
    try
    {
      Apply ( oCFrameWnd, oState );
      return (int)oState.vBars.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    try
    {
      Apply ( oCFrameWnd, oPrevious );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}
