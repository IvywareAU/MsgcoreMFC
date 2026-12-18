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
//  Implementation for CProgressCtrl extensions
//

#include "StdAfx.h"
#include "CProgressCtrl_Ext.h"
#include "CControl_Body.h"

namespace
{
    //
    //  The bar's state, or 0 on a control older than common controls 6,
    //  which does not know PBM_GETSTATE (and so has no states or marquee)
    int
    ProgressState ( HWND hCtrl )
    {
        return (int)::SendMessageW ( hCtrl, PBM_GETSTATE, 0, 0 );
    }

    //
    //  Where the position is kept while a marquee runs
    //  NOTES: PBM_GETPOS answers 0 under PBS_MARQUEE, so the position a body
    //         gave is kept beside the bar, as Pos less Lower plus 1: never 0,
    //         so an absent property is told from a kept position at Lower
    LPCWSTR
    MarqueePosName ( )
    {
        static const ATOM s_aAtom = ::GlobalAddAtomW ( L"MsgcoreMFC.CProgressCtrl.MarqueePos" );
        return MAKEINTATOM ( s_aAtom );
    }
}

//
//  The position the bar keeps, also while a marquee runs
MsgcoreMFC_EXT int
CProgressCtrl_GetPos ( CProgressCtrl& oCProgress )
{
    HWND hCtrl = oCProgress.GetSafeHwnd ( );
    if ( !hCtrl || !::IsWindow ( hCtrl ) )
      return 0;
    if ( oCProgress.GetStyle() & PBS_MARQUEE )
    {
      const INT_PTR nKept = (INT_PTR)::GetPropW ( hCtrl, MarqueePosName() );
      if ( nKept != 0 )
      {
        int nLower = 0, nUpper = 0;
        oCProgress.GetRange ( nLower, nUpper );
        return nLower + (int)( nKept - 1 );
      }
    }
    return oCProgress.GetPos ( );
}

//
//  Serialises a CProgressCtrl's range, position, state and marquee
//
//  Parameters:  CProgressCtrl& oCProgress
//               Object to be serialised
//
//               P3PmsgItem& oItemProgress
//               Serialisation item; layout in CProgressCtrl_Ext.h
//
//  Returns:     BOOL
//               TRUE, or FALSE when the control is not a window
MsgcoreMFC_EXT BOOL
CProgressCtrl_Serialise ( CProgressCtrl& oCProgress, P3PmsgItem& oItemProgress )
{
    HWND hCtrl = oCProgress.GetSafeHwnd ( );
    if ( !hCtrl || !::IsWindow ( hCtrl ) )
      return FALSE;

    int nLower = 0, nUpper = 0;
    oCProgress.GetRange ( nLower, nUpper );
    const int nPos     = CProgressCtrl_GetPos ( oCProgress );
    int       nState   = ProgressState ( hCtrl );
    if ( nState == 0 )
      nState = PBST_NORMAL;
    const int nMarquee = ( oCProgress.GetStyle() & PBS_MARQUEE ) ? 1 : 0;

    oItemProgress.r_Attr().DeclareItem ( L"Lower",   P3PmsgData((INT32)nLower),   true );
    oItemProgress.r_Attr().DeclareItem ( L"Upper",   P3PmsgData((INT32)nUpper),   true );
    oItemProgress.r_Attr().DeclareItem ( L"Pos",     P3PmsgData((INT32)nPos),     true );
    oItemProgress.r_Attr().DeclareItem ( L"State",   P3PmsgData((INT32)nState),   true );
    oItemProgress.r_Attr().DeclareItem ( L"Marquee", P3PmsgData((INT32)nMarquee), true );
    CControl_WriteLayoutVersion ( oItemProgress, CProgressCtrl_LayoutVersion );
    return TRUE;
}

//
//  Deserialises a CProgressCtrl's range, position, state and marquee
//  NOTES: Rules 1 to 4 (FixMe.md): replaces, validates everything first,
//         trusts nothing in the body, and only reads it.
//
//  Parameters:  CProgressCtrl& oCProgress
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemProgress
//               Serialisation item, as written by CProgressCtrl_Serialise
//
//  Returns:     BOOL
//               TRUE when applied, or
//               FALSE when the body was rejected and the control left as
//               it was, or the control is not a window
MsgcoreMFC_EXT BOOL
CProgressCtrl_Deserialise ( CProgressCtrl& oCProgress, const P3PmsgItem& oItemProgress )
{
    HWND hCtrl = oCProgress.GetSafeHwnd ( );
    if ( !hCtrl || !::IsWindow ( hCtrl ) )
      return FALSE;

    int nLower = 0, nUpper = 100, nPos = 0, nState = PBST_NORMAL, nMarquee = 0;
    try
    {
      if ( !CControl_CheckLayoutVersion ( oItemProgress, CProgressCtrl_LayoutVersion ) )
        return FALSE;

      bool bPresent = false;
      if ( !CControl_ReadAttrInt ( oItemProgress, L"Lower", nLower, bPresent ) )
        return FALSE;
      if ( !CControl_ReadAttrInt ( oItemProgress, L"Upper", nUpper, bPresent ) )
        return FALSE;
      if ( nUpper <= nLower )
        return FALSE;
      nPos = nLower;
      if ( !CControl_ReadAttrInt ( oItemProgress, L"Pos", nPos, bPresent ) )
        return FALSE;
      if ( nPos < nLower || nPos > nUpper )
        return FALSE;
      if ( !CControl_ReadAttrInt ( oItemProgress, L"State", nState, bPresent ) )
        return FALSE;
      if ( nState != PBST_NORMAL && nState != PBST_ERROR && nState != PBST_PAUSED )
        return FALSE;
      if ( !CControl_ReadAttrInt ( oItemProgress, L"Marquee", nMarquee, bPresent ) )
        return FALSE;
      if ( nMarquee != 0 && nMarquee != 1 )
        return FALSE;
    }
    catch ( P2Pevent *pEVT )
    {
      if ( pEVT )
        pEVT -> Cancel ( false );
      return FALSE;
    }

    // An older control cannot show error, paused or a marquee: say so
    // rather than show a normal bar in their place
    const bool bStates = ProgressState ( hCtrl ) != 0;
    if ( !bStates && ( nState != PBST_NORMAL || nMarquee == 1 ) )
      return FALSE;

    // Apply
    // NOTES: A running marquee is stopped before the range and position are
    //        set, and a new one started after, so neither is lost to it
    if ( oCProgress.GetStyle() & PBS_MARQUEE )
    {
      ::SendMessageW ( hCtrl, PBM_SETMARQUEE, FALSE, 0 );
      if ( nMarquee == 0 )
        oCProgress.ModifyStyle ( PBS_MARQUEE, 0 );
    }
    oCProgress.SetRange32 ( nLower, nUpper );
    oCProgress.SetPos ( nPos );
    if ( bStates )
      ::SendMessageW ( hCtrl, PBM_SETSTATE, (WPARAM)nState, 0 );
    if ( nMarquee == 1 )
    {
      ::SetPropW ( hCtrl, MarqueePosName(), (HANDLE)(INT_PTR)( (INT_PTR)nPos - nLower + 1 ) );
      oCProgress.ModifyStyle ( 0, PBS_MARQUEE );
      ::SendMessageW ( hCtrl, PBM_SETMARQUEE, TRUE, 0 );
    }
    else
      ::RemovePropW ( hCtrl, MarqueePosName() );
    return TRUE;
}
