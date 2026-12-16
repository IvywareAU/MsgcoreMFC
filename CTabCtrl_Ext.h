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
//  CTabCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CTabCtrl serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Desc  one item per tab, in display order
//                   name = tab text
//                   data = item data (lParam), as CComboBox_Serialise
//                          writes it
//           Attr  v      = layout version (INT32), CTabCtrl_LayoutVersion;
//                          absent reads as 1, newer is rejected
//                 CurSel = index of the current tab (INT32), -1 for none;
//                          absent reads as none
//       : A text of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the text.
//       : The body is the tabs, not the pages: a tab control does not know
//         what its program shows for each tab.
//       : Windows does not notify the parent when a program changes the
//         current tab, so CTabCtrl_Deserialise does not either.  A program
//         that calls it must show the page for GetCurSel() itself, as after
//         its own SetCurSel.
//       : Not carried: images, tooltips, and the pressed or highlighted
//         state of a button.  A body whose tabs (texts and item data, in
//         order) are the ones the control already has only moves the current
//         tab, so their images stay.  Any other body replaces the tabs, and
//         the new ones have no image.
//       : CTabCtrl_Deserialise REPLACES the control's contents, validates
//         the whole body before touching the control, and never writes to
//         the body.  It returns the number of tabs the control now has, or
//         -1 when the body is rejected, in which case the control is
//         unchanged.
//       : CTabCtrl_Serialise returns the number of tabs written, or -1 when
//         the body could not be built; it must not then be used.
//       : More than CTabCtrl_SerialiseMax tabs are refused by both.
//       : NOT for a control whose program called SetItemExtra: its item data
//         is then a block of that size, and Windows offers no way to ask.
constexpr int CTabCtrl_SerialiseMax  = 1024;
constexpr int CTabCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT int
CTabCtrl_Serialise   ( CTabCtrl& oCTabCtrl, P3PmsgItem& oItemTabs );
MsgcoreMFC_EXT int
CTabCtrl_Deserialise ( CTabCtrl& oCTabCtrl, const P3PmsgItem& oItemTabs );
