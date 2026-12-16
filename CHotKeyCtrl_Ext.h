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
//  CHotKeyCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CHotKeyCtrl serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Attr  v    = layout version (INT32), CHotKeyCtrl_LayoutVersion;
//                        absent reads as 1, newer is rejected
//                 Key  = virtual key code, 0..255 (INT32); absent reads as
//                        0, no key
//                 Mods = the HOTKEYF_ flags: 1 Shift, 2 Ctrl, 4 Alt, 8
//                        extended key (INT32); absent reads as 0
//         An empty body is an empty control (rule 1).
//       : The control only shows a combination.  Nothing here registers one:
//         a program that does so with a key from another process should ask
//         its user first.
//       : Not carried: the combinations ruled out by SetRules, which Windows
//         has no way to ask for, and does not apply to a key set by a
//         program.
//       : CHotKeyCtrl_Deserialise validates the whole body before touching
//         the control and never writes to the body.  Both return TRUE, or
//         FALSE for a body rejected (the control unchanged) or a control
//         that is not a window.
constexpr int CHotKeyCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT BOOL
CHotKeyCtrl_Serialise   ( CHotKeyCtrl& oCHotKey, P3PmsgItem& oItemHotKey );
MsgcoreMFC_EXT BOOL
CHotKeyCtrl_Deserialise ( CHotKeyCtrl& oCHotKey, const P3PmsgItem& oItemHotKey );
