// Copyright © 2002, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  CTreeCtrl static function extensions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//  Callback functions for movement of item data
typedef LPARAM(*fptrCTreeCtrl_MoveItem)(CTreeCtrl* pTreeCtrl, HTREEITEM hItemSource, HTREEITEM hItemDest);
typedef LPARAM(*PFNMTICOPYDATA)(const CTreeCtrl& oTreeCtrl, HTREEITEM, LPARAM);

//
//  CTreeCtrl movement helpers
//  NOTES: Static functions are just simpler
MsgcoreMFC_EXT HTREEITEM
CTreeCtrl_MoveItem_ ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem, HTREEITEM hItemTo 
		               , BOOL bCopyOnly = FALSE, PFNMTICOPYDATA pfnCopyData = NULL
		               , HTREEITEM hItemPos = TVI_LAST );
MsgcoreMFC_EXT HTREEITEM
CTreeCtrl_MoveItem ( CTreeCtrl *pCTreeCtrl
                   , HTREEITEM hItem, HTREEITEM hItemParent, HTREEITEM hItemAfter
                   , fptrCTreeCtrl_MoveItem fptrMoveItem = 0 );

//
//  Expansion and contraction of items
//  NOTES: Asynchronous operations suitable fo use from TVN handlers
MsgcoreMFC_EXT void
CTreeCtrl_AsyncExpand ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem );
MsgcoreMFC_EXT void
CTreeCtrl_AsyncCollapse ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem );

//
//  CTreeCtrl navigation helpers
MsgcoreMFC_EXT HTREEITEM
CTreeCtrl_FindItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItemParent, LPCTSTR lpszItemName );

//
//  CTreeCtrl selection helpers
MsgcoreMFC_EXT void
CTreeCtrl_DeselectItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem );

//
//  Bold state management
MsgcoreMFC_EXT HTREEITEM
CTreeCtrl_BoldItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItemBold, HTREEITEM hItemUnbold = 0 );

class MsgcoreMFC_EXT SafeBoldItem
{
    public:
      SafeBoldItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItemBold, HTREEITEM hItemUnbold = 0 );
     ~SafeBoldItem ( );
    private:
      CTreeCtrl& m_oCTreeCtrl;
      HTREEITEM  m_hItemBold;
      HTREEITEM  m_hItemRestore;
};

//
//  CTreeCtrl serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Desc  one item per root of the tree, in display order; each has
//                 its children in its own Desc, in the same form
//                   name = item text
//                   data = item data, as CComboBox_Serialise writes it
//                   Attr exp  = non-zero when the branch is open (INT32);
//                               ignored on an item without children
//                        sel  = non-zero for the selected item (INT32); at
//                               most one.  The branches above it are opened,
//                               whatever their exp says: a tree control
//                               cannot select an item it does not show
//                        chk  = 0 unchecked, 1 checked, -1 no check box
//                               (INT32); absent reads as 0
//                        more = non-zero for an item with no children here
//                               but a button to open it (INT32): its
//                               children have not been loaded.  Ignored on
//                               an item that has children
//           Attr  v    = layout version (INT32), CTreeCtrl_LayoutVersion;
//                        absent reads as 1, newer is rejected
//       : A text of more than 63 characters, the longest name Msgcore takes,
//         is written in full as attribute text (a wide string, at most 32,767
//         characters) on its item, whose name is then only its beginning.
//         Where there is a text attribute, it is the text.
//       : Not carried: images, bold and cut states, and the scroll position.
//         After a restore every item shows the control's default image.
//       : chk is for a TVS_CHECKBOXES tree.  A body with a non-zero chk is
//         rejected by any other, and a tree that shows a state image other
//         than those two (the TVS_EX_ partial, dimmed and exclusion boxes)
//         is refused by CTreeCtrl_Serialise (-1).
//       : CTreeCtrl_Deserialise REPLACES the control's contents, so every
//         HTREEITEM the program kept is no longer valid.  It keeps the
//         body's order, validates the whole body before touching the
//         control, and never writes to the body.  It returns the number of
//         items applied, at every level, or -1 when the body is rejected, or
//         when the program refuses the selection (TVN_SELCHANGING); the
//         control then has its previous contents (as new items).
//       : CTreeCtrl_Serialise returns the number of items written, or -1
//         when the body could not be built; it must not then be used.  It
//         writes only the items the tree holds: it opens nothing.
//       : Branches are opened without TVN_ITEMEXPANDING, so a program that
//         loads children on demand does not add them a second time.  The
//         selection is reported (TVN_SELCHANGED) as any other is.
//       : NOT for a tree whose item data is memory the program frees in
//         TVN_DELETEITEM.  The old items are deleted, so it would be freed,
//         and the number in the body is put back as it stands.
//       : More than CTreeCtrl_SerialiseMax items in all, or items nested
//         deeper than CTreeCtrl_SerialiseMaxDepth (a root is at depth 1),
//         are refused by both functions.
constexpr int CTreeCtrl_SerialiseMax      = 65535;
constexpr int CTreeCtrl_SerialiseMaxDepth = 64;
constexpr int CTreeCtrl_LayoutVersion     = 1;
MsgcoreMFC_EXT int
CTreeCtrl_Serialise   ( CTreeCtrl& oCTreeCtrl, P3PmsgItem& oItemTree );
MsgcoreMFC_EXT int
CTreeCtrl_Deserialise ( CTreeCtrl& oCTreeCtrl, const P3PmsgItem& oItemTree );
