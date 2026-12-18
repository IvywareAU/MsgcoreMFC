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
//  CStatusBarCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  CStatusBarCtrl serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Desc  one item per part, left to right; at least one
//                   name = the part's text
//                   data = its right edge in 1/96 inch from the bar's left
//                          (INT32), 0..CStatusBarCtrl_MaxEdge and never less
//                          than the edge before.  The last part may have -1:
//                          it reaches the end of the bar
//                   Attr style = how it is drawn (INT32): 0 sunken,
//                          SBT_NOBORDERS or SBT_POPOUT, each with or without
//                          SBT_RTLREADING; absent reads as 0
//           Attr  v      = layout version (INT32),
//                          CStatusBarCtrl_LayoutVersion; absent reads as 1,
//                          newer is rejected
//       : A text of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the text.
//       : Not carried: icons, tooltips, colours, and simple mode with its
//         text.  A part that stays keeps its icon
//       : A bar in simple mode answers for every part with its one simple
//         text.  So both functions leave simple mode while they work and then
//         put it back, and its parent sees SBN_SIMPLEMODECHANGE
//       : An owner-drawn part has data of its program's instead of a text, so
//         a bar with one is refused both ways
//       : CStatusBarCtrl_Deserialise REPLACES the parts, validates the whole
//         body before touching the control, and never writes to the body.  It
//         returns the number of parts the bar now has, or -1 when the body is
//         rejected or the bar refuses it, with the bar unchanged
//       : CStatusBarCtrl_Serialise returns the number of parts written, or -1
//         when the body could not be built; it must not then be used
//       : For the bar of a CStatusBar, MFC keeps the panes itself and lays
//         them out again whenever the frame is resized: set those with
//         SetPaneText and SetPaneInfo
constexpr int CStatusBarCtrl_SerialiseMax  = 255;      // Windows uses part 255 for the simple text
constexpr int CStatusBarCtrl_MaxEdge       = 32767;
constexpr int CStatusBarCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT int
CStatusBarCtrl_Serialise   ( CStatusBarCtrl& oCStatusBarCtrl, P3PmsgItem& oItemBar );
MsgcoreMFC_EXT int
CStatusBarCtrl_Deserialise ( CStatusBarCtrl& oCStatusBarCtrl, const P3PmsgItem& oItemBar );
