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
//  CRichEditCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CRichEditCtrl serialisation
//  NOTES: The body layout: CEdit's (CEdit_Ext.h), and the formatting.  A
//         CEdit body is a valid body here, and the other way round.
//           Attr  v        = layout version (INT32),
//                            CRichEditCtrl_LayoutVersion; absent reads as
//                            1, newer is rejected
//                 Sel      = selection start (INT32), in characters of
//                            Text, where a line end is two (CR LF); absent
//                            reads as 0
//                 SelEnd   = selection end (INT32), Sel..length of Text;
//                            absent reads as Sel
//                 ReadOnly = 1 when the control is read-only, else 0
//                            (INT32); absent reads as 0
//           Desc  Text     = the text without formatting (a wide string).
//                            One longer than 32,767 characters, the most a
//                            Msgcore string holds, is several Text items in
//                            order
//                 Rtf      = optional: the same text with its formatting,
//                            as RTF (a BLOB).  Never without Text
//       : FORMATTING IS OFF unless bFormatting asks for it, on both sides.
//         RTF from another process is rich input to a large old parser.
//         Without it, CRichEditCtrl_Serialise writes no Rtf, and
//         CRichEditCtrl_Deserialise ignores one and shows Text, in the
//         control's default format.  Text is only ever text, whatever it
//         looks like.
//       : With it, an Rtf is first checked by this library, and the body is
//         rejected unless every part is plain formatting: fonts, sizes,
//         colours, bold and the like, paragraphs, tabs and bullets.
//         Objects, pictures, fields (links), hidden text, tables, binary
//         data and anything not known here are refused, as are font and
//         colour numbers and nesting beyond what a control writes.
//       : CRichEditCtrl_Serialise writes objects and pictures as spaces and
//         links as their text.  Where the control's formatting still has
//         something a restore would refuse, such as a table, it leaves Rtf
//         out and writes Text alone.
//       : REFUSES a password field (ES_PASSWORD), as CEdit_Serialise does.
//       : CRichEditCtrl_Deserialise REPLACES the text, its formatting, the
//         selection and the read-only state, clears the undo buffer,
//         validates the whole body before touching the control, and never
//         writes to the body.  More than CRichEditCtrl_MaxChars characters,
//         or CRichEditCtrl_MaxRtf bytes, is refused both ways.  The
//         control's own limit (GetLimitText) is for typing, and programs
//         fill a control past it, so it is not applied.
//       : Not carried: the background colour, the default format, the zoom.
//       : Both return the length of Text (line ends as two), or -1 when the
//         body could not be built or was rejected; the control is then
//         unchanged.
constexpr int CRichEditCtrl_LayoutVersion = 1;
constexpr int CRichEditCtrl_MaxChars      = 1048576;
constexpr int CRichEditCtrl_MaxRtf        = 4194304;
MsgcoreMFC_EXT int
CRichEditCtrl_Serialise   ( CRichEditCtrl& oCRichEdit, P3PmsgItem& oItemEdit, BOOL bFormatting = FALSE );
MsgcoreMFC_EXT int
CRichEditCtrl_Deserialise ( CRichEditCtrl& oCRichEdit, const P3PmsgItem& oItemEdit, BOOL bFormatting = FALSE );
