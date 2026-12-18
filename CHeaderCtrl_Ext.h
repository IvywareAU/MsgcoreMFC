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
//  CHeaderCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  CHeaderCtrl operational helpers
//  NOTES: Moved here from CListCtrl_Ext, whose header still includes this one
//       : CHeaderCtrl_GetItemText was declared without its column until
//         4.0.0.0, a form that was never defined, so no caller could link.
//         The exported name has always been this one
MsgcoreMFC_EXT BOOL
CHeaderCtrl_GetItemText ( CHeaderCtrl *pHeader, int nColumn, CString& strItemText );
MsgcoreMFC_EXT int
CHeaderCtrl_FindItemLPARAM( CHeaderCtrl *pHeader, LPARAM lParam );
MsgcoreMFC_EXT BOOL
CHeaderCtrl_SetItemLPARAM( CHeaderCtrl *pHeader, int nColm, LPARAM lParam );

//
//  CHeaderCtrl layout serialisation
//  NOTES: The layout of the columns a header already has: widths, display
//         order and sort arrows.  It neither adds nor removes columns, and
//         does not carry their texts
//       : Body layout, shared with CListCtrl_SerialiseHeader.  Every array is
//         a BLOB of 32-bit ints, and a column is named by its index
//           data           [0] the column count n, at most
//                          CHeaderCtrl_SerialiseMax; [1..n] widths in
//                          1/96 inch (CWnd_LayoutDpi), 0..CHeaderCtrl_MaxWidth
//           Attr  v      = layout version (INT32), CHeaderCtrl_LayoutVersion;
//                          absent reads as 1, newer is rejected
//                 Order  = n ints: the column shown at each position, left to
//                          right; each column once
//                 Sort   = n ints: each column's arrow, 1 up, -1 down, 0 none
//       : Order and Sort are optional, because bodies written before 4.0.0.0
//         have only the widths.  Absent, the header keeps the order or the
//         arrows it has.  A reader of that age ignores both
//       : A header with another number of columns than the body, as after a
//         program gained one, takes the widths of the columns both have and
//         keeps its own order and arrows
//       : CHeaderCtrl_Serialise writes the first CHeaderCtrl_SerialiseMax
//         columns, and then neither Order nor Sort.  A width over
//         CHeaderCtrl_MaxWidth is written as that
//       : CHeaderCtrl_Deserialise validates the whole body before touching
//         the control, and never writes to the body.  It returns FALSE, with
//         the control unchanged, when the body is rejected or the parent
//         refuses a change (HDN_ITEMCHANGING)
//       : An arrow is only a picture.  Sorting the rows is the program's work
constexpr int CHeaderCtrl_SerialiseMax  = 512;
constexpr int CHeaderCtrl_MaxWidth      = 32767;
constexpr int CHeaderCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT BOOL
CHeaderCtrl_Serialise   ( CHeaderCtrl& oCHeaderCtrl, P3PmsgItem& oItemHeader );
MsgcoreMFC_EXT BOOL
CHeaderCtrl_Deserialise ( CHeaderCtrl& oCHeaderCtrl, const P3PmsgItem& oItemHeader );
