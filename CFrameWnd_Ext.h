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
//  CFrameWnd extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  Control bar state serialisation
//  NOTES: Where a frame's control bars are docked or float, and which are
//         shown: what CFrameWnd::SaveBarState keeps, without the registry.
//         One pair for the frame, not one per bar, because a bar's place is
//         only its place among the others.  It serves every CControlBar:
//         CToolBar with CDlgToolBar, CStatusBar, CReBar and CDialogBar
//       : The body layout.  The item's own name and data are the caller's.
//         All numbers are INT32, and an attribute may be left out when it has
//         the value in brackets.
//           Desc  Dock   a side of the frame that has bars; data = its ID,
//                        AFX_IDW_DOCKBAR_TOP, _LEFT, _RIGHT or _BOTTOM
//                 Float  a floating window; data = 0
//                   Attr x, y  = top left of its inside, on the screen [0]
//                        horz  = 1 when it lies, 0 when it stands [1]
//                 Each of these has its bars as Desc, in order:
//                   Bar  a bar; data = its control ID
//                   Row  starts a new row
//                   Was  where a bar goes back to when it is docked again;
//                        data = its control ID
//                 Bar    a control bar; data = its control ID
//                   Attr vis   = 1 shown, 0 hidden [1]
//                        mru   = width of a bar that wraps [32767, none]
//                      and for a bar in a Dock or a Float
//                        x, y  = top left within it; required there
//                        dock  = the side it was last docked at [0, none]
//                        dl, dt, dr, db = its rectangle there [0]
//                        fstyle = CBRS_ style of its last floating window
//                          [CBRS_ALIGN_TOP]
//                        fx, fy = and its place [none yet]
//           Attr  v      = layout version (INT32), CFrameWnd_BarStateVersion;
//                          absent reads as 1, newer is rejected
//                 cx, cy = screen size the places are for [this screen's]
//       : Every place, size and rectangle, and cx, cy, is in 1/96 inch
//         (CWnd_LayoutDpi for the frame).  mru 32767 is no width, and is
//         kept as it is
//       : Bars are recognised by control ID.  A frame with two alike, or one
//         with the ID 0, is refused both ways.  CToolBar::Create gives every
//         toolbar AFX_IDW_TOOLBAR unless told otherwise
//       : A body is rejected when it names a bar the frame does not have, or
//         twice; puts a bar in two places, or in none when it is docked now;
//         uses a side the frame or the bar has not been enabled for; or
//         floats a bar in a frame without EnableDocking.  Call EnableDocking
//         for the frame and its bars first, as for LoadBarState
//       : A bar the body does NOT name is left alone, as by LoadBarState, so
//         one that is new in a program is seen although the body is older.  It
//         stays shown or hidden, and docked or floating, where it is; on a
//         side the body arranges, it comes in a row after the body's bars.
//         A Was for such a bar is ignored
//       : As with LoadBarState, places are scaled to another screen size, and
//         a floating window that would be off every screen is brought back
//       : Not carried: what is inside a bar.  CToolBarCtrl, CStatusBarCtrl
//         and CReBarCtrl have pairs of their own
//       : CFrameWnd_DeserialiseBarState validates the whole body before
//         touching the frame, and never writes to the body.  It returns the
//         number of bars in the body, or -1 when it is rejected or a floating
//         window cannot be created, with the bars put back
//       : CFrameWnd_SerialiseBarState returns the number of bars written, or
//         -1 when the body could not be built; it must not then be used
constexpr int CFrameWnd_BarStateMax     = 256;
constexpr int CFrameWnd_BarStateVersion = 1;
MsgcoreMFC_EXT int
CFrameWnd_SerialiseBarState   ( CFrameWnd& oCFrameWnd, P3PmsgItem& oItemBars );
MsgcoreMFC_EXT int
CFrameWnd_DeserialiseBarState ( CFrameWnd& oCFrameWnd, const P3PmsgItem& oItemBars );
