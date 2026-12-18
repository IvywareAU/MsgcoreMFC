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
//  MsgcoreMFC_version.h - the single source of version identity.
//
//  NOTES: This header is the ONLY place a version number is written. It is
//         consumed by two parties that must never disagree:
//           - MsgcoreMFC.rc -> the DLL's VERSIONINFO resource
//           - MsgcoreMFC.h  -> the compile-time macros a consumer tests
//                              against
//         Bump it here and both of them move together.
//       : This file exists because they DID disagree. Before it, the resource
//         script hardcoded FILEVERSION 2,1,0,1 beside PRODUCTVERSION 3,0,0,0
//         and a "FileVersion" string of "2.1.0.1" beside a "ProductVersion"
//         string of "3.0.0.0" - four numbers, two of them stale, with nothing
//         in the build to notice. A shipped DLL reported a file version no
//         release ever carried.
//       : It must stay preprocessor-only. rc.exe compiles it as well as the
//         C++ compiler, and rc.exe understands #define and nothing else - no
//         types, no enums, no inline functions, no const. Anything that is
//         not a macro belongs in another header.
//       : Keep the release tag and this file in step: version 3.0.0 is tag
//         v3.0.0. A build whose DLL reports a version no tag matches cannot
//         be traced back to a source state, which defeats the point.
//
#pragma once

//  Component version. MAJOR.MINOR.PATCH is the released identity; BUILD is
//  reserved for a CI build counter and is 0 for a hand-built binary.
//
//  4.1.0.0: CProgressCtrl keeps the position a body gives while a marquee
//  runs, and writes it back; it wrote 0, because PBM_GETPOS answers 0 under
//  PBS_MARQUEE (MsgcoreUiLayouts F6, found by MsgcoreQt). New export
//  CProgressCtrl_GetPos gives that position: a minor version.
//
//  4.0.2.0: A 32-bit build writes item data as UINT64, as a 64-bit build
//  does and MsgcoreUiLayouts says (CControl_ItemData). It wrote UINT32, so
//  the CComboBox, CComboBoxEx, CListBox, CListCtrl, CTabCtrl and CTreeCtrl
//  pairs gave a body other than the 64-bit one; both were always read.
//  Found by reading the MsgcoreUiLayouts corpus with a 32-bit build.
//  Also: CListCtrl_Deserialise refuses two selected rows in a single-selection
//  list (R8, MsgcoreUiLayouts F3); it applied them and the list kept one.
//
//  4.0.1.0: Builds from a side-by-side clone of Msgcore and MsgcoreMFC, the
//  published build-from-source route; 4.0.0.0 failed there with LNK1104 on
//  Msgcore.lib, which Msgcore staged in its own lib\.  No source or export
//  changes; GitHub CI builds that layout from now on.
//
//  4.0.0.0: CComboBox_Deserialise and CListCtrl_DeserialiseHeader take a
//  const P3PmsgItem& and replace, rather than add to, what the control shows.
//  The parameter change alters both exported names, so every consumer must be
//  rebuilt against this version.  Also new in 4.0.0.0, while it is still
//  unreleased: CListCtrl_Serialise/_Deserialise, CEdit_Serialise/
//  _Deserialise, CStatic_Serialise/_Deserialise, CProgressCtrl_
//  Serialise/_Deserialise, the CButton and radio group pairs, CListBox_
//  Serialise/_Deserialise, CTreeCtrl_Serialise/_Deserialise and CTabCtrl_
//  Serialise/_Deserialise, the CSliderCtrl, CSpinButtonCtrl, CScrollBar,
//  CDateTimeCtrl, CMonthCalCtrl, CRichEditCtrl, CComboBoxEx, CHotKeyCtrl
//  and CIPAddressCtrl pairs (FixMe.md phases 1 and 2), the CHeaderCtrl,
//  CStatusBarCtrl, CToolBarCtrl and CReBarCtrl layout pairs and the CFrameWnd
//  bar state pair (phase 3), CP2PmsgSettingsStore and the CMFCPropertyGridCtrl pair (phase 4), and CPictureBox moved to CStatic_Ext and the CHeaderCtrl_ helpers to CHeaderCtrl_Ext with
//  their exported names unchanged.  Every length these pairs write is in
//  1/96 inch, not device pixels (MsgcoreUiLayouts R10; CWnd_LayoutDpi and
//  CWnd_SetLayoutDpiOverride, new too).  Pairs added after 4.0.0.0 is tagged take a minor bump each
//  (4.1, 4.2, ...).  Released 2026-12-18 as tag v4.0.0, built and tested
//  against Msgcore 4.2.0.
//
//  3.0.0.0 matched the PRODUCTVERSION this library had already been
//  declaring, and Msgcore's identity at that release. The two are
//  deliberately INDEPENDENT and under no obligation to stay equal: MsgcoreMFC
//  links Msgcore but does not ship as it, and a shared number would force a
//  lockstep release neither wants.
#define MSGCOREMFC_VERSION_MAJOR  4
#define MSGCOREMFC_VERSION_MINOR  1
#define MSGCOREMFC_VERSION_PATCH  0
#define MSGCOREMFC_VERSION_BUILD  0

//  Comma form, for the FILEVERSION / PRODUCTVERSION resource statements,
//  which take four comma-separated words and cannot take a macro expression.
#define MSGCOREMFC_VERSION_COMMAS 4,1,0,0

//  String form. Kept spelled out rather than stringised from the parts above:
//  rc.exe's preprocessor has no reliable ## / # operator support, and a
//  VERSIONINFO string that silently expands to "MSGCOREMFC_VERSION_MAJOR.0.0"
//  would ship without anyone noticing.
#define MSGCOREMFC_VERSION_STRING "4.1.0.0"

//  Packed form, for a consumer that wants to compare rather than display.
//  0x04010000 is 4.1.0.0; the byte order is MAJOR, MINOR, PATCH, BUILD.
#define MSGCOREMFC_VERSION_HEX    0x04010000

//  Fixed identity strings shared by the resource.
#define MSGCOREMFC_COMPANY_NAME   "Ivyware Pty Ltd, Khrustal & Mann"
#define MSGCOREMFC_PRODUCT_NAME   "MsgcoreMFC"
#define MSGCOREMFC_COPYRIGHT      "Copyright \251 2001-2026 Ivyware Pty Ltd, Khrustal & Mann. " \
                                  "Licensed under the Apache License, Version 2.0."

#ifndef RC_INVOKED

//  Compile-time guard for a consumer that needs a minimum version. Not
//  available to rc.exe, which cannot evaluate a function-like macro.
//
//    #if !MSGCOREMFC_VERSION_AT_LEAST(4,0,0)
//    #  error MsgcoreMFC 4.0.0 or later is required
//    #endif
//
#define MSGCOREMFC_VERSION_AT_LEAST(maj,min,pat) \
    ( ( (maj) << 24 | (min) << 16 | (pat) << 8 ) <= MSGCOREMFC_VERSION_HEX )

#endif  // RC_INVOKED
