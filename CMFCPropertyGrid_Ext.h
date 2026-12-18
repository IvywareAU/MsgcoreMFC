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
//  CMFCPropertyGridCtrl value serialisation (FixMe.md phase 4, item 1)
//  NOTES: Not named CMFCPropertyGridCtrl_Ext.h: TargetcoreMFC has a header
//         of that name, which would hide this one from its own sources
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"
#include <afxpropertygridctrl.h>

//
//  A row the pair does not know
//  NOTES: The pair reads and writes the rows of MFC's own classes:
//         CMFCPropertyGridProperty (groups, and values of the types below),
//         CMFCPropertyGridFileProperty, ...ColorProperty and ...FontProperty.
//         A row of any other class, a class derived from one of those
//         included, keeps its value where the pair cannot see it, and so
//         does a plain row holding a variant type the layout has no cell
//         for.  Such a row's value goes through these functions instead.
//         Without a handler, or when its function returns FALSE, the save
//         fails (-1) and a body is rejected, so nothing is half sent.
//       : One cell per row: pfnSave sets oValue (NULL on entry).  The pair
//         still reads and writes the row's label and its sub-rows.
//       : pfnCheck is given a received cell and must not change anything:
//         every row of the body is checked before any is applied (rule 2).
//         pfnLoad is called only after every row has passed, and again with
//         the row's earlier value, from pfnSave, to undo an apply that fails
//         later on.  A pfnLoad that returns FALSE must leave its row as it
//         was: the rows before it are then undone.  The cell comes from the
//         body: rule 3 applies to it.
//       : pfnChanged, optional and for any row, is told of each row whose
//         value a body changed (not of a group only opened or closed), in
//         the body's order, once the whole body is in.  For a handler's row,
//         changed means its cell differs from what pfnSave gave before.  A
//         program that wants a hub's change to look like the user's sends
//         its grid's OnPropertyChanged from here
//       : TargetcoreMFC supplies one for its own row classes
typedef BOOL (*PFNPROPGRIDROWSAVE)  ( CMFCPropertyGridProperty& oProp, P3PmsgData& oValue, void *pvContext );
typedef BOOL (*PFNPROPGRIDROWCHECK) ( CMFCPropertyGridProperty& oProp, const P3PmsgData& oValue, void *pvContext );
typedef BOOL (*PFNPROPGRIDROWLOAD)  ( CMFCPropertyGridProperty& oProp, const P3PmsgData& oValue, void *pvContext );
typedef void (*PFNPROPGRIDROWCHANGED) ( CMFCPropertyGridProperty& oProp, void *pvContext );
struct CMFCPropertyGrid_RowHandler
{
    PFNPROPGRIDROWSAVE  pfnSave   = nullptr;
    PFNPROPGRIDROWCHECK pfnCheck  = nullptr;
    PFNPROPGRIDROWLOAD  pfnLoad   = nullptr;
    void               *pvContext = nullptr;
    PFNPROPGRIDROWCHANGED pfnChanged = nullptr;
};

//
//  CMFCPropertyGridCtrl serialisation
//  NOTES: The values a grid's rows already have, and which groups are open.
//         It adds and removes no row: the program builds the grid, with the
//         editors, option lists and ranges a body cannot carry
//       : The body layout.  The item's own name and data are the caller's.
//           Desc  one item per top-level row, in the grid's own order (not
//                 the alphabetical display order); each has its sub-rows in
//                 its own Desc, in the same form
//                   name = the row's label
//                   data = the row's value (below)
//                   Attr exp   = non-zero when the group is open (INT32);
//                                written for every group with sub-rows;
//                                absent leaves the group as it is
//                        color = for a font row, its colour (UINT32);
//                                0xFFFFFFFF is none
//           Attr  v    = layout version (INT32), CMFCPropertyGrid_LayoutVersion;
//                        absent reads as 1, newer is rejected
//       : Values, as Msgcore's P2PmsgData_var maps them, so a row's cell has
//         the form of the store item a P2PropertiesWnd row was made from:
//           no value (VT_EMPTY), a group    NULL
//           VT_I1, VT_UI1, VT_I2, VT_UI2    INT08, UINT08, INT16, UINT16
//           VT_I4 or VT_INT, VT_UI4 or VT_UINT  INT32, UINT32
//           VT_I8, VT_UI8                   INT64, UINT64
//           VT_R4, VT_R8, VT_DATE           FLOAT, DOUBLE, DOUBLE
//           VT_BOOL                         BOOL
//           VT_BSTR                         wide string, at most 32,767
//                                           characters
//           colour row                      UINT32 COLORREF; 0xFFFFFFFF is
//                                           automatic
//           font row                        a LOGFONTW blob, lfHeight and
//                                           lfWidth in 1/96 inch
//                                           (MsgcoreUiLayouts R10)
//         A received cell is checked against the row's own type, not
//         converted from any other: an integer of any width that fits, FLOAT
//         or DOUBLE for a real number or date, a wide string or NULL (empty)
//         for text.  A value outside the row's option list, when the row
//         takes only those (IsAllowEdit FALSE), or outside its spin range, is
//         rejected.  A group's cell must be NULL.
//       : A label of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the label.
//       : Rows are found by label path.  Two rows with the same label under
//         one parent are told apart by order: the second item with that
//         label is the second row with it.  A body naming a row the grid has
//         not got is rejected.  A row the body does not name is left alone.
//       : CMFCPropertyGrid_Deserialise sets values as SetValue does: the grid
//         sends no AFX_WM_PROPERTY_CHANGED, which is for the user's changes.
//         It validates the whole body before touching the grid, never writes
//         to the body, and undoes what it applied when a row handler fails.
//         It returns the number of rows the body named, at every level, or
//         -1.  An empty body names none and changes nothing.
//       : CMFCPropertyGrid_Serialise returns the number of rows written, or
//         -1 when the grid has a row it cannot write (above) or the body
//         could not be built; it must not then be used.
//       : Not carried: descriptions, enabled and shown states, the selected
//         row, alphabetical mode and the scroll position.  A row with an edit
//         mask gets the value whatever the mask says.
//       : More than CMFCPropertyGrid_SerialiseMax rows in all, or rows nested
//         deeper than CMFCPropertyGrid_SerialiseMaxDepth (a top-level row is
//         at depth 1), are refused by both functions.
constexpr int CMFCPropertyGrid_SerialiseMax      = 65535;
constexpr int CMFCPropertyGrid_SerialiseMaxDepth = 64;
constexpr int CMFCPropertyGrid_LayoutVersion     = 1;
MsgcoreMFC_EXT int
CMFCPropertyGrid_Serialise   ( CMFCPropertyGridCtrl& oGrid, P3PmsgItem& oItemGrid
                             , const CMFCPropertyGrid_RowHandler *pHandler = nullptr );
MsgcoreMFC_EXT int
CMFCPropertyGrid_Deserialise ( CMFCPropertyGridCtrl& oGrid, const P3PmsgItem& oItemGrid
                             , const CMFCPropertyGrid_RowHandler *pHandler = nullptr );
