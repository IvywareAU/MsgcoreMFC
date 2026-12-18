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
//  CReBarCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  CReBarCtrl layout serialisation
//  NOTES: The order, widths, line breaks and visibility of the bands a rebar
//         already has.  It creates no band, because a body has not got the
//         window inside it
//       : The body layout.  The item's own name and data are the caller's.
//           Desc  one item per band, in order, hidden ones included
//                   name = Band; for a reader only
//                   data = the band's ID (INT32), see below
//                   Attr cx    = width asked for in 1/96 inch (INT32),
//                          0..CReBarCtrl_MaxWidth; required
//                        state = RBBS_BREAK, RBBS_HIDDEN or both (INT32);
//                          absent reads as neither
//           Attr  v      = layout version (INT32), CReBarCtrl_LayoutVersion;
//                          absent reads as 1, newer is rejected
//       : A band's ID is its wID or, when that is 0, the control ID of its
//         child window: CReBar::AddBar gives every band the wID 0.  Two bands
//         with the same ID cannot be told apart, so such a rebar is refused
//         both ways: give each child its own control ID
//       : A body that names a band the rebar does not have is rejected
//       : A band the body does NOT name is hidden, after the others, not
//         deleted: a later body can bring it back.  So does a program that
//         has gained a band since the body was saved, until it shows the band
//       : cx is the width asked for, not the one shown: the control stretches
//         the last band of a line to the end and shrinks others to fit.  So
//         a body restores the same layout in a rebar of another width
//       : Not carried: child windows, texts, pictures, colours, minimum and
//         ideal sizes, and the other band styles
//       : CReBarCtrl_Deserialise validates the whole body before touching
//         the control, and never writes to the body.  It returns the number
//         of entries in the body, or -1 when it is rejected or the control
//         refuses it, with the rebar unchanged
//       : CReBarCtrl_Serialise returns the number of entries written, or -1
//         when the body could not be built; it must not then be used
constexpr int CReBarCtrl_SerialiseMax  = 256;
constexpr int CReBarCtrl_MaxWidth      = 32767;
constexpr int CReBarCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT int
CReBarCtrl_Serialise   ( CReBarCtrl& oCReBarCtrl, P3PmsgItem& oItemBar );
MsgcoreMFC_EXT int
CReBarCtrl_Deserialise ( CReBarCtrl& oCReBarCtrl, const P3PmsgItem& oItemBar );
