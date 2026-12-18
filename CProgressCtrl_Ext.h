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
//  CProgressCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CProgressCtrl serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Attr  v        = layout version (INT32), CProgressCtrl_LayoutVersion;
//                            absent reads as 1, newer is rejected
//                 Lower    = bottom of the range (INT32); absent reads as 0
//                 Upper    = top of the range (INT32), above Lower;
//                            absent reads as 100
//                 Pos      = position (INT32), Lower..Upper; absent reads
//                            as Lower
//                 State    = 1 normal, 2 error, 3 paused (INT32, the
//                            PBST_ values); absent reads as 1
//                 Marquee  = 1 for a marquee (moving, no position), else 0
//                            (INT32); absent reads as 0
//         Every field has a default, so a body describes the whole bar
//         (rule 1): an empty body is a normal bar at 0 of 0..100.
//       : State and Marquee need common controls version 6, which a program
//         gets from its manifest (the MFC wizard's stdafx.h adds it).  On an
//         older control, CProgressCtrl_Serialise writes State 1, and
//         CProgressCtrl_Deserialise rejects a body asking for error or
//         paused rather than showing a normal bar in their place.
//       : Marquee is the PBS_MARQUEE style, switched on and off with the
//         animation; Windows has no way to ask whether a marquee is moving,
//         so the style is the state.  Pos is kept while a marquee runs:
//         PBM_GETPOS answers 0 then, so the pair keeps the body's position
//         beside the bar, and CProgressCtrl_GetPos gives it (4.1.0; before,
//         the writer gave 0, MsgcoreUiLayouts F6).
//       : CProgressCtrl_Deserialise validates the whole body before touching
//         the control and never writes to the body.  Both return TRUE, or
//         FALSE for a body rejected (the control unchanged) or a control
//         that is not a window.
constexpr int CProgressCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT BOOL
CProgressCtrl_Serialise   ( CProgressCtrl& oCProgress, P3PmsgItem& oItemProgress );
MsgcoreMFC_EXT BOOL
CProgressCtrl_Deserialise ( CProgressCtrl& oCProgress, const P3PmsgItem& oItemProgress );

// The position the bar keeps, also while a marquee runs (where GetPos gives 0)
MsgcoreMFC_EXT int
CProgressCtrl_GetPos      ( CProgressCtrl& oCProgress );
