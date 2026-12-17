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
//  CP2PmsgSettingsStore prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "P2Pmsg.h"

//
//  CWinAppEx settings in a body instead of the registry
//  NOTES: The Feature Pack (CWinAppEx, its toolbars, ribbon, panes and
//         managers) saves its state through MFC's CSettingsStore.  Once
//         installed, CP2PmsgSettingsStore takes that class's place: what would
//         go to HKEY_CURRENT_USER is kept in memory, and this pair moves it
//         to and from a body the program can store where it likes
//       : For a program, not a library: it replaces the store of the whole
//         process.  In a CWinAppEx program:
//           InitInstance, after SetRegistryKey and before the Init...Manager
//           calls and the frame:
//             CP2PmsgSettingsStore_Install     ( );
//             CP2PmsgSettingsStore_Deserialise ( oItemSettings );
//           ExitInstance, when the frame has saved its state:
//             CP2PmsgSettingsStore_Serialise   ( oItemSettings );
//         The first time, there is no body, and the program starts with its
//         defaults: settings already in the registry are not taken over
//       : The body layout.  The item's own name and data are the caller's.
//           Desc  Key    a key; data = its path (WSTR) under
//                        HKEY_CURRENT_USER, e.g. SOFTWARE\Co\App\Workspace
//                   Desc   Value  a value; data = UINT32, WSTR or BLOB, or
//                                 NULL for binary data of no bytes
//                     Attr   name = its name (WSTR) [the key's default value]
//           Attr  v      = layout version (INT32),
//                          CP2PmsgSettingsStore_LayoutVersion; absent reads
//                          as 1, newer is rejected
//         Names ignore case, as in the registry, and a key's parents need not
//         be there.  Items with other names are ignored
//       : TRUST.  The pair checks the layout, but a BLOB is MFC's own archive
//         and only MFC can read it, in code that was written for the user's
//         own registry.  Do not deserialise a body from someone you would not
//         let write to that registry
//       : Still in the registry: HKEY_LOCAL_MACHINE (a store made with
//         bAdmin), the user's menu delay MFC reads from Control Panel\Desktop,
//         and everything MFC does not do through CSettingsStore.  That is
//         CWinApp's profile functions, with the recent file list and the
//         state of plain CControlBars (CFrameWnd_Ext.h has a pair for it),
//         and the restart manager's list of open documents
//       : Every path is from the root, also when the store has a key open
//       : Refused, with FALSE as for any registry error: a text over 32,767
//         characters, binary data over CP2PmsgSettingsStore_MaxBytes, a path
//         over CP2PmsgSettingsStore_MaxPath and a name over
//         CP2PmsgSettingsStore_MaxName characters
//       : Refused too is what takes all settings over about
//         CP2PmsgSettingsStore_MaxTotal bytes.  Msgcore's limit for a body is
//         10,000,000, and one value too many must not cost all the others
constexpr int CP2PmsgSettingsStore_MaxPath       = 1024;
constexpr int CP2PmsgSettingsStore_MaxName       = 255;
constexpr int CP2PmsgSettingsStore_MaxBytes      = 4*1024*1024;
constexpr int CP2PmsgSettingsStore_MaxTotal      = 8000000;
constexpr int CP2PmsgSettingsStore_LayoutVersion = 1;

//  Makes CSettingsStoreSP create this store, or MFC's own again.  Settings
//  already kept stay.  Returns FALSE when MFC refuses the class
MsgcoreMFC_EXT BOOL
CP2PmsgSettingsStore_Install     ( BOOL bInstall = TRUE );
//  Returns the number of keys written, or -1 when the body could not be built;
//  it must not then be used
MsgcoreMFC_EXT int
CP2PmsgSettingsStore_Serialise   ( P3PmsgItem& oItemSettings );
//  Replaces all settings with those of the body; an empty one clears them.
//  Returns the number of keys in the body, or -1 when it is rejected, and the
//  settings left as they were
MsgcoreMFC_EXT int
CP2PmsgSettingsStore_Deserialise ( const P3PmsgItem& oItemSettings );
