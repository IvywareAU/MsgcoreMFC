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
//  Implementation for CEdit extensions
//

#include "StdAfx.h"
#include "CEdit_Ext.h"
#include "CControl_Body.h"

//
//  Fetches current line and column cursor position
//
//  Parameters:  CEdit& oCEdit
//               Active edit control
//
//  Returns:     DWORD_PTR
//                 HIWORD.. Column
//                 LOWORD.. Line
DWORD_PTR
CEdit_GetCaretOrds ( CEdit& oCEdit, int& nColumn, int& nRow )
{
    DWORD dwSel   = oCEdit.GetSel();             // Start and end index of selected range
    WORD  dwFirst = HIWORD(dwSel);               
    //WORD  dwLast  = LOWORD(dwSel);
    nRow    = oCEdit.LineFromChar(dwFirst);      // Releases line number
    nColumn = dwFirst - oCEdit.LineIndex();      // Releases colum number
    return dwSel;
}


///////////////////////////////////////////////////////////////////////////////
//  CEdit serialisation
//  NOTES: Layout in CEdit_Ext.h

//
//  Serialises a CEdit's text, selection and read-only state
//
//  Parameters:  CEdit& oCEdit
//               Object to be serialised
//
//               P3PmsgItem& oItemEdit
//               Serialisation item.  An existing Text is replaced.
//
//  Returns:     int
//               Characters of text written, or
//               -1 for a password field or a text over
//               CEdit_DeserialiseMaxChars, with the body left as it was, or
//               when the body could not be built
MsgcoreMFC_EXT int
CEdit_Serialise ( CEdit& oCEdit, P3PmsgItem& oItemEdit )
{
    if ( oCEdit.GetStyle() & ES_PASSWORD )
      return -1;

    CString strText;
    oCEdit.GetWindowText ( strText );
    int nStart = 0, nEnd = 0;
    oCEdit.GetSel ( nStart, nEnd );

    if ( strText.GetLength() > CEdit_DeserialiseMaxChars )
      return -1;

    try
    {
      // NOTES: Truncated only when there is something to truncate, for the
      //        reason CControl_ChildCount gives
      if ( oItemEdit.IsDescendant() )
        oItemEdit.r_Desc().Truncate ( );
      CControl_WriteTextParts ( oItemEdit, strText );
      oItemEdit.r_Attr().DeclareItem ( L"Sel",      P3PmsgData((INT32)nStart), true );
      oItemEdit.r_Attr().DeclareItem ( L"SelEnd",   P3PmsgData((INT32)nEnd),   true );
      oItemEdit.r_Attr().DeclareItem ( L"ReadOnly"
                                     , P3PmsgData((INT32)((oCEdit.GetStyle() & ES_READONLY) ? 1 : 0)), true );
      CControl_WriteLayoutVersion ( oItemEdit, CEdit_LayoutVersion );
      return strText.GetLength ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a CEdit's text, selection and read-only state
//  NOTES: Rules 1 to 4 (FixMe.md): replaces, validates everything first,
//         trusts nothing in the body, and only reads it.
//
//  Parameters:  CEdit& oCEdit
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemEdit
//               Serialisation item, as written by CEdit_Serialise
//
//  Returns:     int
//               Characters of text applied, or
//               -1 when the body was rejected and the control left as it was
MsgcoreMFC_EXT int
CEdit_Deserialise ( CEdit& oCEdit, const P3PmsgItem& oItemEdit )
{
    CString strText;
    int     nStart = 0, nEnd = 0, nReadOnly = 0;
    try
    {
      if ( !CControl_CheckLayoutVersion ( oItemEdit, CEdit_LayoutVersion ) )
        return -1;

      // Text, bounded by the control's own limit as well as ours
      UINT uLimit = oCEdit.GetLimitText ( );
      int  nMax   = (int)( uLimit < (UINT)CEdit_DeserialiseMaxChars ? uLimit
                                                                    : (UINT)CEdit_DeserialiseMaxChars );
      bool bText = false;
      if ( !CControl_ReadTextParts ( oItemEdit, strText, nMax, bText ) )
        return -1;
      const int nLength = strText.GetLength ( );

      // Selection: Sel absent reads as 0, SelEnd absent as Sel
      bool bStart = false, bEnd = false, bReadOnly = false;
      if ( !CControl_ReadAttrInt ( oItemEdit, L"Sel", nStart, bStart ) )
        return -1;
      nEnd = nStart;
      if ( !CControl_ReadAttrInt ( oItemEdit, L"SelEnd", nEnd, bEnd ) )
        return -1;
      if ( nStart < 0 || nEnd < nStart || nEnd > nLength )
        return -1;

      // Read-only: 0 or 1
      if ( !CControl_ReadAttrInt ( oItemEdit, L"ReadOnly", nReadOnly, bReadOnly ) )
        return -1;
      if ( nReadOnly != 0 && nReadOnly != 1 )
        return -1;
    }
    catch ( P2Pevent *pEVT )
    {
      if ( pEVT )
        pEVT -> Cancel ( false );
      return -1;
    }

    // Apply
    // NOTES: SetReadOnly is the one step that can fail; on failure the text
    //        and selection are put back, so the control is as it was
    CString strOld;
    int     nOldStart = 0, nOldEnd = 0;
    oCEdit.GetWindowText ( strOld );
    oCEdit.GetSel ( nOldStart, nOldEnd );
    oCEdit.SetWindowText ( strText );
    oCEdit.SetSel ( nStart, nEnd, TRUE );
    const bool bWasReadOnly = ( oCEdit.GetStyle() & ES_READONLY ) != 0;
    if ( bWasReadOnly != ( nReadOnly == 1 ) && !oCEdit.SetReadOnly ( nReadOnly == 1 ) )
    {
      oCEdit.SetWindowText ( strOld );
      oCEdit.SetSel ( nOldStart, nOldEnd, TRUE );
      return -1;
    }
    return strText.GetLength ( );
}
