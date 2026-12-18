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
//  CToolBarCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  CToolBarCtrl layout serialisation
//  NOTES: The order and states of the buttons a toolbar already has: what
//         TB_SAVERESTORE keeps, without the registry.  It creates no button,
//         because a body has neither its picture nor its text
//       : The body layout.  The item's own name and data are the caller's.
//           Desc  one item per button, in display order
//                   name = Button or Sep; for a reader only
//                   data = command ID (INT32); 0 for a plain separator
//                   Attr state = its TBSTATE_ flags (INT32) but never
//                          TBSTATE_PRESSED, which is the mouse being down;
//                          absent reads as TBSTATE_ENABLED
//                        sep   = for a separator, and only for one, its width
//                          in 1/96 inch (INT32), 0..CToolBarCtrl_MaxWidth; 0 is
//                          the control's usual width
//           Attr  v      = layout version (INT32), CToolBarCtrl_LayoutVersion;
//                          absent reads as 1, newer is rejected
//       : Buttons are recognised by command ID, and those that share one in
//         the order they stand.  A separator with an ID, the usual place for
//         a combo box, is recognised the same way.  Plain separators are made
//         and removed as the body needs
//       : A body that names a button the toolbar does not have is rejected
//       : A button the body does NOT name is hidden, after the others, not
//         deleted: a later body can bring it back.  So the toolbar shows
//         exactly what the body says, as does a program that has gained a
//         button since the body was saved, until it shows the button itself
//       : A window placed over a separator does not move with it, and the
//         toolbar is not resized: the program does both, as after its own
//         changes (GetItemRect, AutoSize)
//       : Not carried: pictures, texts, button styles and button data
//       : CToolBarCtrl_Deserialise validates the whole body before touching
//         the control, and never writes to the body.  It returns the number
//         of entries in the body, or -1 when it is rejected or the control
//         refuses it, with the toolbar unchanged
//       : CToolBarCtrl_Serialise returns the number of entries written, or -1
//         when the body could not be built; it must not then be used
constexpr int CToolBarCtrl_SerialiseMax  = 1024;
constexpr int CToolBarCtrl_MaxWidth      = 32767;
constexpr int CToolBarCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT int
CToolBarCtrl_Serialise   ( CToolBarCtrl& oCToolBarCtrl, P3PmsgItem& oItemBar );
MsgcoreMFC_EXT int
CToolBarCtrl_Deserialise ( CToolBarCtrl& oCToolBarCtrl, const P3PmsgItem& oItemBar );
