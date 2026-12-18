// Copyright © 2002-2014, 2024, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  CWnd extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"

//
//  CWnd message broadcasting
//  NOTES: Static functions are just simpler
//       : Facilitates message broadcasting to registered clients
//
MsgcoreMFC_EXT BOOL
CWnd_BCastRegister( CWnd *pCWnd, UINT nID, BOOL bRegister );
MsgcoreMFC_EXT BOOL
CWnd_BCastMessage ( UINT nID, WPARAM wParam, LPARAM lParam );
MsgcoreMFC_EXT BOOL
CWnd_BCastCancel  ( const CWnd *pCWnd );
MsgcoreMFC_EXT BOOL
IsRunAsAdministrator ( );

//
//  Targeted CWnd message broadcasting
//  NOTES: Static functions allow for scattered hierarchy of windows
//       : Facilitates message broadcasting to registered clients within domain
//MsgcoreMFC_EXT UINT
//CWnd_CreateTarget ( );
//MsgcoreMFC_EXT BOOL
//CWnd_RegisterTarget( UINT nCWndTargetID, CWnd *pCWnd, UINT nWMid, BOOL bRegister );
//MsgcoreMFC_EXT BOOL
//CWnd_BCastTargets ( UINT nCWndTargetID, UINT nWMid, WPARAM wParam, LPARAM lParam );
//MsgcoreMFC_EXT UINT
//CWnd_CloseTarget ( UINT nCWndTargetID );


//
//  Layout units (MsgcoreUiLayouts R10)
//  NOTES: A length that a layout body carries is in logical units of 1/96
//         inch, so that a body saved at one display scale reads the same at
//         another.  The _Serialise and _Deserialise pairs convert with the
//         DPI CWnd_LayoutDpi gives for the control they are given.
//       : CWnd_LayoutDpi is the window's own DPI: 96 for a program that is
//         not DPI aware, which Windows then scales as a bitmap.
//       : CWnd_SetLayoutDpiOverride makes every pair use uDpi instead, for
//         every window, until it is called again with 0.  It is for tests: a
//         96-DPI machine cannot otherwise show the conversion.  It returns
//         the override it replaced.
constexpr UINT CWnd_LayoutDpiLogical = 96;
MsgcoreMFC_EXT UINT
CWnd_LayoutDpi ( HWND hWnd );
MsgcoreMFC_EXT UINT
CWnd_SetLayoutDpiOverride ( UINT uDpi );
