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
//  Description: MfcExtensions
//

#include "StdAfx.h"

#include "CTreeCtrl_ext.h"
#include "CControl_Body.h"

#include <vector>

//
//  Moves CTreeCtrl and associated childern to alternative location
//
//
//  Parameters:  CTreeCtrl *pCTreeCtrl
//               Tree control containing item to be copied
//
//               BOOL bCopyOnly
//               Full window copy flag
//
//  Returns:     HTREEITEM
//               Moved item as a copy of hItem
HTREEITEM
CTreeCtrl_MoveItem_ ( CTreeCtrl& oTreeCtrl, HTREEITEM hItem, HTREEITEM hItemTo
		               , BOOL bCopyOnly, PFNMTICOPYDATA pfnCopyData
		               , HTREEITEM hItemPos )
{
    // To be sure, to be sure
    if ( hItem   == nullptr ||
         hItemTo == nullptr    )
      return nullptr;
    if ( hItem   == hItemTo                        ||
         hItemTo == oTreeCtrl.GetParentItem(hItem)    )
      return hItem;
    // Block descendant movement
    HTREEITEM hItemParent = hItemTo;
    while ( hItemParent != TVI_ROOT                                     &&
           (hItemParent = oTreeCtrl.GetParentItem(hItemParent)) != NULL    )
    {
      if ( hItemParent == hItem )
        return NULL;
    }

    // Recursively copy items to new location and optionally remove original
    CString sText = oTreeCtrl.GetItemText(hItem);
    TVINSERTSTRUCT tvis;
    tvis.item.mask = TVIF_HANDLE | TVIF_IMAGE | TVIF_PARAM
	                 | TVIF_SELECTEDIMAGE | TVIF_STATE;
    tvis.item.hItem = hItem;
  
    // Negate expanded and selected states
    tvis.item.stateMask = (UINT)-1 & ~(TVIS_DROPHILITED | TVIS_EXPANDED
		                    | TVIS_EXPANDEDONCE | TVIS_EXPANDPARTIAL | TVIS_SELECTED);
    oTreeCtrl.GetItem(&tvis.item);
    tvis.hParent = hItemTo;
    tvis.hInsertAfter = hItemPos;

    // Data item not transferred for copy only
    if ( bCopyOnly           && 
         pfnCopyData != NULL     )
      tvis.item.lParam = pfnCopyData ( oTreeCtrl, hItem, tvis.item.lParam );
    HTREEITEM hItemNew = oTreeCtrl.InsertItem(&tvis);
    oTreeCtrl.SetItemText(hItemNew, sText);

    // Recursively move children under new item
    HTREEITEM hItemChild = oTreeCtrl.GetChildItem(hItem);
    while (hItemChild != NULL)
    {
      HTREEITEM hItemNextChild = oTreeCtrl.GetNextSiblingItem(hItemChild);
      CTreeCtrl_MoveItem_(oTreeCtrl, hItemChild, hItemNew, bCopyOnly, pfnCopyData);
      hItemChild = hItemNextChild;
    }

    // Tidy up reminants
    // NOTES: Negate data field prior to removal
    if ( !bCopyOnly )
    {
      oTreeCtrl.SetItemData ( hItem, 0 );
      oTreeCtrl.DeleteItem  ( hItem );
    } 
    return hItemNew;
}

HTREEITEM
CTreeCtrl_MoveItem ( CTreeCtrl *pCTreeCtrl
                   , HTREEITEM hItem, HTREEITEM hItemParent, HTREEITEM hItemAfter
                   , fptrCTreeCtrl_MoveItem fptrMoveItemCB )
{
    // To be sure, to be sure
    if ( hItem       == NULL ||
         hItemParent == NULL    )
      return NULL;
    //if ( hItem == hItemTo || hItemTo == tree.GetParentItem(hItem))
    //  return hItem;

    // Block movement to a descendant
    HTREEITEM hItemCheck = hItemParent;
    while ( hItemCheck != TVI_ROOT &&
           (hItemCheck = pCTreeCtrl->GetParentItem(hItemCheck)) != NULL)
    {
      if (hItemCheck == hItem)
        return NULL;
    }

    // copy items to new location, recursively, then delete old heirarchy
    // get text, and other info
    CString sText = pCTreeCtrl->GetItemText(hItem);
    TVINSERTSTRUCT tvis;
    tvis.item.mask  = TVIF_HANDLE | TVIF_IMAGE | TVIF_PARAM | 
	        TVIF_SELECTEDIMAGE | TVIF_STATE;
    tvis.item.hItem = hItem;
    // we don't want to copy selection/expanded state etc
    tvis.item.stateMask = (UINT)-1 & ~(TVIS_DROPHILITED | TVIS_EXPANDED | 
	  		TVIS_EXPANDEDONCE | TVIS_EXPANDPARTIAL | TVIS_SELECTED);
    pCTreeCtrl -> GetItem ( &tvis.item );
    tvis.hParent      = hItemParent;
    tvis.hInsertAfter = hItemAfter;
    // if we're only copying, then ask for new data
    //if (bCopyOnly && pfnCopyData != NULL)
    tvis.item.lParam   = 0;//pfnCopyData(pCTreeCtrl, hItem, tvis.item.lParam);
    HTREEITEM hItemNew = pCTreeCtrl->InsertItem(&tvis);
    pCTreeCtrl->SetItemText(hItemNew, sText);
    if ( fptrMoveItemCB )
      (*fptrMoveItemCB) ( pCTreeCtrl, hItem, hItemNew );

    // Now move children to under new item
    HTREEITEM hItemChild = pCTreeCtrl->GetChildItem(hItem);
    while ( hItemChild != NULL )
    {
      HTREEITEM hItemNextChild = pCTreeCtrl->GetNextSiblingItem(hItemChild);
      CTreeCtrl_MoveItem ( pCTreeCtrl, hItemChild, hItemNew, TVI_LAST 
                         , fptrMoveItemCB );
      hItemChild = hItemNextChild;
    }

    //if (! bCopyOnly)
    {
      // clear item data, so nothing tries to delete stuff based on lParam
      pCTreeCtrl->SetItemData(hItem, 0);
      // no (more) children, so we can safely delete top item
      pCTreeCtrl->DeleteItem(hItem);
    }

    // Tidy up, and
    return hItemNew;
}

//
//  Finds and selects child item by name
//
//  Parameters:  CTreeCtrl *pCTreeCtrl
//               Tree control containing item to be located
//
//               HTREEITEM hItemParent
//               Parent item from which child is to selected
//
//               LPCTSTR lpszItemName
//               Name of item to be selected
//
HTREEITEM
CTreeCtrl_FindItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItemParent, LPCTSTR lpszItemName)
{
    // Fetch first child item
	  HTREEITEM hChild = oCTreeCtrl.GetChildItem ( hItemParent );
    while ( hChild )
	  {
		  // Comparison
      CString strChildName = oCTreeCtrl.GetItemText ( hChild );
      if ( strChildName.CompareNoCase(lpszItemName) == 0 )
		    break;

		  // Fetch next sibling
		  hChild = oCTreeCtrl.GetNextSiblingItem(hChild);
	  } 

	  // Tidy up, and
    if ( hChild )
      oCTreeCtrl.SelectItem ( hChild );
	  return hChild;
}

//
//  CTreeCtrl selection helpers
MsgcoreMFC_EXT void
CTreeCtrl_DeselectItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem )
{
    if ( hItem == NULL )
      hItem = oCTreeCtrl.GetSelectedItem();
    if ( hItem ) {
      oCTreeCtrl.SetItemState ( hItem, ~(UINT)TVIS_SELECTED, TVIS_SELECTED );
      return;
    }
    //int i = 0;     // Defensive 
    //while ( (hItem=oCTreeCtrl.GetSelectedItem()) != NULL && i++ < 1000 )
    //  CTreeCtrl_DeselectItem ( oCTreeCtrl, hItem );
}

//
//  Bold state management
MsgcoreMFC_EXT HTREEITEM
CTreeCtrl_BoldItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItemBold, HTREEITEM hItemUnbold )
{
    // Unbold existing item
    if ( hItemUnbold )
      oCTreeCtrl.SetItem ( hItemUnbold, TVIF_STATE, NULL, 0, 0, 0, TVIS_BOLD, 0 );

    // Bold item
    if ( hItemBold )
      oCTreeCtrl.SetItem ( hItemBold, TVIF_STATE, NULL, 0, 0, TVIS_BOLD, TVIS_BOLD, 0 );

    return hItemBold;
}

//
//  Safe bolded item class
//  NOTES: Bolds item upon instanciation and restores previous state when popped from stack
SafeBoldItem::SafeBoldItem ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItemBold, HTREEITEM hItemRestore )
            : m_oCTreeCtrl(oCTreeCtrl)
{
    m_hItemBold    = hItemBold;
    m_hItemRestore = hItemRestore;
    CTreeCtrl_BoldItem ( oCTreeCtrl, hItemBold, hItemRestore );
}
SafeBoldItem::~SafeBoldItem ( )
{
    CTreeCtrl_BoldItem ( m_oCTreeCtrl, m_hItemRestore, m_hItemBold );
}

//
//  Asynchronously expends/contracts nominated item
//  NOTES: Suitable for use from within TVN_GETDISPINFO handlers
//
//  Parameters:  CTreeCtrl& oCTreeCtrl
// 
//               HTREEITEM hItem
//               Item to be expanded/contracted
//               
void
CTreeCtrl_AsyncExpand ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem )
{
    if ( hItem )
    {
      CRect rc;
      TVHITTESTINFO tvhti{};
      const UINT state = oCTreeCtrl.GetItemState ( hItem, TVIS_EXPANDED );
      if ( (state & TVIS_EXPANDED) == 0)
      {
        oCTreeCtrl.GetItemRect(hItem, &rc, TRUE);
        tvhti.pt = { rc.CenterPoint() };
        oCTreeCtrl.HitTest(&tvhti);
        ASSERT(tvhti.flags == TVHT_ONITEMLABEL);
        oCTreeCtrl.PostMessage ( WM_LBUTTONDOWN, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
        oCTreeCtrl.PostMessage ( WM_LBUTTONUP, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
        oCTreeCtrl.PostMessage ( WM_LBUTTONDBLCLK, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
        oCTreeCtrl.PostMessage ( WM_LBUTTONUP, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
      }
    }
}
void
CTreeCtrl_AsyncCollapse ( CTreeCtrl& oCTreeCtrl, HTREEITEM hItem )
{
    if ( hItem )
    {
      CRect rc;
      TVHITTESTINFO tvhti{};
      const UINT state = oCTreeCtrl.GetItemState ( hItem, TVIS_EXPANDED );
      if ( (state & TVIS_EXPANDED) != 0)
      {
        oCTreeCtrl.GetItemRect ( hItem, &rc, TRUE );
        tvhti.pt = { rc.CenterPoint() };
        oCTreeCtrl.HitTest ( &tvhti );
        ASSERT(tvhti.flags == TVHT_ONITEMLABEL);
        oCTreeCtrl.PostMessage ( WM_LBUTTONDOWN, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
        oCTreeCtrl.PostMessage ( WM_LBUTTONUP, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
        oCTreeCtrl.PostMessage ( WM_LBUTTONDBLCLK, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
        oCTreeCtrl.PostMessage ( WM_LBUTTONUP, 0, MAKELPARAM(tvhti.pt.x, tvhti.pt.y) );
      }
    }
}

///////////////////////////////////////////////////////////////////////
//  Serialisation
namespace
{
    // NOTES: A tree is held flat, parents before their children, so that
    //        capturing and applying need no recursion: the control's own
    //        depth has no limit, and a rollback must cope with any tree
    struct TreeEntry
    {
        CString   strText;
        DWORD_PTR dwItemData = 0;
        int       nDepth     = 1;      // a root is 1
        int       nCheck     = 0;      // chk, as in the layout
        bool      bExpanded  = false;
        bool      bMore      = false;
    };
    struct TreeState
    {
        std::vector<TreeEntry> vEntries;
        int                    nSelected = -1;   // index in vEntries
        bool                   bChecks   = true; // every state image was a known one
    };

    inline bool
    Tree_HasChecks ( CTreeCtrl& oCTreeCtrl )
    {
        return ( oCTreeCtrl.GetStyle() & TVS_CHECKBOXES ) != 0;
    }

    void
    Tree_Capture ( CTreeCtrl& oCTreeCtrl, TreeState& oState )
    {
        oState = TreeState ( );
        const bool      bChecks   = Tree_HasChecks ( oCTreeCtrl );
        const HTREEITEM hSelected = oCTreeCtrl.GetSelectedItem ( );
        HTREEITEM hItem  = oCTreeCtrl.GetRootItem ( );
        int       nDepth = 1;
        while ( hItem )
        {
          const HTREEITEM hChild = oCTreeCtrl.GetChildItem ( hItem );
          TreeEntry oEntry;
          oEntry.strText    = oCTreeCtrl.GetItemText ( hItem );
          oEntry.dwItemData = oCTreeCtrl.GetItemData ( hItem );
          oEntry.nDepth     = nDepth;
          if ( hChild )
            oEntry.bExpanded = ( oCTreeCtrl.GetItemState ( hItem, TVIS_EXPANDED ) & TVIS_EXPANDED ) != 0;
          else
          {
            TVITEM oItem = { };
            oItem.mask   = TVIF_HANDLE | TVIF_CHILDREN;
            oItem.hItem  = hItem;
            oEntry.bMore = oCTreeCtrl.GetItem ( &oItem ) && oItem.cChildren != 0;
          }
          if ( bChecks )
          {
            // NOTES: State image 1 is unchecked, 2 checked, 0 no image
            const int nImage = (int)( oCTreeCtrl.GetItemState ( hItem, TVIS_STATEIMAGEMASK ) >> 12 );
            oEntry.nCheck = nImage - 1;
            if ( nImage > 2 )
              oState.bChecks = false;
          }
          if ( hItem == hSelected )
            oState.nSelected = (int)oState.vEntries.size ( );
          oState.vEntries.push_back ( oEntry );

          // The next item: down, then along, then up and along
          if ( hChild )
          {
            hItem = hChild;
            ++nDepth;
            continue;
          }
          HTREEITEM hNext = oCTreeCtrl.GetNextSiblingItem ( hItem );
          while ( !hNext )
          {
            hItem = oCTreeCtrl.GetParentItem ( hItem );
            if ( !hItem )
              break;
            --nDepth;
            hNext = oCTreeCtrl.GetNextSiblingItem ( hItem );
          }
          hItem = hNext;
        }
    }

    bool
    Tree_Apply ( CTreeCtrl& oCTreeCtrl, const TreeState& oState )
    {
        // NOTES: The selection goes first, or the control moves it on, and
        //        reports it, for every selected item deleted
        oCTreeCtrl.SelectItem ( nullptr );
        oCTreeCtrl.DeleteAllItems ( );

        const bool             bChecks   = Tree_HasChecks ( oCTreeCtrl );
        const int              nCount    = (int)oState.vEntries.size ( );
        HTREEITEM              hSelected = nullptr;
        std::vector<HTREEITEM> vLast;              // the last item added at each depth
        for ( int i = 0; i < nCount; i++ )
        {
          const TreeEntry& oEntry  = oState.vEntries[i];
          const size_t     nLevel  = (size_t)( oEntry.nDepth - 1 );
          const bool       bParent = i + 1 < nCount && oState.vEntries[i+1].nDepth > oEntry.nDepth;

          TVINSERTSTRUCT oInsert = { };
          oInsert.hParent      = nLevel ? vLast[nLevel-1] : TVI_ROOT;
          // NOTES: After the sibling before it, not TVI_LAST and not TVI_SORT
          oInsert.hInsertAfter = vLast.size() > nLevel ? vLast[nLevel] : TVI_FIRST;
          oInsert.item.mask    = TVIF_TEXT | TVIF_PARAM | TVIF_STATE;
          oInsert.item.pszText = const_cast<LPTSTR>( (LPCTSTR)oEntry.strText );
          oInsert.item.lParam  = (LPARAM)oEntry.dwItemData;
          if ( bParent && oEntry.bExpanded )
          {
            oInsert.item.state     |= TVIS_EXPANDED;
            oInsert.item.stateMask |= TVIS_EXPANDED;
          }
          if ( !bParent && oEntry.bMore )
          {
            oInsert.item.mask     |= TVIF_CHILDREN;
            oInsert.item.cChildren = 1;
          }
          const HTREEITEM hItem = oCTreeCtrl.InsertItem ( &oInsert );
          if ( !hItem )
            return false;
          // NOTES: After the insert, which gives a new item its own box
          if ( bChecks && !oCTreeCtrl.SetItemState ( hItem, INDEXTOSTATEIMAGEMASK(oEntry.nCheck + 1)
                                                   , TVIS_STATEIMAGEMASK ) )
            return false;
          vLast.resize ( nLevel );
          vLast.push_back ( hItem );
          if ( i == oState.nSelected )
            hSelected = hItem;
        }
        if ( hSelected )
          oCTreeCtrl.SelectItem ( hSelected );
        return oCTreeCtrl.GetSelectedItem ( ) == hSelected;
    }

    //
    //  Reads and validates the children of one item, and theirs
    //  NOTES: Rules 3 and 4 (FixMe.md): every count, type and range is
    //         checked here, and the body is only read
    //       : The depth is checked before a level is read, so the recursion
    //         is never deeper than the limit
    bool
    Tree_ParseChildren ( const P3PmsgItem& oItemParent, int nDepth, bool bChecks, TreeState& oState )
    {
        const int nCount = CControl_ChildCount ( oItemParent );
        if ( nCount == 0 )
          return true;
        if ( nCount < 0 || nDepth > CTreeCtrl_SerialiseMaxDepth ||
             nCount > CTreeCtrl_SerialiseMax - (int)oState.vEntries.size()  )
          return false;
        P3PmsgCurs oCurs ( oItemParent.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          // NOTES: Again for each item: the ones before it had children too
          if ( oState.vEntries.size() >= (size_t)CTreeCtrl_SerialiseMax || !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oItem = oCurs.r_item ( );
          TreeEntry oEntry;
          int       nExpanded = 0, nSelected = 0, nMore = 0;
          bool      bPresent  = false;
          oEntry.nDepth  = nDepth;
          if ( !CControl_ReadText     ( oItem, oEntry.strText )                   ||
               !CControl_ReadItemData ( oItem.r_data(), oEntry.dwItemData )       ||
               !CControl_ReadAttrInt  ( oItem, L"exp",  nExpanded,     bPresent ) ||
               !CControl_ReadAttrInt  ( oItem, L"sel",  nSelected,     bPresent ) ||
               !CControl_ReadAttrInt  ( oItem, L"chk",  oEntry.nCheck, bPresent ) ||
               !CControl_ReadAttrInt  ( oItem, L"more", nMore,         bPresent )    )
            return false;
          if ( oEntry.nCheck < -1 || oEntry.nCheck > 1 || ( oEntry.nCheck && !bChecks ) )
            return false;
          oEntry.bExpanded = nExpanded != 0;
          oEntry.bMore     = nMore     != 0;
          const int nIndex = (int)oState.vEntries.size ( );
          if ( nSelected )
          {
            if ( oState.nSelected >= 0 )
              return false;
            oState.nSelected = nIndex;
          }
          oState.vEntries.push_back ( oEntry );
          if ( !Tree_ParseChildren ( oItem, nDepth + 1, bChecks, oState ) )
            return false;
        }
        return true;
    }

    bool
    Tree_Parse ( const P3PmsgItem& oItemTree, bool bChecks, TreeState& oState )
    {
        oState = TreeState ( );
        if ( !CControl_CheckLayoutVersion ( oItemTree, CTreeCtrl_LayoutVersion ) ||
             !Tree_ParseChildren ( oItemTree, 1, bChecks, oState )                  )
          return false;
        // Open the branches above the selected item
        // NOTES: Here, so that SelectItem finds it shown and need not ask
        //        the program (TVN_ITEMEXPANDING) to open them
        if ( oState.nSelected >= 0 )
        {
          int nDepth = oState.vEntries[oState.nSelected].nDepth;
          for ( int i = oState.nSelected - 1; i >= 0 && nDepth > 1; i-- )
            if ( oState.vEntries[i].nDepth < nDepth )
            {
              oState.vEntries[i].bExpanded = true;
              nDepth = oState.vEntries[i].nDepth;
            }
        }
        return true;
    }

    //
    //  Writes the entries from nIndex on that are at nDepth, and everything
    //  below them, as children of oItemParent
    //
    //  Returns:     size_t
    //               Index of the first entry not written: the next one at a
    //               lesser depth, or the end
    size_t
    Tree_Write ( P3PmsgItem& oItemParent, const TreeState& oState, size_t nIndex, int nDepth )
    {
        while ( nIndex < oState.vEntries.size() && oState.vEntries[nIndex].nDepth == nDepth )
        {
          const TreeEntry& oEntry = oState.vEntries[nIndex];
          P3PmsgItem oItem = CControl_TextItem ( oEntry.strText, CControl_ItemData(oEntry.dwItemData) );
          if ( oEntry.bExpanded )
            oItem.r_Attr().DeclareItem ( L"exp",  P3PmsgData((INT32)1), true );
          if ( (int)nIndex == oState.nSelected )
            oItem.r_Attr().DeclareItem ( L"sel",  P3PmsgData((INT32)1), true );
          if ( oEntry.nCheck != 0 )
            oItem.r_Attr().DeclareItem ( L"chk",  P3PmsgData((INT32)oEntry.nCheck), true );
          if ( oEntry.bMore )
            oItem.r_Attr().DeclareItem ( L"more", P3PmsgData((INT32)1), true );
          nIndex = Tree_Write ( oItem, oState, nIndex + 1, nDepth + 1 );
          oItemParent.r_Desc() += oItem;
        }
        return nIndex;
    }
}

//
//  Serialises a tree control's items
//
//  Parameters:  CTreeCtrl& oCTreeCtrl
//               Object to be serialised
//
//               P3PmsgItem& oItemTree
//               Serialisation item; layout in CTreeCtrl_Ext.h.  Its entries
//               are replaced.
//
//  Returns:     int
//               Items written, at every level, or
//               -1 for a tree over the limits or with check boxes the layout
//               has no value for (nothing written), or when the body could
//               not be built
MsgcoreMFC_EXT int
CTreeCtrl_Serialise ( CTreeCtrl& oCTreeCtrl, P3PmsgItem& oItemTree )
{
    if ( !oCTreeCtrl.GetSafeHwnd() )
      return -1;
    TreeState oState;
    Tree_Capture ( oCTreeCtrl, oState );
    if ( !oState.bChecks || oState.vEntries.size() > (size_t)CTreeCtrl_SerialiseMax )
      return -1;
    for ( const TreeEntry& oEntry : oState.vEntries )
      if ( oEntry.nDepth > CTreeCtrl_SerialiseMaxDepth )
        return -1;
    try
    {
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemTree.IsDescendant() )
        oItemTree.r_Desc().Truncate ( );
      Tree_Write ( oItemTree, oState, 0, 1 );
      CControl_WriteLayoutVersion ( oItemTree, CTreeCtrl_LayoutVersion );
      return (int)oState.vEntries.size ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a tree control's items
//  NOTES: Rules 1 to 4 (FixMe.md).  An apply that fails part way is rolled
//         back.
//
//  Parameters:  CTreeCtrl& oCTreeCtrl
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemTree
//               Serialisation item, as written by CTreeCtrl_Serialise
//
//  Returns:     int
//               Items applied, at every level (0 for an empty body), or
//               -1 when refused, and the control has its previous contents
MsgcoreMFC_EXT int
CTreeCtrl_Deserialise ( CTreeCtrl& oCTreeCtrl, const P3PmsgItem& oItemTree )
{
    if ( !oCTreeCtrl.GetSafeHwnd() )
      return -1;
    TreeState oState;
    bool      bValidated = false;
    try
    {
      bValidated = Tree_Parse ( oItemTree, Tree_HasChecks ( oCTreeCtrl ), oState );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;

    TreeState oPrevious;
    Tree_Capture ( oCTreeCtrl, oPrevious );
    oCTreeCtrl.SetRedraw ( FALSE );
    const bool bApplied = Tree_Apply ( oCTreeCtrl, oState );
    if ( !bApplied )
      Tree_Apply ( oCTreeCtrl, oPrevious );
    oCTreeCtrl.SetRedraw ( TRUE );
    oCTreeCtrl.Invalidate ( );
    return bApplied ? (int)oState.vEntries.size() : -1;
}
