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
// SuiteMain.cpp
//
// Entry point for this repository's unit-test runner.
//
// Until this landed, MsgcoreMFC had no tests at all, in a repository whose
// sibling ships two suites and a fuzz harness. The two suites carried here are
// the ones this library can honestly run headless:
//
//   * MsgcoreMFCSuite     - the exported helpers that need no window.
//   * P2PmsgBridgeSuite   - the Msgcore serialisation bridge, end to end
//                           against a real heap, including Save/Load.
//
//   * ControlBridgeSuite  - the window-bound surface, on real controls that are
//                           children of a hidden window. Its first cases test
//                           that this works at all on the machine running it.
//
// AfxWinInit is called before any suite runs, because ControlBridgeSuite
// creates windows. The other suites do not need it and are unaffected by it.
//
// STILL NOT COVERED: anything that has to be SEEN to be checked (drawing
// through a CDC, visual layout). A hidden window gives controls their state and
// their messages, not their pixels.
//
// A suite that is compiled out must SAY SO. Every guard below has an #else that
// reports the skip, and tf_runner_finish refuses to call a run with nSkipped > 0
// a pass: a dropped suite otherwise produces output indistinguishable from a
// clean full run.

#include <afx.h>
#include <afxwin.h>
#include <commctrl.h>

#include <cstdio>

#include "TestFramework.h"

// Common controls version 6, as an MFC application's stdafx.h asks for it.
// Without it the controls under test are the version 5 ones, which have no
// progress bar states or marquee (FixMe.md phase 2, item 3). The harness
// case "common controls 6 are loaded" checks it took effect.
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' " \
                        "version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// ---------------------------------------------------------------------------
int main(int /*argc*/, char* /*argv*/[])
{
    if (!tf_runner_startup("MsgcoreMFC unit tests"))
        return 1;

    int nSkipped = 0;

    // Window machinery for ControlBridgeSuite. A failure here is reported and
    // that suite is counted as skipped, so the run cannot pass without it.
    INITCOMMONCONTROLSEX oICC = { sizeof(oICC), ICC_WIN95_CLASSES };
    bool bWindows = AfxWinInit(::GetModuleHandle(nullptr), nullptr,
                               ::GetCommandLine(), SW_HIDE)
                 && ::InitCommonControlsEx(&oICC);

    printf("\n[MsgcoreMFC]\n");
    RunMsgcoreMFCSuite();

    // The bridge suite links Msgcore as well as MsgcoreMFC. MSGCOREMFC_NO_BRIDGE
    // drops it; nothing in this tree defines that today, and the guard is kept
    // so the skip stays visible if anything ever does.
#if !defined(MSGCOREMFC_NO_BRIDGE)
    printf("\n[P2Pmsg bridge]\n");
    RunP2PmsgBridgeSuite();
#else
    printf("\n[P2Pmsg bridge]\n  SKIPPED (MSGCOREMFC_NO_BRIDGE)\n");
    ++nSkipped;
#endif

    printf("\n[Control bridge]\n");
    if (bWindows)
    {
        RunControlBridgeSuite();
        printf("\n[Settings store]\n");
        RunSettingsStoreSuite();
        printf("\n[Property grid]\n");
        RunPropertyGridSuite();
    }
    else
    {
        printf("  SKIPPED (AfxWinInit or InitCommonControlsEx failed)\n");
        ++nSkipped;
    }

    return tf_runner_finish(nSkipped);
}
