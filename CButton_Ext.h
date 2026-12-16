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
//  CButton extension prototypes and definitions
//  NOTES: Push buttons have no state to carry and get no pair: a click
//         travels as Ui.Command (FixMe.md, phase 2).
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CButton serialisation: one check box or radio button
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Attr  v      = layout version (INT32), CButton_LayoutVersion;
//                          absent reads as 1, newer is rejected
//                 Check  = 0 unchecked, 1 checked, 2 indeterminate (INT32,
//                          the BST_ values); absent reads as 0.
//                          Indeterminate only for a three-state check box.
//       : Both refuse (-1) a button that has no check state: push, default,
//         split and command-link buttons, group boxes and owner-drawn ones.
//       : CButton_Deserialise validates the body before touching the
//         button and never writes to the body.  Both return the check state
//         (0..2), or -1 when refused, in which case the button is unchanged.
//       : Radio buttons are better bound as a group (below): setting one
//         radio button's check does not clear the others in its group.
constexpr int CButton_LayoutVersion = 1;
MsgcoreMFC_EXT int
CButton_Serialise   ( CButton& oCButton, P3PmsgItem& oItemButton );
MsgcoreMFC_EXT int
CButton_Deserialise ( CButton& oCButton, const P3PmsgItem& oItemButton );

//
//  Radio group serialisation: the radio buttons nFirstID..nLastID of a parent
//  NOTES: The body layout.
//           Attr  v      = layout version (INT32), CButton_LayoutVersion
//                 Count  = number of buttons in the group (INT32).  A body
//                          whose Count differs from this group's is
//                          rejected: the two sides do not have the same
//                          group.  Absent: not checked.
//                 Sel    = index of the checked button, 0..Count-1, or -1
//                          for none (INT32); absent reads as -1
//       : The group is every ID from nFirstID to nLastID, at most
//         CButton_RadioGroupMax of them, and each must be a radio button
//         that is a child of oParent.  Otherwise both return FALSE.
//       : CButton_DeserialiseRadioGroup checks the one button and unchecks
//         the rest, validates the body first and never writes to it.  When
//         more than one is checked, CButton_SerialiseRadioGroup writes the
//         first.
//       : Both return TRUE, or FALSE when the group or the body is refused,
//         in which case no button is changed.
constexpr int CButton_RadioGroupMax = 256;
MsgcoreMFC_EXT BOOL
CButton_SerialiseRadioGroup   ( CWnd& oParent, UINT nFirstID, UINT nLastID
                              , P3PmsgItem& oItemGroup );
MsgcoreMFC_EXT BOOL
CButton_DeserialiseRadioGroup ( CWnd& oParent, UINT nFirstID, UINT nLastID
                              , const P3PmsgItem& oItemGroup );
