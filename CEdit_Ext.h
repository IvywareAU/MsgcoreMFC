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
//  CEdit extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CEdit helpers
//  NOTES: Static functions are just simpler
MsgcoreMFC_EXT DWORD_PTR
CEdit_GetCaretOrds ( CEdit& oCEdit, int& nColumn, int& nRow );

//
//  CEdit serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Attr  v        = layout version (INT32), CEdit_LayoutVersion;
//                            absent reads as 1, newer is rejected
//                 Sel      = selection start, in characters (INT32);
//                            absent reads as 0
//                 SelEnd   = selection end (INT32), Sel..length of Text;
//                            absent reads as Sel
//                 ReadOnly = 1 when the control is read-only, else 0
//                            (INT32); absent reads as 0
//           Desc  Text     = the text (a wide string; NULL reads as empty).
//                            Absent reads as empty: the body describes the
//                            whole control (rule 1), so no Text clears it.
//                            Multi-line text keeps the control's CR LF.
//                            One longer than 32,767 characters, the most a
//                            Msgcore string holds, is several Text items in
//                            order.
//       : CEdit_Serialise REFUSES a password field (ES_PASSWORD): it
//         returns -1 and leaves the body as it was.  A body may cross
//         machines, and a password must never be written into one.
//       : CEdit_Deserialise REPLACES the text, selection and read-only
//         state, validates the whole body before touching the control, and
//         never writes to the body.  Text longer than the control's own
//         limit (CEdit::GetLimitText) or than CEdit_DeserialiseMaxChars is
//         rejected, not truncated.  It returns the length applied, or -1
//         when the body is rejected, in which case the control is unchanged.
constexpr int CEdit_LayoutVersion        = 1;
constexpr int CEdit_DeserialiseMaxChars  = 1048576;
MsgcoreMFC_EXT int
CEdit_Serialise   ( CEdit& oCEdit, P3PmsgItem& oItemEdit );
MsgcoreMFC_EXT int
CEdit_Deserialise ( CEdit& oCEdit, const P3PmsgItem& oItemEdit ); 
