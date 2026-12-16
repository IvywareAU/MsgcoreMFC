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
//  CIPAddressCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"

//
//  CIPAddressCtrl serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Attr  v       = layout version (INT32),
//                           CIPAddressCtrl_LayoutVersion; absent reads as 1,
//                           newer is rejected
//                 Address = "192.168.1.50" (a wide string): four numbers
//                           of 0 to 255 without leading zeros.  Absent or
//                           empty reads as a blank control
//       : An address with some fields still blank is not an address, so
//         CIPAddressCtrl_Serialise returns FALSE for one.
//       : An address the program's SetFieldRange rules out is rejected.  The
//         ranges are not carried: Windows has no way to ask for them.
//       : CIPAddressCtrl_Deserialise validates the whole body before
//         touching the control and never writes to the body.  Both return
//         TRUE, or FALSE for a body rejected (the control unchanged) or a
//         control that is not a window.
//       : A CNetAddressCtrl is a CEdit: use CEdit_Serialise and
//         CEdit_Deserialise for it.
constexpr int CIPAddressCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT BOOL
CIPAddressCtrl_Serialise   ( CIPAddressCtrl& oCIPAddress, P3PmsgItem& oItemAddress );
MsgcoreMFC_EXT BOOL
CIPAddressCtrl_Deserialise ( CIPAddressCtrl& oCIPAddress, const P3PmsgItem& oItemAddress );
