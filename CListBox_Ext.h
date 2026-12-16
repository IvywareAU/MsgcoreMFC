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
//  CListBox and CCheckListBox extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CListBox serialisation, CCheckListBox included
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Desc  one item per entry, in display order
//                   name = entry text
//                   data = item data, as CComboBox_Serialise writes it
//                   Attr sel = non-zero when selected (INT32)
//                        chk = 0 unchecked, 1 checked, 2 indeterminate
//                              (INT32, the BST_ values); absent reads as 0
//                        dis = non-zero when the entry is disabled (INT32);
//                              absent reads as enabled
//           Attr  v      = layout version (INT32), CListBox_LayoutVersion;
//                          absent reads as 1, newer is rejected
//                 CurSel = selected index (INT32), -1 for none; absent
//                          reads as none
//                 Caret  = index of the entry with the focus rectangle
//                          (INT32); absent or -1 reads as the first entry.
//                          Applied to a multiple-selection box only
//       : A text of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the text.
//       : What is selected is the entry CurSel names AND every entry with
//         sel.  CListBox_Serialise writes CurSel for a single-selection box
//         and sel for a multiple-selection one (whose CurSel is then -1), so
//         a CComboBox body is also a valid body for a list box.
//       : chk and dis exist only in a CCheckListBox.  Both functions find
//         out at run time whether oCListBox is one, so it must be the
//         program's own object: MFC keeps the checks behind it, and a
//         CListBox wrapped round a check list's handle does not see them.
//       : Rejected, because the control could not show it: more than one
//         selected entry for a single-selection box, any for an LBS_NOSEL
//         one, a non-zero chk or dis for a plain list box, and chk 2 for a
//         two-state check list.
//       : Both refuse (-1) an owner-drawn box without LBS_HASSTRINGS: its
//         entries are the program's own data, not text.
//       : CListBox_Deserialise REPLACES the control's contents, keeps the
//         body's order even in an LBS_SORT box, validates the whole body
//         before touching the control, and never writes to the body.  It
//         returns the number of entries applied, or -1 when the body is
//         rejected, in which case the control is unchanged.
//       : CListBox_Serialise returns the number of entries written, or -1
//         when the body could not be built; it must not then be used.
//       : A body with more than CListBox_DeserialiseMax entries is rejected.
constexpr int CListBox_DeserialiseMax = 32767;
constexpr int CListBox_LayoutVersion  = 1;
MsgcoreMFC_EXT int
CListBox_Serialise   ( CListBox& oCListBox, P3PmsgItem& oItemList );
MsgcoreMFC_EXT int
CListBox_Deserialise ( CListBox& oCListBox, const P3PmsgItem& oItemList );
