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
//  CSliderCtrl, CSpinButtonCtrl and CScrollBar extension prototypes and
//  definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  Serialisation of the controls that show a position in a range
//  NOTES: One body layout for the three, so a body written by one is read by
//         another, which ignores the fields it has no use for.  The item's
//         own name and data are the caller's.
//           Attr  v     = layout version (INT32), CRangeCtrl_LayoutVersion;
//                         absent reads as 1, newer is rejected
//                 Lower = bottom of the range (INT32); absent reads as 0
//                 Upper = top of the range (INT32); absent reads as 100
//                 Pos   = position (INT32); absent reads as Lower
//                 Page  = page size (INT32), not negative.  Slider and
//                         scroll bar only; absent reads as a fifth of the
//                         range, at least 1, for a slider (as Windows
//                         starts it), and as 0 for a scroll bar
//                 Line  = line size (INT32), not negative.  Slider only;
//                         absent reads as 1
//                 Base  = 10 or 16 (INT32).  Spin button only; absent reads
//                         as 10
//         Every field has a default, so a body describes the whole control
//         (rule 1).
//       : Lower may be above Upper for a spin button only, where it turns
//         the arrows round.  A slider's or scroll bar's range may be empty
//         (Lower equal to Upper) but not wider than 2,147,483,647.
//       : Base 16 is refused, both ways, with a range that crosses zero: a
//         spin button cannot hold a position in one (it compares without
//         sign, and moves the position to one end).
//       : Pos must be in the range.  With a Page, a scroll bar's highest
//         position is Upper - Page + 1, and Page is at most the number of
//         positions; a body past either is rejected, not moved.
//       : Not carried: a slider's tick marks and selection, which Windows
//         cannot report in full, a spin button's acceleration, and a scroll
//         bar's disabled arrows.
//       : A spin button with a buddy takes its position from the buddy's
//         text.  While that is not a number in the range,
//         CSpinButtonCtrl_Serialise returns FALSE.  Restoring a position
//         changes the buddy's text as SetPos32 does (UDS_SETBUDDYINT).
//       : Each _Deserialise validates the whole body before touching the
//         control and never writes to the body, and tells the parent
//         nothing.  All return TRUE, or FALSE for a body rejected (the
//         control unchanged) or a control that is not a window.
constexpr int CRangeCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT BOOL
CSliderCtrl_Serialise       ( CSliderCtrl& oCSlider, P3PmsgItem& oItemRange );
MsgcoreMFC_EXT BOOL
CSliderCtrl_Deserialise     ( CSliderCtrl& oCSlider, const P3PmsgItem& oItemRange );
MsgcoreMFC_EXT BOOL
CSpinButtonCtrl_Serialise   ( CSpinButtonCtrl& oCSpin, P3PmsgItem& oItemRange );
MsgcoreMFC_EXT BOOL
CSpinButtonCtrl_Deserialise ( CSpinButtonCtrl& oCSpin, const P3PmsgItem& oItemRange );
MsgcoreMFC_EXT BOOL
CScrollBar_Serialise        ( CScrollBar& oCScrollBar, P3PmsgItem& oItemRange );
MsgcoreMFC_EXT BOOL
CScrollBar_Deserialise      ( CScrollBar& oCScrollBar, const P3PmsgItem& oItemRange );
