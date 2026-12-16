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
//  Implementation for CSliderCtrl, CSpinButtonCtrl and CScrollBar extensions
//

#include "StdAfx.h"
#include "CRangeCtrl_Ext.h"
#include "CControl_Body.h"

namespace
{
    enum class Kind { Slider, Spin, ScrollBar };

    struct Range
    {
        int nLower = 0;
        int nUpper = 100;
        int nPos   = 0;
        int nPage  = 0;
        int nLine  = 1;
        int nBase  = 10;
    };

    //
    //  Whether a control of this kind can show a range
    bool
    Valid ( const Range& o, Kind eKind )
    {
        // NOTES: In 64 bits: the width of an INT32 range needs 33
        const INT64 nWidth = (INT64)o.nUpper - o.nLower;
        if ( eKind == Kind::Spin )
        {
          const int nLeast = min ( o.nLower, o.nUpper ), nMost = max ( o.nLower, o.nUpper );
          // NOTES: In base 16 the control compares without sign, so in a
          //        range that crosses zero it moves a position to one end
          if ( o.nBase != 10 && ( o.nBase != 16 || ( nLeast < 0 && nMost >= 0 ) ) )
            return false;
          return o.nPos >= nLeast && o.nPos <= nMost;
        }
        if ( nWidth < 0 || nWidth > INT_MAX || o.nPage < 0 || o.nLine < 0 )
          return false;
        INT64 nHighest = o.nUpper;
        if ( eKind == Kind::ScrollBar )
        {
          if ( o.nPage > nWidth + 1 )
            return false;
          if ( o.nPage > 0 )
            nHighest -= o.nPage - 1;
        }
        return o.nPos >= o.nLower && o.nPos <= nHighest;
    }

    BOOL
    Write ( const Range& o, Kind eKind, P3PmsgItem& oItemRange )
    {
        // NOTES: What could not be restored is not written
        if ( !Valid ( o, eKind ) )
          return FALSE;
        try
        {
          oItemRange.r_Attr().DeclareItem ( L"Lower", P3PmsgData((INT32)o.nLower), true );
          oItemRange.r_Attr().DeclareItem ( L"Upper", P3PmsgData((INT32)o.nUpper), true );
          oItemRange.r_Attr().DeclareItem ( L"Pos",   P3PmsgData((INT32)o.nPos),   true );
          if ( eKind == Kind::Spin )
            oItemRange.r_Attr().DeclareItem ( L"Base", P3PmsgData((INT32)o.nBase), true );
          else
            oItemRange.r_Attr().DeclareItem ( L"Page", P3PmsgData((INT32)o.nPage), true );
          if ( eKind == Kind::Slider )
            oItemRange.r_Attr().DeclareItem ( L"Line", P3PmsgData((INT32)o.nLine), true );
          CControl_WriteLayoutVersion ( oItemRange, CRangeCtrl_LayoutVersion );
          return TRUE;
        }
        catch_pP2Pevent_Cancel
        catch_pCException_Cancel
        catch_ALL_Cancel
        return FALSE;
    }

    //
    //  Reads and validates a body
    //  NOTES: Rules 3 and 4 (FixMe.md): every type and range is checked
    //         here, and the body is only read
    bool
    Read ( const P3PmsgItem& oItemRange, Kind eKind, Range& o )
    {
        o = Range ( );
        try
        {
          bool bPresent = false;
          if ( !CControl_CheckLayoutVersion ( oItemRange, CRangeCtrl_LayoutVersion ) ||
               !CControl_ReadAttrInt ( oItemRange, L"Lower", o.nLower, bPresent )    ||
               !CControl_ReadAttrInt ( oItemRange, L"Upper", o.nUpper, bPresent )       )
            return false;
          o.nPos = o.nLower;
          if ( eKind == Kind::Slider )
            o.nPage = (int)max ( ( (INT64)o.nUpper - o.nLower ) / 5, (INT64)1 );
          if ( !CControl_ReadAttrInt ( oItemRange, L"Pos", o.nPos, bPresent ) )
            return false;
          if ( eKind == Kind::Spin )
          {
            if ( !CControl_ReadAttrInt ( oItemRange, L"Base", o.nBase, bPresent ) )
              return false;
          }
          else
          if ( !CControl_ReadAttrInt ( oItemRange, L"Page", o.nPage, bPresent ) )
            return false;
          if ( eKind == Kind::Slider &&
               !CControl_ReadAttrInt ( oItemRange, L"Line", o.nLine, bPresent ) )
            return false;
          return Valid ( o, eKind );
        }
        catch_pP2Pevent_Cancel
        catch_pCException_Cancel
        catch_ALL_Cancel
        return false;
    }
}

//
//  Serialise and deserialise the three controls
//  NOTES: Rules 1 to 4 (FixMe.md): a restore replaces, validates everything
//         first, trusts nothing in the body, and only reads it.
//
//  Parameters:  The control
//               Object to be serialised, or deserialised into
//
//               P3PmsgItem& oItemRange
//               Serialisation item; layout in CRangeCtrl_Ext.h
//
//  Returns:     BOOL
//               TRUE, or FALSE when the control is not a window, its state
//               cannot be written, or the body was rejected and the control
//               left as it was
MsgcoreMFC_EXT BOOL
CSliderCtrl_Serialise ( CSliderCtrl& oCSlider, P3PmsgItem& oItemRange )
{
    if ( !::IsWindow ( oCSlider.GetSafeHwnd() ) )
      return FALSE;
    Range o;
    o.nLower = oCSlider.GetRangeMin ( );
    o.nUpper = oCSlider.GetRangeMax ( );
    o.nPos   = oCSlider.GetPos ( );
    o.nPage  = oCSlider.GetPageSize ( );
    o.nLine  = oCSlider.GetLineSize ( );
    return Write ( o, Kind::Slider, oItemRange );
}
MsgcoreMFC_EXT BOOL
CSliderCtrl_Deserialise ( CSliderCtrl& oCSlider, const P3PmsgItem& oItemRange )
{
    Range o;
    if ( !::IsWindow ( oCSlider.GetSafeHwnd() ) || !Read ( oItemRange, Kind::Slider, o ) )
      return FALSE;
    oCSlider.SetRangeMin ( o.nLower, FALSE );
    oCSlider.SetRangeMax ( o.nUpper, FALSE );
    oCSlider.SetPageSize ( o.nPage );
    oCSlider.SetLineSize ( o.nLine );
    oCSlider.SetPos ( o.nPos );
    oCSlider.Invalidate ( );
    return TRUE;
}

MsgcoreMFC_EXT BOOL
CSpinButtonCtrl_Serialise ( CSpinButtonCtrl& oCSpin, P3PmsgItem& oItemRange )
{
    if ( !::IsWindow ( oCSpin.GetSafeHwnd() ) )
      return FALSE;
    Range o;
    BOOL  bError = FALSE;
    oCSpin.GetRange32 ( o.nLower, o.nUpper );
    o.nPos  = oCSpin.GetPos32 ( &bError );
    o.nBase = (int)oCSpin.GetBase ( );
    // NOTES: The error is about the buddy's text, so means nothing without one
    if ( bError && oCSpin.SendMessage ( UDM_GETBUDDY ) )
      return FALSE;
    return Write ( o, Kind::Spin, oItemRange );
}
MsgcoreMFC_EXT BOOL
CSpinButtonCtrl_Deserialise ( CSpinButtonCtrl& oCSpin, const P3PmsgItem& oItemRange )
{
    Range o;
    if ( !::IsWindow ( oCSpin.GetSafeHwnd() ) || !Read ( oItemRange, Kind::Spin, o ) )
      return FALSE;
    oCSpin.SetRange32 ( o.nLower, o.nUpper );
    oCSpin.SetBase ( o.nBase );
    oCSpin.SetPos32 ( o.nPos );
    return TRUE;
}

MsgcoreMFC_EXT BOOL
CScrollBar_Serialise ( CScrollBar& oCScrollBar, P3PmsgItem& oItemRange )
{
    if ( !::IsWindow ( oCScrollBar.GetSafeHwnd() ) )
      return FALSE;
    SCROLLINFO oInfo = { sizeof(oInfo) };
    if ( !oCScrollBar.GetScrollInfo ( &oInfo, SIF_RANGE | SIF_PAGE | SIF_POS ) || oInfo.nPage > INT_MAX )
      return FALSE;
    Range o;
    o.nLower = oInfo.nMin;
    o.nUpper = oInfo.nMax;
    o.nPos   = oInfo.nPos;
    o.nPage  = (int)oInfo.nPage;
    return Write ( o, Kind::ScrollBar, oItemRange );
}
MsgcoreMFC_EXT BOOL
CScrollBar_Deserialise ( CScrollBar& oCScrollBar, const P3PmsgItem& oItemRange )
{
    Range o;
    if ( !::IsWindow ( oCScrollBar.GetSafeHwnd() ) || !Read ( oItemRange, Kind::ScrollBar, o ) )
      return FALSE;
    SCROLLINFO oInfo = { sizeof(oInfo) };
    oInfo.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    oInfo.nMin  = o.nLower;
    oInfo.nMax  = o.nUpper;
    oInfo.nPage = (UINT)o.nPage;
    oInfo.nPos  = o.nPos;
    oCScrollBar.SetScrollInfo ( &oInfo );
    return TRUE;
}
