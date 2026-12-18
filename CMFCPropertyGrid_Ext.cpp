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
//  Implementation for CMFCPropertyGridCtrl value serialisation
//

#include "StdAfx.h"
#include "Msgexception.h"
#include "CMFCPropertyGrid_Ext.h"
#include "CControl_Body.h"
#include <cfloat>
#include <cmath>
#include <map>
#include <typeinfo>
#include <vector>

namespace
{
    static_assert ( sizeof(LOGFONT) == sizeof(LOGFONTW), "a font row's blob is a LOGFONTW" );

    // NOTES: MFC keeps a font row's font and colour, and a row's spin range,
    //        in protected members with no setter.  A pointer to a member,
    //        taken in a class derived for that alone, reaches them without
    //        a cast of the object: the classes are never instantiated
    struct PropAccess : CMFCPropertyGridProperty
    {
        static DWORD CMFCPropertyGridProperty::* Flags ( ) { return &PropAccess::m_dwFlags;   }
        static int   CMFCPropertyGridProperty::* Min   ( ) { return &PropAccess::m_nMinValue; }
        static int   CMFCPropertyGridProperty::* Max   ( ) { return &PropAccess::m_nMaxValue; }
    };
    struct FontAccess : CMFCPropertyGridFontProperty
    {
        static LOGFONT  CMFCPropertyGridFontProperty::* Font  ( ) { return &FontAccess::m_lf;    }
        static COLORREF CMFCPropertyGridFontProperty::* Color ( ) { return &FontAccess::m_Color; }
    };
    // NOTES: afxpropertygridctrl.cpp's own value, not in its header
    constexpr DWORD dwHasSpin = 0x0004;

    // COleDateTime's range, in days
    constexpr double dDateMin = -657434.0;
    constexpr double dDateMax = 2958466.0;

    // A font size that is not a mistake: 16384 is GDI's own limit
    constexpr LONG nFontMax = 16384;

    using Rows = std::vector<CMFCPropertyGridProperty*>;

    enum class Kind { Group, Plain, Color, Font, Custom };

    bool
    Grid_VtKnown ( VARTYPE vt )
    {
        switch ( vt )
        {
          case VT_EMPTY:
          case VT_I1:  case VT_UI1: case VT_I2:  case VT_UI2:
          case VT_I4:  case VT_UI4: case VT_INT: case VT_UINT:
          case VT_I8:  case VT_UI8:
          case VT_R4:  case VT_R8:  case VT_DATE:
          case VT_BOOL: case VT_BSTR:
            return true;
        }
        return false;
    }

    //
    //  NOTES: By the object's exact class, so a class derived from one of
    //         MFC's, with its value somewhere else, is never taken for it
    Kind
    Grid_Kind ( const CMFCPropertyGridProperty& oProp )
    {
        const std::type_info& oType = typeid ( oProp );
        if ( oType == typeid(CMFCPropertyGridProperty) && oProp.IsGroup() )
          return Kind::Group;
        if ( oType == typeid(CMFCPropertyGridProperty) || oType == typeid(CMFCPropertyGridFileProperty) )
          return Grid_VtKnown ( oProp.GetValue().vt ) ? Kind::Plain : Kind::Custom;
        if ( oType == typeid(CMFCPropertyGridColorProperty) )
          return Kind::Color;
        if ( oType == typeid(CMFCPropertyGridFontProperty) )
          return Kind::Font;
        return Kind::Custom;
    }

    Rows
    Grid_TopRows ( const CMFCPropertyGridCtrl& oGrid )
    {
        Rows vRows;
        for ( int i = 0; i < oGrid.GetPropertyCount(); i++ )
          vRows.push_back ( oGrid.GetProperty ( i ) );
        return vRows;
    }

    Rows
    Grid_SubRows ( const CMFCPropertyGridProperty& oProp )
    {
        Rows vRows;
        for ( int i = 0; i < oProp.GetSubItemsCount(); i++ )
          vRows.push_back ( oProp.GetSubItem ( i ) );
        return vRows;
    }

    inline bool
    Grid_HasExpand ( const CMFCPropertyGridProperty& oProp )
    {
        return oProp.IsGroup() && oProp.GetSubItemsCount() > 0;
    }

    ///////////////////////////////////////////////////////////////////
    //  Writing a cell

    bool
    Grid_WriteValue ( const COleVariant& var, P3PmsgData& oData )
    {
        switch ( var.vt )
        {
          case VT_EMPTY: oData = P3PmsgData ( );                          return true;
          case VT_I1:    oData = P3PmsgData ( (INT08)var.cVal );          return true;
          case VT_UI1:   oData = P3PmsgData ( (UINT08)var.bVal );         return true;
          case VT_I2:    oData = P3PmsgData ( (INT16)var.iVal );          return true;
          case VT_UI2:   oData = P3PmsgData ( (UINT16)var.uiVal );        return true;
          case VT_I4:    oData = P3PmsgData ( (INT32)var.lVal );          return true;
          case VT_INT:   oData = P3PmsgData ( (INT32)var.intVal );        return true;
          case VT_UI4:   oData = P3PmsgData ( (UINT32)var.ulVal );        return true;
          case VT_UINT:  oData = P3PmsgData ( (UINT32)var.uintVal );      return true;
          case VT_I8:    oData = P3PmsgData ( (INT64)var.llVal );         return true;
          case VT_UI8:   oData = P3PmsgData ( (UINT64)var.ullVal );       return true;
          case VT_R4:    oData = P3PmsgData ( (float)var.fltVal );        return true;
          case VT_R8:    oData = P3PmsgData ( (double)var.dblVal );       return true;
          case VT_DATE:  oData = P3PmsgData ( (double)var.date );         return true;
          case VT_BOOL:  oData = P3PmsgData ( var.boolVal != VARIANT_FALSE ); return true;
          case VT_BSTR:
          {
            const CStringW strValue ( var.bstrVal, var.bstrVal ? (int)::SysStringLen ( var.bstrVal ) : 0 );
            if ( strValue.GetLength() > CControl_TextMax )
              return false;
            oData = P3PmsgData ( (LPCWSTR)strValue );
            return true;
          }
        }
        return false;
    }

    ///////////////////////////////////////////////////////////////////
    //  Reading a cell
    //  NOTES: Rule 3: every type is checked before a value is taken

    //
    //  An integer cell of any width.  BOOL is not one, though ReadAnyInt
    //  would take it.  bBig: a UINT64 above INT64_MAX, in uValue
    bool
    Grid_ReadInteger ( const P3PmsgData& oData, INT64& iValue, UINT64& uValue, bool& bBig )
    {
        bBig = false;
        switch ( oData.DataType() )
        {
          case VBLockData_INT08:  case VBLockData_UINT08:
          case VBLockData_INT16:  case VBLockData_UINT16:
          case VBLockData_INT32:  case VBLockData_UINT32:
          case VBLockData_INT64:
          {
            bool bUnsigned = false;
            return oData.ReadAnyInt ( iValue, bUnsigned );
          }
          case VBLockData_UINT64:
            uValue = oData.c_uint64 ( );
            if ( uValue > (UINT64)LLONG_MAX )
              bBig = true;
            else
              iValue = (INT64)uValue;
            return true;
        }
        return false;
    }

    bool
    Grid_ReadSigned ( const P3PmsgData& oData, INT64 iMin, INT64 iMax, INT64& iValue )
    {
        UINT64 uValue = 0;
        bool   bBig   = false;
        return Grid_ReadInteger ( oData, iValue, uValue, bBig ) && !bBig &&
               iValue >= iMin && iValue <= iMax;
    }

    bool
    Grid_ReadUnsigned ( const P3PmsgData& oData, UINT64 uMax, UINT64& uValue )
    {
        INT64 iValue = 0;
        bool  bBig   = false;
        if ( !Grid_ReadInteger ( oData, iValue, uValue, bBig ) )
          return false;
        if ( !bBig )
        {
          if ( iValue < 0 )
            return false;
          uValue = (UINT64)iValue;
        }
        return uValue <= uMax;
    }

    bool
    Grid_ReadReal ( const P3PmsgData& oData, double& dValue )
    {
        switch ( oData.DataType() )
        {
          case VBLockData_FLOAT:  dValue = oData.c_float  ( ); break;
          case VBLockData_DOUBLE: dValue = oData.c_double ( ); break;
          default:                return false;
        }
        return std::isfinite ( dValue ) != 0;
    }

    //
    //  A colour: 0 to 0x00FFFFFF, or none / automatic, 0xFFFFFFFF (or -1)
    bool
    Grid_ReadColor ( const P3PmsgData& oData, COLORREF& oColor )
    {
        INT64  iValue = 0;
        UINT64 uValue = 0;
        bool   bBig   = false;
        if ( !Grid_ReadInteger ( oData, iValue, uValue, bBig ) || bBig )
          return false;
        if ( iValue == -1 || iValue == 0xFFFFFFFFLL )
        {
          oColor = (COLORREF)-1;
          return true;
        }
        if ( iValue < 0 || iValue > 0x00FFFFFF )
          return false;
        oColor = (COLORREF)iValue;
        return true;
    }

    //
    //  The value for a plain row, of the row's own variant type
    bool
    Grid_ReadValue ( const P3PmsgData& oData, VARTYPE vt, COleVariant& var )
    {
        var.Clear ( );
        INT64  iValue = 0;
        UINT64 uValue = 0;
        double dValue = 0;
        switch ( vt )
        {
          case VT_EMPTY:
            return oData.DataType() == VBLockData_NULL;
          case VT_I1:
            if ( !Grid_ReadSigned ( oData, SCHAR_MIN, SCHAR_MAX, iValue ) ) return false;
            var.vt = VT_I1;  var.cVal = (CHAR)iValue;            return true;
          case VT_UI1:
            if ( !Grid_ReadUnsigned ( oData, UCHAR_MAX, uValue ) ) return false;
            var.vt = VT_UI1; var.bVal = (BYTE)uValue;            return true;
          case VT_I2:
            if ( !Grid_ReadSigned ( oData, SHRT_MIN, SHRT_MAX, iValue ) ) return false;
            var.vt = VT_I2;  var.iVal = (SHORT)iValue;           return true;
          case VT_UI2:
            if ( !Grid_ReadUnsigned ( oData, USHRT_MAX, uValue ) ) return false;
            var.vt = VT_UI2; var.uiVal = (USHORT)uValue;         return true;
          case VT_I4:
            if ( !Grid_ReadSigned ( oData, INT_MIN, INT_MAX, iValue ) ) return false;
            var.vt = VT_I4;  var.lVal = (LONG)iValue;            return true;
          case VT_INT:
            if ( !Grid_ReadSigned ( oData, INT_MIN, INT_MAX, iValue ) ) return false;
            var.vt = VT_INT; var.intVal = (INT)iValue;           return true;
          case VT_UI4:
            if ( !Grid_ReadUnsigned ( oData, UINT_MAX, uValue ) ) return false;
            var.vt = VT_UI4; var.ulVal = (ULONG)uValue;          return true;
          case VT_UINT:
            if ( !Grid_ReadUnsigned ( oData, UINT_MAX, uValue ) ) return false;
            var.vt = VT_UINT; var.uintVal = (UINT)uValue;        return true;
          case VT_I8:
            if ( !Grid_ReadSigned ( oData, LLONG_MIN, LLONG_MAX, iValue ) ) return false;
            var.vt = VT_I8;  var.llVal = iValue;                 return true;
          case VT_UI8:
            if ( !Grid_ReadUnsigned ( oData, ULLONG_MAX, uValue ) ) return false;
            var.vt = VT_UI8; var.ullVal = uValue;                return true;
          case VT_R4:
            if ( !Grid_ReadReal ( oData, dValue ) || std::fabs ( dValue ) > FLT_MAX ) return false;
            var.vt = VT_R4;  var.fltVal = (float)dValue;         return true;
          case VT_R8:
            if ( !Grid_ReadReal ( oData, dValue ) ) return false;
            var.vt = VT_R8;  var.dblVal = dValue;                return true;
          case VT_DATE:
            if ( !Grid_ReadReal ( oData, dValue ) || dValue < dDateMin || dValue >= dDateMax ) return false;
            var.vt = VT_DATE; var.date = dValue;                 return true;
          case VT_BOOL:
            if ( oData.DataType() != VBLockData_BOOL ) return false;
            var.vt = VT_BOOL; var.boolVal = oData.c_bool() ? VARIANT_TRUE : VARIANT_FALSE;
            return true;
          case VT_BSTR:
          {
            CString strValue;
            if ( !CControl_ReadWstr ( oData, strValue, CControl_TextMax ) )
              return false;
            var = COleVariant ( (LPCTSTR)strValue );
            return true;
          }
        }
        return false;
    }

    //
    //  What the row itself allows: its option list, and its spin range
    bool
    Grid_RowAllows ( CMFCPropertyGridProperty& oProp, const COleVariant& var )
    {
        if ( var.vt == VT_BSTR && oProp.GetOptionCount() > 0 && !oProp.IsAllowEdit() )
        {
          const CString strValue ( var.bstrVal, var.bstrVal ? (int)::SysStringLen ( var.bstrVal ) : 0 );
          bool bFound = false;
          for ( int i = 0; i < oProp.GetOptionCount() && !bFound; i++ )
            bFound = strValue == oProp.GetOption ( i );
          if ( !bFound )
            return false;
        }
        if ( oProp.*PropAccess::Flags() & dwHasSpin )
        {
          INT64 iValue = 0;
          switch ( var.vt )
          {
            case VT_I2:   iValue = var.iVal;    break;
            case VT_UI2:  iValue = var.uiVal;   break;
            case VT_I4:   iValue = var.lVal;    break;
            case VT_INT:  iValue = var.intVal;  break;
            case VT_UI4:  iValue = var.ulVal;   break;
            case VT_UINT: iValue = var.uintVal; break;
            default:      return true;          // MFC has no spin for others
          }
          const int nMin = oProp.*PropAccess::Min();
          const int nMax = oProp.*PropAccess::Max();
          if ( iValue < min ( nMin, nMax ) || iValue > max ( nMin, nMax ) )
            return false;
        }
        return true;
    }

    bool
    Grid_ReadFont ( const P3PmsgData& oData, UINT uDpi, LOGFONTW& oFont )
    {
        const UCHAR uType = oData.DataType ( );
        if ( uType < VBLockData_BLOB08 || uType > VBLockData_BLOB32var ||
             oData.c_size() != sizeof(LOGFONTW)                          )
          return false;
        if ( oData.c_vBlobCopy ( &oFont, sizeof(oFont) ) != sizeof(oFont) )
          return false;
        if ( !wmemchr ( oFont.lfFaceName, L'\0', LF_FACESIZE )             ||
             oFont.lfHeight     < -nFontMax || oFont.lfHeight     > nFontMax ||
             oFont.lfWidth      < -nFontMax || oFont.lfWidth      > nFontMax ||
             oFont.lfEscapement  < -3600    || oFont.lfEscapement  > 3600    ||
             oFont.lfOrientation < -3600    || oFont.lfOrientation > 3600    ||
             oFont.lfWeight < 0 || oFont.lfWeight > 1000                     ||
             oFont.lfItalic > 1 || oFont.lfUnderline > 1 || oFont.lfStrikeOut > 1 )
          return false;
        oFont.lfHeight = CControl_ToDevice ( oFont.lfHeight, uDpi );
        oFont.lfWidth  = CControl_ToDevice ( oFont.lfWidth,  uDpi );
        return true;
    }

    //
    //  An attribute's cell, or a void object when there is none
    P3PmsgObject
    Grid_FindAttr ( const P3PmsgItem& oItem, LPCWSTR lpszName )
    {
        if ( !oItem.IsAttributed() )
          return P3PmsgObject ( );
        return oItem.r_Attr().SelectObject ( lpszName );
    }

    ///////////////////////////////////////////////////////////////////
    //  Serialising

    struct WriteState
    {
        const CMFCPropertyGrid_RowHandler *pHandler = nullptr;
        UINT                               uDpi     = CWnd_LayoutDpiLogical;
        int                                nRows    = 0;
    };

    bool
    Grid_WriteRows ( P3PmsgItem& oItemParent, const Rows& vRows, int nDepth, WriteState& oState )
    {
        if ( vRows.empty() )
          return true;
        if ( nDepth > CMFCPropertyGrid_SerialiseMaxDepth )
          return false;
        for ( CMFCPropertyGridProperty *pProp : vRows )
        {
          if ( !pProp || ++oState.nRows > CMFCPropertyGrid_SerialiseMax )
            return false;
          P3PmsgData oData;
          COLORREF   oFontColor = 0;
          const Kind eKind      = Grid_Kind ( *pProp );
          switch ( eKind )
          {
            case Kind::Group:
              break;
            case Kind::Plain:
              if ( !Grid_WriteValue ( pProp->GetValue(), oData ) )
                return false;
              break;
            case Kind::Color:
              oData = P3PmsgData ( (UINT32)static_cast<CMFCPropertyGridColorProperty*>(pProp)->GetColor() );
              break;
            case Kind::Font:
            {
              CMFCPropertyGridFontProperty *pFont = static_cast<CMFCPropertyGridFontProperty*>(pProp);
              LOGFONTW oFont = *pFont->GetLogFont ( );
              oFont.lfHeight = CControl_ToLogical ( oFont.lfHeight, oState.uDpi );
              oFont.lfWidth  = CControl_ToLogical ( oFont.lfWidth,  oState.uDpi );
              oData          = P3PmsgData ( &oFont, (VBLsize)sizeof(oFont) );
              oFontColor     = pFont->GetColor ( );
              break;
            }
            case Kind::Custom:
              if ( !oState.pHandler || !oState.pHandler->pfnSave ||
                   !oState.pHandler->pfnSave ( *pProp, oData, oState.pHandler->pvContext ) )
                return false;
              break;
          }
          P3PmsgItem oRow = CControl_TextItem ( CString ( pProp->GetName() ), oData );
          if ( Grid_HasExpand ( *pProp ) )
            oRow.r_Attr().DeclareItem ( L"exp", P3PmsgData((INT32)( pProp->IsExpanded() ? 1 : 0 )), true );
          if ( eKind == Kind::Font )
            oRow.r_Attr().DeclareItem ( L"color", P3PmsgData((UINT32)oFontColor), true );
          if ( !Grid_WriteRows ( oRow, Grid_SubRows ( *pProp ), nDepth + 1, oState ) )
            return false;
          oItemParent.r_Desc() += oRow;
        }
        return true;
    }

    ///////////////////////////////////////////////////////////////////
    //  Deserialising
    //  NOTES: The body is read whole into plans, one per row it names, and
    //         only then applied.  A plan also keeps the row's earlier state,
    //         for the undo

    struct Plan
    {
        CMFCPropertyGridProperty *pProp   = nullptr;
        Kind                      eKind   = Kind::Group;
        int                       nExpand = -1;        // -1: not named
        COleVariant               varValue;
        COLORREF                  oColor  = 0;
        LOGFONTW                  oFont   = { };
        P3PmsgData                oCustom;
        // The row as it was
        COleVariant               varBefore;
        COLORREF                  oColorBefore  = 0;
        LOGFONTW                  oFontBefore   = { };
        P3PmsgData                oCustomBefore;
        BOOL                      bExpandBefore = FALSE;
        bool                      bChanged      = false;
    };

    struct ReadState
    {
        const CMFCPropertyGrid_RowHandler *pHandler = nullptr;
        UINT                               uDpi     = CWnd_LayoutDpiLogical;
        std::vector<Plan>                  vPlans;
    };

    bool
    Grid_ParseRow ( const P3PmsgItem& oRow, CMFCPropertyGridProperty& oProp, ReadState& oState, Plan& oPlan )
    {
        oPlan.pProp = &oProp;
        oPlan.eKind = Grid_Kind ( oProp );
        const P3PmsgData& oData = oRow.r_data ( );
        switch ( oPlan.eKind )
        {
          case Kind::Group:
            if ( oData.DataType() != VBLockData_NULL )
              return false;
            break;
          case Kind::Plain:
            if ( !Grid_ReadValue ( oData, oProp.GetValue().vt, oPlan.varValue ) ||
                 !Grid_RowAllows ( oProp, oPlan.varValue )                         )
              return false;
            break;
          case Kind::Color:
            if ( !Grid_ReadColor ( oData, oPlan.oColor ) )
              return false;
            break;
          case Kind::Font:
          {
            if ( !Grid_ReadFont ( oData, oState.uDpi, oPlan.oFont ) )
              return false;
            oPlan.oColor = (COLORREF)-1;
            P3PmsgObject oObj = Grid_FindAttr ( oRow, L"color" );
            if ( !oObj.IsVoid() )
            {
              P3PmsgField oField ( oObj );
              if ( !Grid_ReadColor ( oField.r_data(), oPlan.oColor ) )
                return false;
            }
            break;
          }
          case Kind::Custom:
            if ( !oState.pHandler || !oState.pHandler->pfnCheck || !oState.pHandler->pfnLoad ||
                 !oState.pHandler->pfnSave                                                    ||
                 !oState.pHandler->pfnCheck ( oProp, oData, oState.pHandler->pvContext )         )
              return false;
            oPlan.oCustom = oData;
            break;
        }
        int  nExpand  = 0;
        bool bPresent = false;
        if ( !CControl_ReadAttrInt ( oRow, L"exp", nExpand, bPresent ) )
          return false;
        if ( bPresent && Grid_HasExpand ( oProp ) )
          oPlan.nExpand = nExpand != 0;
        return true;
    }

    //
    //  Reads and validates the children of one item, against the rows they
    //  name, and theirs
    //  NOTES: The depth is checked before a level is read, so the recursion
    //         is never deeper than the limit
    bool
    Grid_ParseRows ( const P3PmsgItem& oItemParent, const Rows& vRows, int nDepth, ReadState& oState )
    {
        const int nCount = CControl_ChildCount ( oItemParent );
        if ( nCount == 0 )
          return true;
        if ( nCount < 0 || nDepth > CMFCPropertyGrid_SerialiseMaxDepth ||
             nCount > CMFCPropertyGrid_SerialiseMax - (int)oState.vPlans.size() )
          return false;

        // The rows of this level by label, in order
        std::map<CString, Rows> mapRows;
        for ( CMFCPropertyGridProperty *pProp : vRows )
          mapRows[CString(pProp->GetName())].push_back ( pProp );
        std::map<CString, size_t> mapUsed;

        P3PmsgCurs oCurs ( oItemParent.r_Desc() );
        for ( int i = 0; i < nCount; i++ )
        {
          // NOTES: Again for each item: the ones before it had children too
          if ( oState.vPlans.size() >= (size_t)CMFCPropertyGrid_SerialiseMax || !oCurs.Goto ( i ) )
            return false;
          const P3PmsgItem& oRow = oCurs.r_item ( );
          CString strLabel;
          if ( !CControl_ReadText ( oRow, strLabel ) )
            return false;
          const auto it = mapRows.find ( strLabel );
          size_t&    nUsed = mapUsed[strLabel];
          if ( it == mapRows.end() || nUsed >= it->second.size() )
            return false;                  // a row this grid has not got
          CMFCPropertyGridProperty& oProp = *it->second[nUsed++];
          Plan oPlan;
          if ( !Grid_ParseRow ( oRow, oProp, oState, oPlan ) )
            return false;
          oState.vPlans.push_back ( oPlan );
          if ( !Grid_ParseRows ( oRow, Grid_SubRows ( oProp ), nDepth + 1, oState ) )
            return false;
        }
        return true;
    }

    //
    //  Whether a row already holds a value
    //  NOTES: COleVariant's == asserts on VT_INT and VT_UINT, the types
    //         Msgcore gives INT32 and UINT32 cells (P2PmsgData_var), so a
    //         P2PropertiesWnd row has them; both are compared here
    bool
    Grid_SameValue ( const COleVariant& varHeld, const COleVariant& var )
    {
        if ( varHeld.vt != var.vt )
          return false;
        if ( var.vt == VT_INT )
          return varHeld.intVal == var.intVal;
        if ( var.vt == VT_UINT )
          return varHeld.uintVal == var.uintVal;
        return varHeld == var;
    }

    //
    //  Keeps a row's state before it is changed
    bool
    Grid_Keep ( Plan& oPlan, const CMFCPropertyGrid_RowHandler *pHandler )
    {
        CMFCPropertyGridProperty& oProp = *oPlan.pProp;
        oPlan.bExpandBefore = oProp.IsExpanded ( );
        switch ( oPlan.eKind )
        {
          case Kind::Group:
            break;
          case Kind::Plain:
            oPlan.varBefore = oProp.GetValue ( );
            break;
          case Kind::Color:
            oPlan.oColorBefore = static_cast<CMFCPropertyGridColorProperty&>(oProp).GetColor ( );
            break;
          case Kind::Font:
            oPlan.oFontBefore  = static_cast<CMFCPropertyGridFontProperty&>(oProp).*FontAccess::Font();
            oPlan.oColorBefore = static_cast<CMFCPropertyGridFontProperty&>(oProp).*FontAccess::Color();
            break;
          case Kind::Custom:
            return pHandler->pfnSave ( oProp, oPlan.oCustomBefore, pHandler->pvContext ) != FALSE;
        }
        return true;
    }

    //
    //  Sets one row, to the plan or back to what it was
    bool
    Grid_Set ( Plan& oPlan, bool bUndo, const CMFCPropertyGrid_RowHandler *pHandler )
    {
        CMFCPropertyGridProperty& oProp = *oPlan.pProp;
        bool bDone = true;
        oPlan.bChanged = false;
        switch ( oPlan.eKind )
        {
          case Kind::Group:
            break;
          case Kind::Plain:
          {
            const COleVariant& var = bUndo ? oPlan.varBefore : oPlan.varValue;
            if ( !Grid_SameValue ( oProp.GetValue(), var ) )
            {
              oProp.SetValue ( var );
              oPlan.bChanged = true;
            }
            break;
          }
          case Kind::Color:
          {
            CMFCPropertyGridColorProperty& oColorProp = static_cast<CMFCPropertyGridColorProperty&>(oProp);
            const COLORREF oColor = bUndo ? oPlan.oColorBefore : oPlan.oColor;
            if ( oColorProp.GetColor() != oColor )
            {
              oColorProp.SetColor ( oColor );
              oPlan.bChanged = true;
            }
            break;
          }
          case Kind::Font:
          {
            const LOGFONTW& oFont  = bUndo ? oPlan.oFontBefore  : oPlan.oFont;
            const COLORREF  oColor = bUndo ? oPlan.oColorBefore : oPlan.oColor;
            LOGFONT&        oHeld  = static_cast<CMFCPropertyGridFontProperty&>(oProp).*FontAccess::Font();
            COLORREF&       oHeldColor = static_cast<CMFCPropertyGridFontProperty&>(oProp).*FontAccess::Color();
            if ( memcmp ( &oHeld, &oFont, sizeof(oFont) ) != 0 || oHeldColor != oColor )
            {
              oHeld      = oFont;
              oHeldColor = oColor;
              oProp.Redraw ( );
              oPlan.bChanged = true;
            }
            break;
          }
          case Kind::Custom:
            bDone = pHandler->pfnLoad ( oProp, bUndo ? oPlan.oCustomBefore : oPlan.oCustom
                                      , pHandler->pvContext ) != FALSE;
            // NOTES: Msgcore's operator == compares type and bytes; it is not
            //        declared const
            oPlan.bChanged = bDone && !( const_cast<P3PmsgData&>(oPlan.oCustomBefore) == oPlan.oCustom );
            break;
        }
        // NOTES: After the value, and only when it was set: an undo puts back
        //        the rows it reached
        if ( bDone && ( oPlan.nExpand >= 0 || bUndo ) )
        {
          const BOOL bExpand = bUndo ? oPlan.bExpandBefore : (BOOL)oPlan.nExpand;
          if ( Grid_HasExpand ( oProp ) && oProp.IsExpanded() != bExpand )
            oProp.Expand ( bExpand );
        }
        return bDone;
    }
}

//
//  Serialises the values of a property grid's rows
//
//  Parameters:  CMFCPropertyGridCtrl& oGrid
//               Object to be serialised
//
//               P3PmsgItem& oItemGrid
//               Serialisation item; layout in CMFCPropertyGrid_Ext.h.  Its
//               entries are replaced.
//
//               const CMFCPropertyGrid_RowHandler *pHandler
//               For rows the pair does not know, or nullptr
//
//  Returns:     int
//               Rows written, at every level, or
//               -1 for a grid over the limits or with a row nothing can
//               write, or when the body could not be built
MsgcoreMFC_EXT int
CMFCPropertyGrid_Serialise ( CMFCPropertyGridCtrl& oGrid, P3PmsgItem& oItemGrid
                           , const CMFCPropertyGrid_RowHandler *pHandler )
{
    if ( !oGrid.GetSafeHwnd() )
      return -1;
    try
    {
      WriteState oState;
      oState.pHandler = pHandler;
      oState.uDpi     = CWnd_LayoutDpi ( oGrid.GetSafeHwnd() );
      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemGrid.IsDescendant() )
        oItemGrid.r_Desc().Truncate ( );
      if ( !Grid_WriteRows ( oItemGrid, Grid_TopRows ( oGrid ), 1, oState ) )
      {
        // NOTES: Not left half written
        if ( oItemGrid.IsDescendant() )
          oItemGrid.r_Desc().Truncate ( );
        return -1;
      }
      CControl_WriteLayoutVersion ( oItemGrid, CMFCPropertyGrid_LayoutVersion );
      return oState.nRows;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises the values of a property grid's rows
//  NOTES: Rules 2 to 4 (FixMe.md); rule 1 as the header says.  An apply
//         that fails part way is undone.
//
//  Parameters:  CMFCPropertyGridCtrl& oGrid
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemGrid
//               Serialisation item, as written by CMFCPropertyGrid_Serialise
//
//               const CMFCPropertyGrid_RowHandler *pHandler
//               For rows the pair does not know, or nullptr
//
//  Returns:     int
//               Rows the body named, at every level (0 for an empty body),
//               or -1 when refused, and the grid is as it was
MsgcoreMFC_EXT int
CMFCPropertyGrid_Deserialise ( CMFCPropertyGridCtrl& oGrid, const P3PmsgItem& oItemGrid
                             , const CMFCPropertyGrid_RowHandler *pHandler )
{
    if ( !oGrid.GetSafeHwnd() )
      return -1;
    ReadState oState;
    oState.pHandler = pHandler;
    oState.uDpi     = CWnd_LayoutDpi ( oGrid.GetSafeHwnd() );
    bool bValidated = false;
    try
    {
      bValidated = CControl_CheckLayoutVersion ( oItemGrid, CMFCPropertyGrid_LayoutVersion ) &&
                   Grid_ParseRows ( oItemGrid, Grid_TopRows ( oGrid ), 1, oState );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;

    // Keep every row's state first: a handler that cannot give it refuses
    // the body before anything has changed
    for ( Plan& oPlan : oState.vPlans )
      if ( !Grid_Keep ( oPlan, pHandler ) )
        return -1;

    const size_t nPlans = oState.vPlans.size ( );
    for ( size_t i = 0; i < nPlans; i++ )
    {
      if ( Grid_Set ( oState.vPlans[i], false, pHandler ) )
        continue;
      // Undo the rows before it, last first
      for ( size_t j = i; j-- > 0; )
        Grid_Set ( oState.vPlans[j], true, pHandler );
      return -1;
    }
    if ( pHandler && pHandler->pfnChanged )
      for ( Plan& oPlan : oState.vPlans )
        if ( oPlan.bChanged )
          pHandler->pfnChanged ( *oPlan.pProp, pHandler->pvContext );
    return (int)nPlans;
}
