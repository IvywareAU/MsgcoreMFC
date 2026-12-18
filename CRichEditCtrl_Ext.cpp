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
//  Implementation for CRichEditCtrl extensions
//

#include "StdAfx.h"
#include "CRichEditCtrl_Ext.h"
#include "CControl_Body.h"

#include <algorithm>
#include <string>
#include <string_view>

namespace
{
    ///////////////////////////////////////////////////////////////////
    //  RTF

    //
    //  The control words a checked RTF may use, in strcmp order
    //  NOTES: What rich edit 5 and 10 write for the formatting its own
    //         interface offers, and the same words' close relatives.  A list
    //         of what is allowed, not of what is dangerous: RTF has some
    //         1,800 words, and one left out here costs formatting only
    constexpr std::string_view c_aAllowed[] =
    {
      "ansi", "ansicpg", "b", "blue", "bullet", "caps", "cb", "cf", "colortbl"
    , "deff", "deflang", "deflangfe", "deftab", "dn", "emdash", "emspace", "endash", "enspace"
    , "expnd", "expndtw", "f", "fbidi", "fcharset", "fdecor", "fi", "fmodern", "fnil", "fonttbl"
    , "fprq", "froman", "fs", "fscript", "fswiss", "ftech", "green", "highlight", "i", "kerning"
    , "lang", "langfe", "langnp", "ldblquote", "li", "lin", "line", "lquote", "ltrch", "ltrmark", "ltrpar"
    , "noproof", "nosupersub", "nouicompat", "nowidctlpar", "par", "pard", "plain"
    , "pndec", "pnf", "pnindent", "pnlcltr", "pnlcrm", "pnlvlblt", "pnlvlbody", "pnlvlcont"
    , "pnstart", "pntext", "pntxta", "pntxtb", "pnucltr", "pnucrm"
    , "qc", "qj", "ql", "qr", "rdblquote", "red", "ri", "rin", "rquote", "rtlch", "rtlmark", "rtlpar"
    , "sa", "saauto", "sb", "sbauto", "scaps", "sl", "slmult", "strike", "striked", "sub", "super"
    , "tab", "tqc", "tqdec", "tqr", "tx", "u", "uc", "ul", "uld", "uldash", "uldashd", "uldashdd", "uldb"
    , "ulhwave", "ulnone", "ulth", "ulw", "ulwave", "up", "viewkind", "widctlpar"
    };
    constexpr int c_nMaxDepth  = 32;       // groups inside groups
    constexpr int c_nMaxIndex  = 1023;     // a font's or colour's number
    constexpr int c_nMaxValue  = 999999;   // any other number

    inline bool IsLetter ( char ch ) { return ( ch >= 'a' && ch <= 'z' ) || ( ch >= 'A' && ch <= 'Z' ); }
    inline bool IsDigit  ( char ch ) { return ch >= '0' && ch <= '9'; }
    inline bool IsHex    ( char ch ) { return IsDigit ( ch ) || ( ch >= 'a' && ch <= 'f' ) || ( ch >= 'A' && ch <= 'F' ); }

    //
    //  Reads the control word at strRtf[nPos], just past its backslash
    //
    //  Returns:     bool
    //               Valid flag; nPos is then past the word, its number and
    //               the one space that ends it
    bool
    RtfWord ( std::string_view strRtf, size_t& nPos, std::string_view& strWord, int& nValue )
    {
        const size_t nFirst = nPos;
        while ( nPos < strRtf.size() && IsLetter ( strRtf[nPos] ) )
          ++nPos;
        strWord = strRtf.substr ( nFirst, nPos - nFirst );
        nValue  = 0;
        bool bMinus = nPos < strRtf.size() && strRtf[nPos] == '-';
        if ( bMinus )
          ++nPos;
        const size_t nDigits = nPos;
        while ( nPos < strRtf.size() && IsDigit ( strRtf[nPos] ) )
        {
          nValue = nValue * 10 + ( strRtf[nPos++] - '0' );
          if ( nValue > c_nMaxValue )
            return false;
        }
        if ( bMinus )
        {
          if ( nPos == nDigits )
            return false;
          nValue = -nValue;
        }
        if ( nPos < strRtf.size() && strRtf[nPos] == ' ' )
          ++nPos;
        return true;
    }

    //
    //  Says whether an RTF is plain formatting and nothing else
    //  NOTES: See CRichEditCtrl_Ext.h.  Anything not recognised is refused
    bool
    RtfIsSafe ( std::string_view strRtf )
    {
        constexpr std::string_view c_strStart = "{\\rtf1";
        if ( strRtf.substr ( 0, c_strStart.size() ) != c_strStart ||
             strRtf.size() == c_strStart.size() || IsDigit ( strRtf[c_strStart.size()] ) ||
             IsLetter ( strRtf[c_strStart.size()] )                                         )
          return false;
        int    nDepth = 1;
        size_t nPos   = c_strStart.size ( );
        while ( nPos < strRtf.size() && nDepth > 0 )
        {
          const char ch = strRtf[nPos++];
          if ( ch == '{' )
          {
            if ( ++nDepth > c_nMaxDepth )
              return false;
          }
          else
          if ( ch == '}' )
            --nDepth;
          else
          if ( ch != '\\' )
          {
            // NOTES: Text.  Anything above 7 bits is written as a command
            if ( ( ch < ' ' || ch > '~' ) && ch != '\r' && ch != '\n' && ch != '\t' )
              return false;
          }
          else
          {
            if ( nPos >= strRtf.size() )
              return false;
            const char chNext = strRtf[nPos];
            if ( chNext == '\'' )
            {
              if ( nPos + 2 >= strRtf.size() || !IsHex ( strRtf[nPos+1] ) || !IsHex ( strRtf[nPos+2] ) )
                return false;
              nPos += 3;
            }
            else
            if ( chNext == '*' )
            {
              // NOTES: "Skip this group if you do not know it", so it may
              //        hold anything.  Two are written and wanted
              ++nPos;
              std::string_view strWord;
              int              nValue = 0;
              if ( nPos >= strRtf.size() || strRtf[nPos++] != '\\' || !RtfWord ( strRtf, nPos, strWord, nValue ) ||
                   ( strWord != "generator" && strWord != "pn" )                                                    )
                return false;
            }
            else
            if ( IsLetter ( chNext ) )
            {
              std::string_view strWord;
              int              nValue = 0;
              if ( !RtfWord ( strRtf, nPos, strWord, nValue ) ||
                   !std::binary_search ( std::begin ( c_aAllowed ), std::end ( c_aAllowed ), strWord ) )
                return false;
              if ( ( strWord == "f"  || strWord == "deff" || strWord == "pnf" || strWord == "cf" ||
                     strWord == "cb" || strWord == "highlight"                                     ) &&
                   ( nValue < 0 || nValue > c_nMaxIndex )                                              )
                return false;
              if ( strWord == "uc" && ( nValue < 0 || nValue > 8 ) )
                return false;
            }
            else
            if ( chNext == '\\' || chNext == '{' || chNext == '}' || chNext == '~' || chNext == '-' || chNext == '_' )
              ++nPos;
            else
              return false;
          }
        }
        if ( nDepth != 0 )
          return false;
        while ( nPos < strRtf.size() && ( strRtf[nPos] == '\r' || strRtf[nPos] == '\n' ) )
          ++nPos;
        return nPos == strRtf.size ( );
    }

    //
    //  Turns the links a control wrote into their text
    //  NOTES: {\field{\*\fldinst{HYPERLINK x}}{\fldrslt{text}}} keeps the
    //         text group.  For the control's own RTF: a received one is
    //         checked, never repaired
    void
    RtfDropLinks ( std::string& strRtf )
    {
        constexpr std::string_view c_strTarget = "{\\*\\fldinst";
        for ( size_t nAt = strRtf.find ( c_strTarget ); nAt != std::string::npos; nAt = strRtf.find ( c_strTarget, nAt ) )
        {
          int    nDepth = 0;
          size_t nEnd   = nAt;
          for ( ; nEnd < strRtf.size(); nEnd++ )
          {
            if ( strRtf[nEnd] == '\\' )
              ++nEnd;                       // and whatever it escapes
            else
            if ( strRtf[nEnd] == '{' )
              ++nDepth;
            else
            if ( strRtf[nEnd] == '}' && --nDepth == 0 )
              break;
          }
          strRtf.erase ( nAt, nEnd + 1 - nAt );
        }
        for ( const std::string_view strWord : { std::string_view ( "{\\fldrslt" ), std::string_view ( "{\\field" ) } )
          for ( size_t nAt = strRtf.find ( strWord ); nAt != std::string::npos; nAt = strRtf.find ( strWord, nAt ) )
            strRtf.erase ( nAt + 1, strWord.size() - 1 );
    }

    ///////////////////////////////////////////////////////////////////
    //  Streams
    struct Out
    {
        std::string strData;
        size_t      nMax;
    };
    DWORD CALLBACK
    StreamOut ( DWORD_PTR dwCookie, LPBYTE pBuffer, LONG nCount, LONG *pnDone )
    {
        Out& o = *reinterpret_cast<Out *>( dwCookie );
        *pnDone = 0;
        if ( nCount < 0 || (size_t)nCount > o.nMax - o.strData.size() )
          return ERROR_NOT_ENOUGH_MEMORY;
        try
        {
          o.strData.append ( reinterpret_cast<const char *>( pBuffer ), (size_t)nCount );
        }
        catch ( ... )
        {
          return ERROR_NOT_ENOUGH_MEMORY;
        }
        *pnDone = nCount;
        return 0;
    }
    DWORD CALLBACK
    StreamIn ( DWORD_PTR dwCookie, LPBYTE pBuffer, LONG nCount, LONG *pnDone )
    {
        std::string_view& o = *reinterpret_cast<std::string_view *>( dwCookie );
        const size_t      n = min ( (size_t)max ( nCount, 0L ), o.size() );
        memcpy ( pBuffer, o.data(), n );
        o.remove_prefix ( n );
        *pnDone = (LONG)n;
        return 0;
    }

    bool
    ReadRtf ( HWND hCtrl, int nFormat, size_t nMax, std::string& strRtf )
    {
        Out        oOut    = { std::string ( ), nMax };
        EDITSTREAM oStream = { (DWORD_PTR)&oOut, 0, &StreamOut };
        ::SendMessage ( hCtrl, EM_STREAMOUT, (WPARAM)nFormat, (LPARAM)&oStream );
        if ( oStream.dwError )
          return false;
        while ( !oOut.strData.empty() && oOut.strData.back() == '\0' )
          oOut.strData.pop_back ( );
        strRtf.swap ( oOut.strData );
        return true;
    }
    //
    //  Replaces the control's content with a stream
    //  NOTES: The whole text is set to the control's default character format
    //         first.  Otherwise what comes in starts with the format of the
    //         text it replaces: RTF that names no font and has no \plain, and
    //         plain text, would take on that text's bold, colour or size, and
    //         the same body applied twice would not give the same state
    //         (MsgcoreUiLayouts CONFORMANCE.md F1)
    bool
    WriteStream ( HWND hCtrl, int nFormat, std::string_view strData )
    {
        CHARFORMAT2W oFormat = { };
        oFormat.cbSize       = sizeof(oFormat);
        ::SendMessage ( hCtrl, EM_GETCHARFORMAT, SCF_DEFAULT, (LPARAM)&oFormat );
        ::SendMessage ( hCtrl, EM_SETCHARFORMAT, SCF_ALL,     (LPARAM)&oFormat );
        EDITSTREAM oStream = { (DWORD_PTR)&strData, 0, &StreamIn };
        ::SendMessage ( hCtrl, EM_STREAMIN, (WPARAM)nFormat, (LPARAM)&oStream );
        return oStream.dwError == 0 && strData.empty ( );
    }

    ///////////////////////////////////////////////////////////////////
    //  The control's state

    //
    //  The text as the control counts it: one CR for a line end
    bool
    ReadText ( HWND hCtrl, CString& strText )
    {
        GETTEXTLENGTHEX oLength = { GTL_NUMCHARS | GTL_PRECISE, 1200 };
        const LRESULT   nLength = ::SendMessage ( hCtrl, EM_GETTEXTLENGTHEX, (WPARAM)&oLength, 0 );
        if ( nLength < 0 || nLength > CRichEditCtrl_MaxChars )
          return false;
        GETTEXTEX oText = { };
        oText.cb        = (DWORD)( nLength + 1 ) * sizeof(WCHAR);
        oText.flags     = GT_DEFAULT;
        oText.codepage  = 1200;
        LPWSTR lpsz     = strText.GetBuffer ( (int)nLength );
        const LRESULT nRead = ::SendMessage ( hCtrl, EM_GETTEXTEX, (WPARAM)&oText, (LPARAM)lpsz );
        strText.ReleaseBufferSetLength ( (int)min ( nRead, nLength ) );
        return nRead == nLength;
    }

    //
    //  Between a position as the control counts and one in CR LF text
    int
    ToBody ( const CString& strControl, int nPos )
    {
        int nExtra = 0;
        for ( int i = 0; i < nPos && i < strControl.GetLength(); i++ )
          if ( strControl[i] == L'\r' )
            ++nExtra;
        return min ( nPos, strControl.GetLength() ) + nExtra;
    }
    int
    ToControl ( const CString& strBody, int nPos )
    {
        int nExtra = 0;
        for ( int i = 1; i < nPos; i++ )
          if ( strBody[i] == L'\n' && strBody[i-1] == L'\r' )
            ++nExtra;
        // NOTES: Between a CR and its LF is the end of that line
        if ( nPos > 0 && nPos < strBody.GetLength() && strBody[nPos] == L'\n' && strBody[nPos-1] == L'\r' )
          --nPos;
        return nPos - nExtra;
    }

    struct Previous
    {
        std::string strRtf;
        CHARRANGE   oSel  = { };
    };
}

//
//  Serialises a CRichEditCtrl's text, selection and read-only state, and its
//  formatting when asked
//
//  Parameters:  CRichEditCtrl& oCRichEdit
//               Object to be serialised
//
//               P3PmsgItem& oItemEdit
//               Serialisation item; layout in CRichEditCtrl_Ext.h.  Its
//               entries are replaced.
//
//               BOOL bFormatting
//               Write the formatting too, where it is all of a kind that
//               can be restored
//
//  Returns:     int
//               Characters of text written, or
//               -1 for a password field or one over the limits (nothing
//               written), or when the body could not be built
MsgcoreMFC_EXT int
CRichEditCtrl_Serialise ( CRichEditCtrl& oCRichEdit, P3PmsgItem& oItemEdit, BOOL bFormatting )
{
    const HWND hCtrl = oCRichEdit.GetSafeHwnd ( );
    if ( !::IsWindow ( hCtrl ) || ( oCRichEdit.GetStyle() & ES_PASSWORD ) )
      return -1;
    try
    {
      CString strText;
      if ( !ReadText ( hCtrl, strText ) )
        return -1;
      CHARRANGE oSel = { };
      ::SendMessage ( hCtrl, EM_EXGETSEL, 0, (LPARAM)&oSel );
      const int nStart = ToBody ( strText, oSel.cpMin ), nEnd = ToBody ( strText, oSel.cpMax );
      strText.Replace ( L"\r", L"\r\n" );
      if ( strText.GetLength() > CRichEditCtrl_MaxChars )
        return -1;

      std::string strRtf;
      if ( bFormatting )
      {
        if ( !ReadRtf ( hCtrl, SF_RTFNOOBJS, CRichEditCtrl_MaxRtf, strRtf ) )
          strRtf.clear ( );
        RtfDropLinks ( strRtf );
        if ( !RtfIsSafe ( strRtf ) )
          strRtf.clear ( );
      }

      // NOTES: Only when there are some (refer CControl_ChildCount)
      if ( oItemEdit.IsDescendant() )
        oItemEdit.r_Desc().Truncate ( );
      CControl_WriteTextParts ( oItemEdit, strText );
      if ( !strRtf.empty() )
        oItemEdit.r_Desc() += P3PmsgItem ( L"Rtf", P3PmsgData ( strRtf.data(), strRtf.size(), VBLockData_BLOB32 ) );
      oItemEdit.r_Attr().DeclareItem ( L"Sel",    P3PmsgData((INT32)nStart), true );
      oItemEdit.r_Attr().DeclareItem ( L"SelEnd", P3PmsgData((INT32)nEnd),   true );
      oItemEdit.r_Attr().DeclareItem ( L"ReadOnly"
                                     , P3PmsgData((INT32)(( oCRichEdit.GetStyle() & ES_READONLY ) ? 1 : 0)), true );
      CControl_WriteLayoutVersion ( oItemEdit, CRichEditCtrl_LayoutVersion );
      return strText.GetLength ( );
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    return -1;
}

//
//  Deserialises a CRichEditCtrl's text, selection and read-only state, and
//  its formatting when allowed
//  NOTES: Rules 1 to 4 (FixMe.md): replaces, validates everything first,
//         trusts nothing in the body, and only reads it.
//
//  Parameters:  CRichEditCtrl& oCRichEdit
//               Object to be deserialised into
//
//               const P3PmsgItem& oItemEdit
//               Serialisation item, as written by CRichEditCtrl_Serialise
//
//               BOOL bFormatting
//               Show the body's formatting, if it has any and it is safe.
//               Otherwise its text alone
//
//  Returns:     int
//               Characters of text in the body applied, or
//               -1 when the body was rejected and the control left as it was
MsgcoreMFC_EXT int
CRichEditCtrl_Deserialise ( CRichEditCtrl& oCRichEdit, const P3PmsgItem& oItemEdit, BOOL bFormatting )
{
    const HWND hCtrl = oCRichEdit.GetSafeHwnd ( );
    if ( !::IsWindow ( hCtrl ) || ( oCRichEdit.GetStyle() & ES_PASSWORD ) )
      return -1;

    CString     strText;
    std::string strRtf;
    Previous    oPrevious;
    int         nStart = 0, nEnd = 0, nReadOnly = 0;
    bool        bValidated = false;
    try
    {
      bool bText = false, bPresent = false;
      if ( !CControl_CheckLayoutVersion ( oItemEdit, CRichEditCtrl_LayoutVersion )    ||
           !CControl_ReadTextParts ( oItemEdit, strText, CRichEditCtrl_MaxChars, bText ) )
        return -1;
      P3PmsgObject oObjRtf = CControl_FindChild ( oItemEdit, L"Rtf" );
      if ( !oObjRtf.IsVoid() )
      {
        // NOTES: Without Text, a reader that takes no formatting would show
        //        nothing where there is something
        if ( !bText )
          return -1;
        if ( bFormatting )
        {
          P3PmsgField       oField ( oObjRtf );
          const P3PmsgData& oData = oField.r_data ( );
          if ( oData.DataType() < VBLockData_BLOB08 || oData.DataType() > VBLockData_BLOB32var )
            return -1;
          const size_t nSize = oData.c_size ( );
          if ( nSize == 0 || nSize > (size_t)CRichEditCtrl_MaxRtf || !oData.c_vBlob() )
            return -1;
          strRtf.assign ( static_cast<const char *>( (const void *)oData.c_vBlob() ), nSize );
          if ( !RtfIsSafe ( strRtf ) )
            return -1;
        }
      }

      if ( !CControl_ReadAttrInt ( oItemEdit, L"Sel", nStart, bPresent ) )
        return -1;
      nEnd = nStart;
      if ( !CControl_ReadAttrInt ( oItemEdit, L"SelEnd",   nEnd,      bPresent ) ||
           !CControl_ReadAttrInt ( oItemEdit, L"ReadOnly", nReadOnly, bPresent )    )
        return -1;
      if ( nStart < 0 || nEnd < nStart || nEnd > strText.GetLength() || ( nReadOnly != 0 && nReadOnly != 1 ) )
        return -1;

      // To put back, objects and all, should the control refuse the new text
      if ( !ReadRtf ( hCtrl, SF_RTF, (size_t)-1, oPrevious.strRtf ) )
        return -1;
      bValidated = true;
    }
    catch_pP2Pevent_Cancel
    catch_pCException_Cancel
    catch_ALL_Cancel
    if ( !bValidated )
      return -1;

    // Apply
    // NOTES: The plain text is streamed as text, never set as window text,
    //        which other versions read as RTF when it begins like one
    ::SendMessage ( hCtrl, EM_EXGETSEL, 0, (LPARAM)&oPrevious.oSel );
    oCRichEdit.SetRedraw ( FALSE );
    const std::string_view strPlain ( reinterpret_cast<const char *>( (LPCWSTR)strText )
                                    , (size_t)strText.GetLength() * sizeof(WCHAR) );
    const bool bApplied = strRtf.empty ( ) ? WriteStream ( hCtrl, SF_TEXT | SF_UNICODE, strPlain )
                                           : WriteStream ( hCtrl, SF_RTF, strRtf );
    if ( bApplied )
    {
      CHARRANGE oSel = { ToControl ( strText, nStart ), ToControl ( strText, nEnd ) };
      ::SendMessage ( hCtrl, EM_EXSETSEL, 0, (LPARAM)&oSel );
      ::SendMessage ( hCtrl, EM_SETREADONLY, (WPARAM)nReadOnly, 0 );
      ::SendMessage ( hCtrl, EM_EMPTYUNDOBUFFER, 0, 0 );
      ::SendMessage ( hCtrl, EM_SETMODIFY, FALSE, 0 );
    }
    else
    {
      WriteStream ( hCtrl, SF_RTF, oPrevious.strRtf );
      ::SendMessage ( hCtrl, EM_EXSETSEL, 0, (LPARAM)&oPrevious.oSel );
    }
    oCRichEdit.SetRedraw ( TRUE );
    oCRichEdit.Invalidate ( );
    return bApplied ? strText.GetLength ( ) : -1;
}
