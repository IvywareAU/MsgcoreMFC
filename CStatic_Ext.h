// Copyright © 2001-2004, 2026 Ivyware Pty Ltd, Khrustal & Mann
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
//  CStatic extension prototypes and definitions
//  NOTES: CPictureBox lived in CBitmap_Ext until 4.0.0.0.  Its exported
//         names are unchanged, and CBitmap_Ext.h still declares it (by
//         including this header), so code that included CBitmap_Ext.h for
//         it still compiles.
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"
#include "CBitmap_Ext.h"            // CBitmapExt, a member of CPictureBox

//
//  CStatic serialisation
//  NOTES: The body layout.  The item's own name and data are the caller's.
//           Attr  v        = layout version (INT32), CStatic_LayoutVersion;
//                            absent reads as 1, newer is rejected
//                 Image    = which image the control shows (INT32):
//                              0  none (an image control is cleared)
//                              1  an icon    (the control must be SS_ICON)
//                              2  a bitmap   (the control must be SS_BITMAP)
//                            ABSENT LEAVES THE IMAGE AS IT IS.  This is the
//                            one field a body may leave out without clearing
//                            it: the image is optional (FixMe.md, phase 2),
//                            and a label driven by text alone must not wipe
//                            an image set by the program.
//                 ImageId  = the image's integer resource ID, 1..65535
//                            (INT32).  Required when Image is 1 or 2,
//                            ignored when it is 0.  Only an ID travels:
//                            never a file name or a resource name.
//           Desc  Text     = the text (a wide string; NULL reads as empty).
//                            Absent reads as empty: no Text clears it.
//                            An image control (SS_ICON, SS_BITMAP) has no
//                            text to show (Windows reads its text as a
//                            resource name), so its Text is not written,
//                            and a body with non-empty Text is rejected.
//       : CStatic_Serialise writes Image and ImageId only when the image
//         was put there by CStatic_Deserialise and is still the one shown.
//         An image set any other way has no ID to write, so Image is left
//         out and a receiver keeps its own.
//       : CStatic_Deserialise looks the image up in hResources (an icon
//         or bitmap resource with that ID; NULL means the system's own
//         OIC_ and OBM_ images), validates the whole body and loads the
//         image before touching the control, and never writes to the body.
//         Text over CStatic_DeserialiseMaxChars is rejected, not truncated:
//         a label, not a document.
//         Images are loaded shared (LR_SHARED), so nobody frees them; a
//         copy the control makes of a bitmap with alpha is freed when it is
//         replaced.  It returns the length of text applied, or -1 when the
//         body is rejected, in which case the control is unchanged.
//       : The ID of an image it applied is kept as a window property on the
//         control, so CStatic_Serialise can write it back.
constexpr int CStatic_LayoutVersion       = 1;
constexpr int CStatic_DeserialiseMaxChars = 8192;
constexpr int CStatic_ImageNone           = 0;
constexpr int CStatic_ImageIcon           = 1;
constexpr int CStatic_ImageBitmap         = 2;
MsgcoreMFC_EXT int
CStatic_Serialise   ( CStatic& oCStatic, P3PmsgItem& oItemStatic );
MsgcoreMFC_EXT int
CStatic_Deserialise ( CStatic& oCStatic, const P3PmsgItem& oItemStatic
                    , HINSTANCE hResources = AfxGetResourceHandle() );

///////////////////////////////////////////////////////////////////////
//  CPictureBox
//  NOTES: Displays a bitmap on a dialog
class MsgcoreMFC_EXT CPictureBox : public CStatic
{
    DECLARE_DYNAMIC(CPictureBox)

    // Constructors and distructor
    public:
        CPictureBox();
      virtual
       ~CPictureBox();
      void
        LoadBitmap ( LPCTSTR lpszBitmap );

    // Operations
    protected:
      void
       ShowBitmap ( CPaintDC *pDC );
      void
       DrawItem ( LPDRAWITEMSTRUCT ds );

    // Attributes
    protected:
      CBitmapExt m_bmpBitmap;
      BITMAP     m_bm;

    // MFC message map
    protected:
    DECLARE_MESSAGE_MAP()
      afx_msg void
        OnPaint ( );
};
