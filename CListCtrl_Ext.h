// Copyright © 2007, 2013, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  CListCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  CListCtrl operational helpers
//  NOTES: Static functions are just simpler
MsgcoreMFC_EXT int
CListCtrl_FormatItem ( CListCtrl& oCListCtrl, int nRow, int nColumn
                     , LPCTSTR lpszFormat, ... );

MsgcoreMFC_EXT void
CListCtrl_DeleteAllColumns ( CListCtrl& oCListCtrl );

MsgcoreMFC_EXT void
CListCtrl_ClearTextSubItem ( CListCtrl& oCListCtrl, int nItem, int nSubItem );

MsgcoreMFC_EXT void
CListCtrl_ClearTextAllSubItems ( CListCtrl& oCListCtrl, int nItem );

MsgcoreMFC_EXT void
CListCtrl_DeselectAllItems ( CListCtrl& oCListCtrl );

MsgcoreMFC_EXT BOOL
CListCtrl_SwapItems ( CListCtrl& oCListCtrl, int nItem1, int nItem2);

//
//  CListCtrl style management
//  NOTES: Static functions are just simpler
MsgcoreMFC_EXT DWORD
CListCtrl_GridLines ( CListCtrl& oCListCtrl, BOOL bEoD );

//
//  CHeaderCtrl operational helpers
MsgcoreMFC_EXT BOOL
CHeaderCtrl_GetItemText ( CHeaderCtrl *pHeader, CString& strItemText );
MsgcoreMFC_EXT int
CHeaderCtrl_FindItemLPARAM( CHeaderCtrl *pHeader, LPARAM lParam );
MsgcoreMFC_EXT int
CHeaderCtrl_SetItemLPARAM( CHeaderCtrl *pHeader, int nColm, LPARAM lParam );

//
//  P2Pmsg - CListCtrl operational helpers
//  NOTES: Static function set for injecting P2Pmsg data sets into
//         CListCtrl objects
MsgcoreMFC_EXT BOOL
CListCtrl_MakeColumns ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemColumns );
MsgcoreMFC_EXT BOOL
CListCtrl_InsertRow ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemColumns );

//
//  P2Pmsg - CListCtrl serialisation helpers
//  NOTES: Static function for serialising and deserialising header sizeng etc
//       : Body layout: the item's data is a BLOB of ints, [0] the column
//         count n (at most 512) and [1..n] the column widths in pixels.
//         Attribute v is the layout version (CListCtrl_HeaderLayoutVersion);
//         absent reads as 1, newer is rejected.
//       : CListCtrl_DeserialiseHeader validates the whole blob (count against
//         stored size, widths 0..32767) before applying anything, and
//         returns FALSE leaving the control unchanged when it does not
//         validate.  Columns beyond the control's own count are ignored.
MsgcoreMFC_EXT BOOL
CListCtrl_SerialiseHeader   ( CListCtrl& oCListCtrl, P3PmsgItem& oItemHeader );
MsgcoreMFC_EXT BOOL
CListCtrl_DeserialiseHeader ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemHeader );

//
//  P2Pmsg - CListCtrl content serialisation
//  NOTES: The whole list: columns, rows, item data, selection and focus.
//         CListCtrl_SerialiseHeader stays as the header-only subset.
//       : Body layout, as written by CListCtrl_Serialise and read by
//         CListCtrl_Deserialise:
//           Attr  v       = layout version (INT32), CListCtrl_LayoutVersion;
//                           absent reads as 1, newer is rejected
//                 Focus   = focused row (INT32), -1 for none; absent reads
//                           as none
//           Desc  Columns   one item per column, in column index order
//                             name = header text
//                             data = width in pixels (INT32), 0..32767
//                             Attr fmt = LVCFMT_LEFT, _RIGHT or _CENTER
//                                        (INT32); absent reads as LEFT
//                                  pos = display position (INT32); either
//                                        every column has one and together
//                                        they are 0..n-1, or none has
//                 Rows      one item per row, in row order
//                             name = text of column 0
//                             data = item data, as CComboBox writes it
//                             Attr sel = non-zero when selected (INT32)
//                             Desc one item per further column, from
//                                  column 1; name = cell text.  Fewer than
//                                  the columns leaves the rest empty; more
//                                  is rejected
//       : A text of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the text.
//       : An absent Columns or Rows reads as empty: the body describes the
//         whole list (rule 1), so a body with no rows clears the rows.
//       : CListCtrl_Deserialise REPLACES the control's columns and rows,
//         validates the whole body before touching the control, and never
//         writes to the body.  It returns the number of rows applied, or -1
//         when the body is rejected, in which case the control is unchanged.
//         CListCtrl_Serialise returns the number of rows written, or -1.
constexpr int CListCtrl_HeaderLayoutVersion   = 1;
constexpr int CListCtrl_LayoutVersion         = 1;
constexpr int CListCtrl_DeserialiseMaxColumns = 512;
constexpr int CListCtrl_DeserialiseMaxRows    = 65535;
constexpr int CListCtrl_DeserialiseMaxWidth   = 32767;
MsgcoreMFC_EXT int
CListCtrl_Serialise   ( CListCtrl& oCListCtrl, P3PmsgItem& oItemList );
MsgcoreMFC_EXT int
CListCtrl_Deserialise ( CListCtrl& oCListCtrl, const P3PmsgItem& oItemList );
