// Copyright © 2006, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  CComboBox extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CComboBox helpers
//  NOTES: Static functions are just simpler
MsgcoreMFC_EXT CString
CComboBox_GetCurSelText ( CComboBox& oCComboBox );
MsgcoreMFC_EXT DWORD_PTR
CComboBox_GetCurSelData ( CComboBox& oCComboBox );
MsgcoreMFC_EXT int
CComboBox_InsertStringData ( CComboBox& oCComboBox, LPCTSTR lpszString, DWORD_PTR dwItemData );

//
//  CComboBox serialisation
//  NOTES: Body layout, as written by CComboBox_Serialise and read by
//         CComboBox_Deserialise:
//           Desc  one item per entry, in display order
//                   name = entry text
//                   data = item data (UINT64 in a 64-bit build, a 32-bit
//                          integer in a 32-bit build; NULL reads as 0)
//           Attr  v      = layout version (INT32), CComboBox_LayoutVersion;
//                          absent reads as 1, newer is rejected
//                 CurSel = selected index (INT32), -1 for none; absent
//                          reads as none
//       : A text of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the text.
//       : CComboBox_Serialise returns the number of entries written, or -1
//         when the body could not be built; it must not then be used.
//       : CComboBox_Deserialise REPLACES the control's contents, validates
//         the whole body before touching the control, and never writes to
//         the body.  It returns the number of entries applied, or -1 when
//         the body is rejected, in which case the control is unchanged.
//       : A body with more than CComboBox_DeserialiseMax entries is rejected.
constexpr int CComboBox_DeserialiseMax  = 32767;
constexpr int CComboBox_LayoutVersion   = 1;
MsgcoreMFC_EXT int
CComboBox_Serialise ( CComboBox& oCComboBox, P3PmsgItem& oItemCombo );
MsgcoreMFC_EXT int
CComboBox_Deserialise ( CComboBox& oCComboBox, const P3PmsgItem& oItemCombo );

//
//  CComboBoxEx serialisation
//  NOTES: CComboBox's layout, with more on each entry, so each reads the
//         other's bodies; a plain combo box shows no images.
//           Attr  img  = image index (INT32); absent or -1 reads as none
//                 simg = image index while selected (INT32); absent reads as
//                        img
//                 ovl  = overlay image, 0 none to 15 (INT32); absent reads
//                        as 0
//                 ind  = indent, 0 to 255 steps of 10 pixels (INT32); absent
//                        reads as 0
//       : The images themselves are the program's: only the indexes travel.
//         Where the control has an image list, an index past its end is
//         rejected.
//       : Text and images the program supplies on request (CBEN_GETDISPINFO)
//         are written as what it answered, and are fixed after a restore.
//       : NOT for a control whose item data is memory the program frees in
//         CBEN_DELETEITEM: the old entries are deleted, so it would be
//         freed, and the number in the body is put back as it stands.
//       : Returns, limits and the rest as for CComboBox.  What the user has
//         typed into an editable one is not carried by either.
MsgcoreMFC_EXT int
CComboBoxEx_Serialise ( CComboBoxEx& oCComboBoxEx, P3PmsgItem& oItemCombo );
MsgcoreMFC_EXT int
CComboBoxEx_Deserialise ( CComboBoxEx& oCComboBoxEx, const P3PmsgItem& oItemCombo );
