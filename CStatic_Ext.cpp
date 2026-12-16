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
//  Implementation for CStatic extensions
//

#include "StdAfx.h"
#include "CStatic_Ext.h"
#include "CControl_Body.h"

namespace
{
    //
    //  The window properties that remember an image CStatic_Deserialise set
    //  NOTES: Ref    = ( ( kind + 1 ) << 16 ) | resource ID, so "none" is
    //                  recorded too and 0 means nothing is recorded
    //         Shown  = the handle the control showed right after it was set
    //                  (its own copy, for a bitmap with alpha)
    //         Passed = the handle that was passed to it (shared, never freed)
    //       : The names are global atoms added once per process, so setting
    //         them on many controls adds no atoms; the properties hold plain
    //         numbers, so a control destroyed with them still set leaks
    //         nothing.
    enum StaticProp { Prop_Ref, Prop_Shown, Prop_Passed };

    LPCWSTR
    StaticPropName ( StaticProp eProp )
    {
        static const ATOM s_aAtoms[3] =
        {
            ::GlobalAddAtomW ( L"MsgcoreMFC.CStatic.ImageRef"    ),
            ::GlobalAddAtomW ( L"MsgcoreMFC.CStatic.ImageShown"  ),
            ::GlobalAddAtomW ( L"MsgcoreMFC.CStatic.ImagePassed" ),
        };
        return MAKEINTATOM ( s_aAtoms[eProp] );
    }

    bool
    IsImageControl ( DWORD dwStyle, int *pnKind = nullptr )
    {
        switch ( dwStyle & SS_TYPEMASK )
        {
          case SS_ICON:
            if ( pnKind ) *pnKind = CStatic_ImageIcon;
            return true;
          case SS_BITMAP:
            if ( pnKind ) *pnKind = CStatic_ImageBitmap;
            return true;
        }
        if ( pnKind ) *pnKind = CStatic_ImageNone;
        return false;
    }

    HANDLE
    ShownImage ( HWND hCtrl, int nKind )
    {
        return (HANDLE)::SendMessageW ( hCtrl, STM_GETIMAGE
                                      , nKind == CStatic_ImageIcon ? IMAGE_ICON : IMAGE_BITMAP, 0 );
    }

    //
    //  The reference recorded for the image the control shows now, if
    //  CStatic_Deserialise set it and nothing has replaced it since
    bool
    RecordedImage ( HWND hCtrl, int& nKind, int& nId )
    {
        const UINT_PTR uRef = (UINT_PTR)::GetPropW ( hCtrl, StaticPropName(Prop_Ref) );
        if ( uRef == 0 )
          return false;
        int nControlKind = CStatic_ImageNone;
        if ( !IsImageControl ( (DWORD)::GetWindowLongW(hCtrl, GWL_STYLE), &nControlKind ) )
          return false;
        nKind = (int)( uRef >> 16 ) - 1;
        nId   = (int)( uRef & 0xFFFF );
        // Still what is shown?  "None" holds while the control shows nothing
        HANDLE hShown = ::GetPropW ( hCtrl, StaticPropName(Prop_Shown) );
        return ShownImage ( hCtrl, nControlKind ) == hShown;
    }

    void
    ForgetImage ( HWND hCtrl )
    {
        ::RemovePropW ( hCtrl, StaticPropName(Prop_Ref)    );
        ::RemovePropW ( hCtrl, StaticPropName(Prop_Shown)  );
        ::RemovePropW ( hCtrl, StaticPropName(Prop_Passed) );
    }

    //
    //  Puts an image (or none) into an image control, freeing the control's
    //  own copy of the image it replaces when that image was one we set
    void
    ApplyImage ( HWND hCtrl, int nControlKind, int nKind, int nId, HANDLE hImage )
    {
        HANDLE hOurShown  = ::GetPropW ( hCtrl, StaticPropName(Prop_Shown)  );
        HANDLE hOurPassed = ::GetPropW ( hCtrl, StaticPropName(Prop_Passed) );
        const UINT uType  = nControlKind == CStatic_ImageIcon ? IMAGE_ICON : IMAGE_BITMAP;
        HANDLE hOld = (HANDLE)::SendMessageW ( hCtrl, STM_SETIMAGE, uType, (LPARAM)hImage );
        // A bitmap with alpha is copied by the control and the copy handed
        // back on replace: it is ours to free.  The shared original is not.
        if ( hOld && hOld == hOurShown && hOld != hOurPassed && uType == IMAGE_BITMAP )
          ::DeleteObject ( hOld );

        ForgetImage ( hCtrl );
        ::SetPropW ( hCtrl, StaticPropName(Prop_Ref)
                   , (HANDLE)( ( (UINT_PTR)nKind + 1 ) << 16 | (UINT_PTR)nId ) );
        if ( hImage )
          ::SetPropW ( hCtrl, StaticPropName(Prop_Passed), hImage );
        HANDLE hShown = ShownImage ( hCtrl, nControlKind );
        if ( hShown )
          ::SetPropW ( hCtrl, StaticPropName(Prop_Shown), hShown );
    }
}

//
//  Serialises a CStatic's text, and the image reference when one is known
//
//  Parameters:  CStatic& oCStatic
//               Object to be serialised
//
//               P3PmsgItem& oItemStatic
//               Serialisation item; layout in CStatic_Ext.h
//
//  Returns:     int
//               Characters of text written (0 for an image control), or
//               -1 for a text too long for a body (nothing written)
MsgcoreMFC_EXT int
CStatic_Serialise ( CStatic& oCStatic, P3PmsgItem& oItemStatic )
{
    const bool bImageControl = IsImageControl ( oCStatic.GetStyle() );
    CString strText;
    if ( !bImageControl )
      oCStatic.GetWindowText ( strText );
    if ( strText.GetLength() > CControl_TextMax )
      return -1;

    // NOTES: Truncated only when there is something to truncate, for the
    //        reason CControl_ChildCount gives
    if ( oItemStatic.IsDescendant() )
      oItemStatic.r_Desc().Truncate ( );
    if ( !bImageControl )
    {
      LPCWSTR lpszText = strText;
      oItemStatic.r_Desc() += P3PmsgItem ( L"Text", P3PmsgData(lpszText) );
    }

    // The image: written only when its ID is known, and otherwise taken out
    // of an item this was serialised into before
    int nKind = CStatic_ImageNone, nId = 0;
    if ( bImageControl && RecordedImage ( oCStatic.GetSafeHwnd(), nKind, nId ) )
    {
      oItemStatic.r_Attr().DeclareItem ( L"Image",   P3PmsgData((INT32)nKind), true );
      oItemStatic.r_Attr().DeclareItem ( L"ImageId", P3PmsgData((INT32)nId),   true );
    }
    else if ( oItemStatic.IsAttributed() )
    {
      oItemStatic.r_Attr().Delete ( L"Image"   );
      oItemStatic.r_Attr().Delete ( L"ImageId" );
    }
    CControl_WriteLayoutVersion ( oItemStatic, CStatic_LayoutVersion );
    return strText.GetLength ( );
}

//
//  Deserialises a CStatic's text and, when the body names one, its image
//  NOTES: Rules 1 to 4 (FixMe.md): replaces, validates everything first,
//         trusts nothing in the body, and only reads it.  The one exception
//         to rule 1, an absent Image, is explained in CStatic_Ext.h.
//
//  Parameters:  CStatic& oCStatic
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemStatic
//               Serialisation item, as written by CStatic_Serialise
//
//               HINSTANCE hResources
//               Module the image IDs are looked up in; NULL for the
//               system's own images
//
//  Returns:     int
//               Characters of text applied, or
//               -1 when the body was rejected and the control left as it was
MsgcoreMFC_EXT int
CStatic_Deserialise ( CStatic& oCStatic, const P3PmsgItem& oItemStatic, HINSTANCE hResources )
{
    int        nControlKind  = CStatic_ImageNone;
    const bool bImageControl = IsImageControl ( oCStatic.GetStyle(), &nControlKind );
    CString strText;
    bool    bImage = false;
    int     nKind  = CStatic_ImageNone, nId = 0;
    try
    {
      if ( !CControl_CheckLayoutVersion ( oItemStatic, CStatic_LayoutVersion ) )
        return -1;

      P3PmsgObject oText = CControl_FindChild ( oItemStatic, L"Text" );
      if ( !oText.IsVoid() )
      {
        P3PmsgField oField ( oText );
        if ( !CControl_ReadWstr ( oField.r_data(), strText, CStatic_DeserialiseMaxChars ) )
          return -1;
      }
      // An image control would read its text as a resource name
      if ( bImageControl && !strText.IsEmpty() )
        return -1;

      if ( !CControl_ReadAttrInt ( oItemStatic, L"Image", nKind, bImage ) )
        return -1;
      if ( bImage )
      {
        if ( nKind != CStatic_ImageNone && nKind != CStatic_ImageIcon && nKind != CStatic_ImageBitmap )
          return -1;
        if ( nKind != CStatic_ImageNone )
        {
          // The control must be able to show it, and the ID must be one
          if ( nKind != nControlKind )
            return -1;
          bool bId = false;
          if ( !CControl_ReadAttrInt ( oItemStatic, L"ImageId", nId, bId ) || !bId )
            return -1;
          if ( nId < 1 || nId > 0xFFFF )
            return -1;
        }
      }
    }
    catch ( P2Pevent *pEVT )
    {
      if ( pEVT )
        pEVT -> Cancel ( false );
      return -1;
    }

    // The image is loaded before anything is applied: a missing resource
    // rejects the body with the control untouched
    HANDLE hImage = nullptr;
    if ( bImage && nKind != CStatic_ImageNone )
    {
      hImage = ::LoadImageW ( hResources, MAKEINTRESOURCEW(nId)
                            , nKind == CStatic_ImageIcon ? IMAGE_ICON : IMAGE_BITMAP
                            , 0, 0, LR_SHARED | ( nKind == CStatic_ImageIcon ? LR_DEFAULTSIZE : 0 ) );
      if ( !hImage )
        return -1;
    }

    // Apply
    if ( !bImageControl )
      oCStatic.SetWindowText ( strText );
    if ( bImage && bImageControl )
      ApplyImage ( oCStatic.GetSafeHwnd(), nControlKind, nKind, nId, hImage );
    return strText.GetLength ( );
}


// PictureBox.cpp : implementation file
   //

//   #include "stdafx.h"
//   #include "PictureBox.h"
//   #include ".\picturebox.h"


// CPictureBox

IMPLEMENT_DYNAMIC(CPictureBox, CStatic)
CPictureBox::CPictureBox()
{
}

CPictureBox::~CPictureBox()
{
}


BEGIN_MESSAGE_MAP(CPictureBox, CStatic)
   ON_WM_PAINT()
END_MESSAGE_MAP()



// CPictureBox message handlers

void CPictureBox::ShowBitmap(CPaintDC *pdc)
{
   	//Create a device context to load the bitmap into
   	CDC dcMem;
   	dcMem.CreateCompatibleDC(pdc);

   	//Get the Display area available
   	CRect lRect;
   	GetClientRect(lRect);
   	lRect.NormalizeRect();

   	//select the bitmap into compatible device context
   	//CBitmap* pOldBitmap = (CBitmap*)dcMem.SelectObject(&m_bmpBitmap);
   	//m_bmpBitmap.SetBitmapDimension(lRect.Width(),lRect.Height());

   	//copy & resize the window to the dialog window
   	pdc->StretchBlt(0,0,lRect.Width(),lRect.Height(),&dcMem,0,0,m_bm.bmWidth,m_bm.bmHeight,SRCCOPY);
}
void CPictureBox::OnPaint()
{
   	CPaintDC dc(this); // device context for painting

   	RECT rect;
   	GetClientRect(&rect);
   	dc.FillSolidRect(&rect, RGB(255,255,255));

   	if( m_bmpBitmap.IsEmpty() )
   		ShowBitmap(&dc);
}
void
CPictureBox::LoadBitmap ( LPCTSTR lpszBitmap )
{
   	HBITMAP hBitmap
      //= (HBITMAP) ::LoadImage ( AfxGetInstanceHandle()
   	  //                        , m_strBitmap, IMAGE_BITMAP, 0, 0
   	  //                        , LR_LOADFROMFILE | LR_CREATEDIBSECTION|LR_LOADTRANSPARENT);
      = (HBITMAP) ::LoadImage ( AfxGetInstanceHandle()
   	                          , lpszBitmap, IMAGE_BITMAP, 0, 0
   	                          , /*LR_LOADFROMFILE |*/ LR_CREATEDIBSECTION|LR_LOADTRANSPARENT);

   	// Do we have a valid handle for the loaded image?
   	if ( hBitmap )
   	{
   		// Delete the current bitmap
   		m_bmpBitmap.Empty();
   		// Attach the currently loaded bitmap to the bitmap object
   		m_bmpBitmap.Attach(hBitmap);
   	}
   	m_bmpBitmap.GetBitmap(&m_bm);  //Get Bitmap Structure
    OnPaint();//TODO:LJM 25/11/2018
   	Invalidate();
}

void
CPictureBox::DrawItem ( LPDRAWITEMSTRUCT ds )
{
    UNREFERENCED_PARAMETER(ds);
//Do nothing
}
