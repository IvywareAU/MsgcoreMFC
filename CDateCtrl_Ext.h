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
//  CDateTimeCtrl and CMonthCalCtrl extension prototypes and definitions
//

#pragma   once
#include "MsgcoreMFC.h"
#include "Msgexception.h"
#include <afxdtctl.h>

//
//  Serialisation of the date and time picker and the month calendar
//  NOTES: One body layout for the two.  The item's own name and data are the
//         caller's.  Dates are written as COleTime_YYYYMMDD writes them and
//         times as HHMMSS, both INT32: what the control shows, with no time
//         zone, so every reader shows the same day.
//           Attr  v         = layout version (INT32),
//                             CDateCtrl_LayoutVersion; absent reads as 1,
//                             newer is rejected
//                 Date      = the date (YYYYMMDD).  Absent reads as no date,
//                             which only a picker with DTS_SHOWNONE can show
//                 Time      = the time (HHMMSS), picker only; absent reads
//                             as 0, midnight
//                 Until     = the last day selected (YYYYMMDD), calendar
//                             only; absent reads as Date
//                 Least     = the earliest date allowed (YYYYMMDD), and
//                 LeastTime   the time on it (HHMMSS), picker only
//                 Most      = the latest date allowed (YYYYMMDD), and
//                 MostTime    the time on it (HHMMSS), picker only.  Absent
//                             limits read as none, their times as 0
//       : A body describes the whole state (rule 1), limits included: one
//         without Least and Most takes them away.
//       : Rejected, because the control could not show it: a date that does
//         not exist or is outside 1752-09-14 to 9999-12-31 (the controls'
//         own limits), one outside Least and Most, no date for a picker
//         without DTS_SHOWNONE or for a calendar, and more than one day for
//         a calendar without MCS_MULTISELECT, or more than its
//         GetMaxSelCount allows.
//       : Not carried: milliseconds, and a picker's format string, which
//         Windows has no way to ask for.  A picker set to show only a date
//         still has a time, and it is carried.
//       : Each _Deserialise validates the whole body before touching the
//         control and never writes to the body.  All return TRUE, or FALSE
//         for a body rejected (the control unchanged) or a control that is
//         not a window.
constexpr int CDateCtrl_LayoutVersion = 1;
MsgcoreMFC_EXT BOOL
CDateTimeCtrl_Serialise   ( CDateTimeCtrl& oCDateTime, P3PmsgItem& oItemDate );
MsgcoreMFC_EXT BOOL
CDateTimeCtrl_Deserialise ( CDateTimeCtrl& oCDateTime, const P3PmsgItem& oItemDate );
MsgcoreMFC_EXT BOOL
CMonthCalCtrl_Serialise   ( CMonthCalCtrl& oCMonthCal, P3PmsgItem& oItemDate );
MsgcoreMFC_EXT BOOL
CMonthCalCtrl_Deserialise ( CMonthCalCtrl& oCMonthCal, const P3PmsgItem& oItemDate );
