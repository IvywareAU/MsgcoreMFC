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
//  Implementation for CDateTimeCtrl and CMonthCalCtrl extensions
//

#include "StdAfx.h"
#include "CDateCtrl_Ext.h"
#include "CTime_Ext.h"
#include "CControl_Body.h"

namespace
{
    //
    //  A date and time as the body holds them; nDate 0 is none
    struct Moment
    {
        int nDate = 0;        // YYYYMMDD
        int nTime = 0;        // HHMMSS
        Moment ( ) = default;
        explicit Moment ( const SYSTEMTIME& st )
          : nDate ( st.wYear * 10000 + st.wMonth * 100 + st.wDay )
          , nTime ( st.wHour * 10000 + st.wMinute * 100 + st.wSecond ) { }
        INT64 Order ( ) const { return (INT64)nDate * 1000000 + nTime; }
        SYSTEMTIME System ( ) const
        {
            SYSTEMTIME st = { };
            st.wYear   = (WORD)( nDate / 10000 );
            st.wMonth  = (WORD)( nDate / 100 % 100 );
            st.wDay    = (WORD)( nDate % 100 );
            st.wHour   = (WORD)( nTime / 10000 );
            st.wMinute = (WORD)( nTime / 100 % 100 );
            st.wSecond = (WORD)( nTime % 100 );
            // NOTES: The controls ask for the weekday to be right
            FILETIME ft;
            if ( ::SystemTimeToFileTime ( &st, &ft ) )
              ::FileTimeToSystemTime ( &ft, &st );
            return st;
        }
        bool IsValid ( ) const
        {
            if ( nDate < 17520914 || nDate > 99991231 || nTime < 0 || nTime > 235959 )
              return false;
            const int nMonth = nDate / 100 % 100, nDay = nDate % 100;
            return nMonth >= 1 && nMonth <= 12 && nDay >= 1 && nDay <= DaysInMonth ( nDate / 10000, nMonth ) &&
                   nTime / 100 % 100 <= 59 && nTime % 100 <= 59;
        }
    };
    struct State
    {
        Moment oDate, oUntil, oLeast, oMost;
    };

    inline bool
    Within ( const Moment& o, const State& oState )
    {
        return ( !oState.oLeast.nDate || o.Order() >= oState.oLeast.Order() ) &&
               ( !oState.oMost.nDate  || o.Order() <= oState.oMost.Order()  );
    }

    //
    //  Writes a date, or takes away one an earlier save left in the item
    void
    WriteDate ( P3PmsgItem& oItemDate, LPCWSTR lpszDate, LPCWSTR lpszTime, const Moment& o )
    {
        // NOTES: 0 reads as none, like absent, so nothing need be removed
        oItemDate.r_Attr().DeclareItem ( lpszDate, P3PmsgData((INT32)o.nDate), true );
        if ( lpszTime )
          oItemDate.r_Attr().DeclareItem ( lpszTime, P3PmsgData((INT32)o.nTime), true );
    }
    bool
    ReadDate ( const P3PmsgItem& oItemDate, LPCWSTR lpszDate, LPCWSTR lpszTime, Moment& o )
    {
        bool bPresent = false;
        if ( !CControl_ReadAttrInt ( oItemDate, lpszDate, o.nDate, bPresent ) ||
             ( lpszTime && !CControl_ReadAttrInt ( oItemDate, lpszTime, o.nTime, bPresent ) ) )
          return false;
        return o.nDate == 0 ? o.nTime == 0 : o.IsValid ( );
    }

    //
    //  Reads and validates a body, all but what depends on the control
    //  NOTES: Rules 3 and 4 (FixMe.md): the body is only read
    bool
    Read ( const P3PmsgItem& oItemDate, bool bPicker, State& o )
    {
        o = State ( );
        try
        {
          if ( !CControl_CheckLayoutVersion ( oItemDate, CDateCtrl_LayoutVersion )                  ||
               !ReadDate ( oItemDate, L"Date",  bPicker ? L"Time"      : nullptr, o.oDate  )        ||
               !ReadDate ( oItemDate, L"Least", bPicker ? L"LeastTime" : nullptr, o.oLeast )        ||
               !ReadDate ( oItemDate, L"Most",  bPicker ? L"MostTime"  : nullptr, o.oMost  )        ||
               ( !bPicker && !ReadDate ( oItemDate, L"Until", nullptr, o.oUntil ) )                    )
            return false;
          if ( !o.oUntil.nDate )
            o.oUntil = o.oDate;
          if ( o.oLeast.nDate && o.oMost.nDate && o.oLeast.Order() > o.oMost.Order() )
            return false;
          return !o.oDate.nDate ||
                 ( Within ( o.oDate, o ) && Within ( o.oUntil, o ) && o.oUntil.Order() >= o.oDate.Order() );
        }
        catch_pP2Pevent_Cancel
        catch_pCException_Cancel
        catch_ALL_Cancel
        return false;
    }

    //
    //  The limits, by the message of either control
    void
    CaptureLimits ( HWND hCtrl, UINT nGetRange, State& o )
    {
        SYSTEMTIME  aLimit[2] = { };
        const DWORD dwFlags   = (DWORD)::SendMessage ( hCtrl, nGetRange, 0, (LPARAM)aLimit );
        if ( dwFlags & GDTR_MIN )
          o.oLeast = Moment ( aLimit[0] );
        if ( dwFlags & GDTR_MAX )
          o.oMost  = Moment ( aLimit[1] );
    }
    bool
    ApplyLimits ( HWND hCtrl, UINT nSetRange, const State& o )
    {
        // NOTES: Cleared first: a limit that is not named may stay otherwise
        SYSTEMTIME aLimit[2] = { };
        ::SendMessage ( hCtrl, nSetRange, 0, (LPARAM)aLimit );
        DWORD dwFlags = 0;
        if ( o.oLeast.nDate )
        {
          dwFlags  |= GDTR_MIN;
          aLimit[0] = o.oLeast.System ( );
        }
        if ( o.oMost.nDate )
        {
          dwFlags  |= GDTR_MAX;
          aLimit[1] = o.oMost.System ( );
        }
        return !dwFlags || ::SendMessage ( hCtrl, nSetRange, dwFlags, (LPARAM)aLimit ) != 0;
    }

    // The picker
    bool
    CapturePicker ( HWND hCtrl, State& o )
    {
        o = State ( );
        SYSTEMTIME  st      = { };
        const DWORD dwState = (DWORD)::SendMessage ( hCtrl, DTM_GETSYSTEMTIME, 0, (LPARAM)&st );
        if ( dwState != GDT_VALID && dwState != GDT_NONE )
          return false;
        if ( dwState == GDT_VALID )
          o.oDate = Moment ( st );
        CaptureLimits ( hCtrl, DTM_GETRANGE, o );
        return true;
    }
    bool
    ApplyPicker ( HWND hCtrl, const State& o )
    {
        if ( !ApplyLimits ( hCtrl, DTM_SETRANGE, o ) )
          return false;
        const SYSTEMTIME st = o.oDate.System ( );
        return ::SendMessage ( hCtrl, DTM_SETSYSTEMTIME, o.oDate.nDate ? GDT_VALID : GDT_NONE, (LPARAM)&st ) != 0;
    }

    // The calendar
    bool
    CaptureCalendar ( HWND hCtrl, bool bMany, State& o )
    {
        o = State ( );
        SYSTEMTIME aDay[2] = { };
        if ( !::SendMessage ( hCtrl, bMany ? MCM_GETSELRANGE : MCM_GETCURSEL, 0, (LPARAM)aDay ) )
          return false;
        o.oDate  = Moment ( aDay[0] );
        o.oUntil = Moment ( aDay[bMany ? 1 : 0] );
        CaptureLimits ( hCtrl, MCM_GETRANGE, o );
        // NOTES: A calendar has days only; the times it answers mean nothing
        o.oDate.nTime = o.oUntil.nTime = o.oLeast.nTime = o.oMost.nTime = 0;
        return true;
    }
    bool
    ApplyCalendar ( HWND hCtrl, bool bMany, const State& o )
    {
        if ( !ApplyLimits ( hCtrl, MCM_SETRANGE, o ) )
          return false;
        SYSTEMTIME aDay[2] = { o.oDate.System ( ), o.oUntil.System ( ) };
        return ::SendMessage ( hCtrl, bMany ? MCM_SETSELRANGE : MCM_SETCURSEL, 0, (LPARAM)aDay ) != 0;
    }
    inline bool
    IsMany ( HWND hCtrl )
    {
        return ( ::GetWindowLong ( hCtrl, GWL_STYLE ) & MCS_MULTISELECT ) != 0;
    }

    BOOL
    Write ( P3PmsgItem& oItemDate, bool bPicker, const State& o )
    {
        try
        {
          WriteDate ( oItemDate, L"Date",  bPicker ? L"Time"      : nullptr, o.oDate );
          WriteDate ( oItemDate, L"Least", bPicker ? L"LeastTime" : nullptr, o.oLeast );
          WriteDate ( oItemDate, L"Most",  bPicker ? L"MostTime"  : nullptr, o.oMost );
          if ( !bPicker )
            WriteDate ( oItemDate, L"Until", nullptr, o.oUntil );
          CControl_WriteLayoutVersion ( oItemDate, CDateCtrl_LayoutVersion );
          return TRUE;
        }
        catch_pP2Pevent_Cancel
        catch_pCException_Cancel
        catch_ALL_Cancel
        return FALSE;
    }
}

//
//  Serialise and deserialise the two controls
//  NOTES: Rules 1 to 4 (FixMe.md): a restore replaces, validates everything
//         first, trusts nothing in the body, and only reads it.  One the
//         control refuses part way is rolled back.
//
//  Parameters:  The control
//               Object to be serialised, or deserialised into
//
//               P3PmsgItem& oItemDate
//               Serialisation item; layout in CDateCtrl_Ext.h
//
//  Returns:     BOOL
//               TRUE, or FALSE when the control is not a window, its state
//               cannot be written, or the body was rejected and the control
//               left as it was
MsgcoreMFC_EXT BOOL
CDateTimeCtrl_Serialise ( CDateTimeCtrl& oCDateTime, P3PmsgItem& oItemDate )
{
    const HWND hCtrl = oCDateTime.GetSafeHwnd ( );
    State      o;
    return ::IsWindow ( hCtrl ) && CapturePicker ( hCtrl, o ) && Write ( oItemDate, true, o );
}
MsgcoreMFC_EXT BOOL
CDateTimeCtrl_Deserialise ( CDateTimeCtrl& oCDateTime, const P3PmsgItem& oItemDate )
{
    const HWND hCtrl = oCDateTime.GetSafeHwnd ( );
    State      o, oPrevious;
    if ( !::IsWindow ( hCtrl ) || !Read ( oItemDate, true, o ) )
      return FALSE;
    if ( !o.oDate.nDate && !( oCDateTime.GetStyle() & DTS_SHOWNONE ) )
      return FALSE;
    if ( !CapturePicker ( hCtrl, oPrevious ) )
      return FALSE;
    if ( ApplyPicker ( hCtrl, o ) )
      return TRUE;
    ApplyPicker ( hCtrl, oPrevious );
    return FALSE;
}

MsgcoreMFC_EXT BOOL
CMonthCalCtrl_Serialise ( CMonthCalCtrl& oCMonthCal, P3PmsgItem& oItemDate )
{
    const HWND hCtrl = oCMonthCal.GetSafeHwnd ( );
    State      o;
    return ::IsWindow ( hCtrl ) && CaptureCalendar ( hCtrl, IsMany ( hCtrl ), o ) && Write ( oItemDate, false, o );
}
MsgcoreMFC_EXT BOOL
CMonthCalCtrl_Deserialise ( CMonthCalCtrl& oCMonthCal, const P3PmsgItem& oItemDate )
{
    const HWND hCtrl = oCMonthCal.GetSafeHwnd ( );
    State      o, oPrevious;
    if ( !::IsWindow ( hCtrl ) || !Read ( oItemDate, false, o ) || !o.oDate.nDate )
      return FALSE;
    const bool bMany = IsMany ( hCtrl );
    if ( o.oUntil.nDate != o.oDate.nDate )
    {
      const SYSTEMTIME stFirst = o.oDate.System ( ), stLast = o.oUntil.System ( );
      const int        nDays   = (int)( COleDateTime ( stLast ) - COleDateTime ( stFirst ) ).GetTotalDays ( ) + 1;
      if ( !bMany || nDays > oCMonthCal.GetMaxSelCount ( ) )
        return FALSE;
    }
    if ( !CaptureCalendar ( hCtrl, bMany, oPrevious ) )
      return FALSE;
    if ( ApplyCalendar ( hCtrl, bMany, o ) )
      return TRUE;
    ApplyCalendar ( hCtrl, bMany, oPrevious );
    return FALSE;
}
