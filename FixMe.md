# FixMe: control save/restore pairs, in the order UiBinding needs them

**Goal:** give MFC control classes `CClass_Serialise` / `CClass_Deserialise` pairs, in the order
that `../TargetcoreMFC/UiBinding.md` binds controls to Targetcore hubs.

**Status:** phases 0 and 1 done (2026-12-13). Phase 2 started: items 1 to 4 (`CEdit`,
`CStatic`, `CProgressCtrl`, `CButton`) done (2026-12-13) and items 5 to 7 (`CListBox` with
`CCheckListBox`, `CTreeCtrl`, `CTabCtrl`) done (2026-12-16), and their UiBinding adapters are in.
Item 8 (`CSliderCtrl`, `CSpinButtonCtrl`, `CScrollBar`) and item 9 (`CDateTimeCtrl`,
`CMonthCalCtrl`), item 10 (`CRichEditCtrl`), item 11 (`CComboBoxEx`) and item 12 (`CHotKeyCtrl`,
`CIPAddressCtrl`, `CNetAddressCtrl`) are done (2026-12-17), pairs and adapters. **Phase 2 is
complete.** Phase 3 started: the `CHeaderCtrl`, `CStatusBarCtrl`, `CToolBarCtrl` and `CReBarCtrl`
layouts are done (2026-12-17), with an adapter for the status bar, and so is the shared bar-state
pair. **Phase 3 is complete.** Phase 4 started: the settings store
(4.0) is done (2026-12-17), and the `CMFCPropertyGridCtrl` pair (item 1) is
written (2026-12-18).
Version 4.0.1.0 (tag `v4.0.1`); 4.0.0.0 was released 2026-12-18 as tag `v4.0.0` (see Release).

## Why the order changed

The earlier version of this plan aimed to extend every MFC control class. Most of those
extensions would have added little. UiBinding gives the pairs a concrete use: a control's pair is
the **body format** of the messages that drive it.
- `Ui.Set` from a hub is applied with `_Deserialise`.
- `Ui.Changed` and `Ui.State` are built with `_Serialise`.

`P2PeerMsg` is a `P3PmsgBSTR`, so the pair writes straight into the message. The same pair still
saves state to a store, as it always did.

So the phases now follow **UiBinding's adapter order** (its plan, steps 3 and 5), not MFC's class
list. A class with no state to carry gets **no pair**. Its actions travel as `Ui.Command`, which
UiBinding handles without anything from this library.

## The rules for a pair

The house convention is unchanged: free functions `CClass_Verb ( CClass&, ... )` in
`CClass_Ext.{h,cpp}`, exported with `MsgcoreMFC_EXT`. Bodies now cross process and machine
boundaries, so every pair must also meet these rules:

1. **Replace, don't append.** `_Deserialise` makes the control show exactly what the body
   describes. Applying the same body twice gives the same result as applying it once. An empty
   list in the body means "clear the list", not "do nothing".
2. **All or nothing.** Validate the whole body first, then apply it. A body that fails validation
   leaves the control untouched and returns `FALSE`.
3. **Don't trust the body.** It may come from another machine. Check every count against the
   actual data size, check types before reading, and use `P3PmsgData::c_vBlobCopy()` for blobs
   (alignment, finding F-S5-3). A count stored inside a blob is never used without checking it
   against the blob's size.
4. **Read-only input.** `_Deserialise` takes `const P3PmsgItem&` and never declares or changes
   fields in it. It is reading a received message.
5. **Versioned layout.** `_Serialise` writes `@v` (layout version, starting at 1). `_Deserialise`
   accepts its own version and older ones, ignores fields it doesn't know, and rejects a newer
   major version. A layout change is a protocol change between peers.
6. **Return value means something.** Return `TRUE` / `FALSE` (or a count) as documented. Never a
   constant.
7. **Keep it out of the adapter.** Pairs know nothing about Targetcore, `@ui`, message IDs or
   which notifications count as a change. That belongs to UiBinding's adapters in TargetcoreMFC.
   MsgcoreMFC stays free of Targetcore.

Each pair documents its body layout in a comment block in its header, because remote peers will
build it by hand.

## Phase 0: test harness (shared with UiBinding step 1) — done 2026-12-13

- `tests/SuiteMain.cpp` calls `AfxWinInit` and `InitCommonControlsEx`.
- `tests/ControlBridgeSuite.cpp` creates real controls as children of a hidden top-level window.
  Its first five cases prove the harness works on the machine running it.
- Confirmed on a machine with an interactive desktop session: a hidden window, real `CComboBox`
  and `CListCtrl` children, and messages pumped with `PeekMessage`, all with nothing shown on
  screen. A build agent with no interactive window station has not been tried.

**Each pair gets the same five tests:**
- **Round trip:** set state → serialise → new control → deserialise → compare the state.
- **Idempotence:** deserialise the same body twice and get the same state.
- **Replace:** a control with existing content, after deserialise, shows only the body's content.
- **Rejection:** a truncated blob, a wrong type or a newer `@v` leaves the control unchanged and
  returns `FALSE`.
- **Input untouched:** the body is byte-identical before and after `_Deserialise`.

## Phase 1: fix the two existing pairs (before UiBinding step 3) — done 2026-12-13

UiBinding's first adapters are `CComboBox` and `CListCtrl`. As message bodies, the existing code
breaks the rules above.

**`CComboBox_Deserialise`** (`CComboBox_Ext.cpp:102`):
- It never clears the combo, so a second `Ui.Set` adds every entry again (rule 1).
- An empty body returns early, so "clear the list" can't be expressed (rule 1).
- It inserts item data as `0` and throws away the item data `_Serialise` wrote. The pair doesn't
  round-trip.
- `DeclareItem(L"CurSel", ...)` on the input **writes a field into the incoming message** if it
  is missing (rule 4).
- An exception part way through leaves entries half-inserted (rule 2).
- It always returns `0` (rule 6).

**`CListCtrl_DeserialiseHeader`** (`CListCtrl_Ext.cpp:328`):
- It reads the column count from `piWidths[0]` inside the blob and loops that many times without
  checking the blob's size. **A remote peer can make it read past the end of the buffer** (rule 3).
  This must be fixed before any `CListCtrl` body is accepted from a hub.
- It reads the blob through an `int*` cast, which is the unaligned read F-S5-3 describes.

**`CListCtrl` content:** there is no pair for rows today, only `CListCtrl_MakeColumns` and
`CListCtrl_InsertRow`, which add without replacing. Add `CListCtrl_Serialise` / `_Deserialise`
covering columns, rows (text and item data), selection and the header layout. The
`_SerialiseHeader` pair stays as its header-only subset.

**Exit:** both pairs pass the five tests. UiBinding step 3 can then start.

**Done 2026-12-13.** What was delivered:
- `CComboBox_Deserialise` replaces, validates everything first, rolls back if the control refuses
  an entry, keeps item data, never writes to the body, and returns the entry count or -1.
  `CComboBox_Serialise` now replaces `CurSel` when serialising into the same item again (it was
  declared without update, so the first selection stuck).
- `CListCtrl_DeserialiseHeader` checks the stored count against the blob size, copies the blob
  out with `c_vBlobCopy`, and checks every width before applying any. `CListCtrl_SerialiseHeader`
  clamps to 512 columns: it used to overrun its own stack array past that.
- New `CListCtrl_Serialise` / `_Deserialise`: columns (text, width, alignment, display order),
  rows (cells, item data), selection and focus. Layout in `CListCtrl_Ext.h`.
- All three bodies carry `@v` = 1. A body with no `@v` was written before 4.0 and reads as 1.
- `ControlBridgeSuite` runs the five tests for each of the three pairs: 16 cases, 130 checks. The
  rejection cases each prove their broken field reached the body before checking it is refused.
- Shared readers in `CControl_Body.h` (internal, not exported) for the next pairs to reuse.

**Learned, and binding on every later pair:**
- Msgcore's typed readers are exact: `c_uint()` throws on an `INT32` cell, `c_int()` on a
  `UINT16`. Read integers through `CControl_ReadInt` / `CControl_ReadItemData`, which check the type
  and then use `ReadAnyInt`. A peer may write any integer width.
- Calling `r_Desc()` on an item that has no children creates an empty `Desc` beside it, and
  Msgcore's debug `AssertValid` then fails (`P3PmsgObject::AssertCommon`) when the item is
  destroyed. Check `IsDescendant()` first (`CControl_ChildCount`), and `IsAttributed()` before
  `r_Attr()`. Otherwise reading a body changes it, which breaks rule 4.
- Copying a `P3PmsgItem` copies the whole subtree. To read nested items in place, bind
  `const P3PmsgItem&` to `P3PmsgCurs::r_item()` or construct from a `P3PmsgObject`.
- (Item 7) Msgcore refuses an item **name** of more than 63 characters. Every pair that writes an
  entry's text as a name must use `CControl_TextItem` and `CControl_ReadText` (`CControl_Body.h`):
  a longer text goes in full in attribute `text`, and the name is its beginning. Until 2026-12-16
  one such entry made the save of the whole control fail, and `CComboBox_Serialise` throw.
- (Item 2) Msgcore cannot build a wide-string item longer than 32,767 characters: the
  constructor throws a `P2Pevent`. Since item 10, a longer text is several `Text` items in order
  (`CControl_WriteTextParts`, `CControl_ReadTextParts`), for `CEdit` and `CRichEditCtrl`. Until
  then `CEdit_Serialise` threw.
- (Item 10) Windows takes minutes to lay out a million characters of one line in a plain edit
  control. A program that raises an edit's `SetLimitText` and binds it to receive accepts that.

## Phase 2: the next adapters (UiBinding step 5)

Ordered by what a hub most often needs to show or read. Hub-driven *display* controls come early,
because driving them is the clearest use of the binding.

| # | Class | Body | Notes |
|---|---|---|---|
| 1 | `CEdit` | Text, selection, read-only | **Done 2026-12-13.** Layout in `CEdit_Ext.h`: `@v`, `@Sel`, `@SelEnd`, `@ReadOnly`, child `Text`. Text over the control's own limit (or 1 MiB) is rejected. `CEdit_Serialise` refuses an `ES_PASSWORD` control (-1), so a password never goes into a body. Five tests plus the password case in `ControlBridgeSuite`. New shared readers `CControl_ReadWstr` and `CControl_FindChild` in `CControl_Body.h` |
| 2 | `CStatic` | Text, plus an optional icon or bitmap reference | **Done 2026-12-13.** Layout in `CStatic_Ext.h`: `@v`, `@Image` (0 none, 1 icon, 2 bitmap), `@ImageId`, child `Text`. Images travel only as an integer resource ID (1..65535), looked up in a module the caller passes (`AfxGetResourceHandle()` by default; NULL for the system's `OIC_`/`OBM_` images) and loaded `LR_SHARED`. An absent `@Image` leaves the image as it is: the one field a body may omit without clearing it, because the image is optional and a text-only update must not wipe a program's own image. `_Serialise` writes the ID only for an image `_Deserialise` set (kept as a window property) that is still shown. An image control (`SS_ICON`/`SS_BITMAP`) has no `Text`, and a body with text for one is rejected. Text over 8,192 characters is rejected. `CPictureBox` moved to `CStatic_Ext` with all 13 exported names unchanged in all four builds (checked with `dumpbin /exports`); `CBitmap_Ext.h` still declares it. Five tests in `ControlBridgeSuite`. |
| 3 | `CProgressCtrl` | Range, position, state (normal / error / paused), marquee | **Done 2026-12-13.** Layout in `CProgressCtrl_Ext.h`: `@v`, `@Lower`, `@Upper`, `@Pos`, `@State` (the `PBST_` values), `@Marquee`. Every field has a default, so an empty body is a normal bar at 0 of 0..100. Upper must be above Lower and Pos inside the range. Both functions return `BOOL`, not a position, because a position can be negative. State and marquee need common controls 6: on an older bar `_Serialise` writes State 1 and `_Deserialise` rejects error, paused or marquee rather than show a normal bar instead (tested in TargetcoreMFC's mirror suite, whose runner has no v6 manifest). Marquee is the `PBS_MARQUEE` style; Windows cannot report whether one is moving. Five tests in `ControlBridgeSuite`; its runner now asks for common controls 6, and a harness case checks it. |
| 4 | `CButton` | Check state, including indeterminate | **Done 2026-12-13.** Layouts in `CButton_Ext.h`. One button: `@v`, `@Check` (the `BST_` values; indeterminate only on a three-state box). Push, split, command-link, group-box and owner-drawn buttons are refused (-1): no state, they belong to `Ui.Command`. Radio group: `CButton_SerialiseRadioGroup` / `_DeserialiseRadioGroup` take the parent and the first and last ID (every ID between must be a radio button child, at most 256), body `@v`, `@Count`, `@Sel` (-1 for none). A `Count` that differs from the receiver's group is rejected: the two sides do not have the same group. Ten tests in `ControlBridgeSuite`, five per pair. |
| 5 | `CListBox`, `CCheckListBox` | Items, item data, selection (single or multi), checks, disabled entries | **Done 2026-12-16.** Layout in `CListBox_Ext.h`: one item per entry as `CComboBox` writes it, with `@sel`, `@chk`, `@dis`; on the body `@v`, `@CurSel`, `@Caret`. Selected is the entry `CurSel` names plus every entry with `sel`, so a `CComboBox` body is also a valid list box body. **One pair for both classes:** it finds out at run time whether the box is a `CCheckListBox`, so checks cannot be lost by calling the wrong pair. It must be given the program's own object, because MFC keeps the checks behind it. Rejected because the control could not show it: two selected entries in a single-selection box, any in an `LBS_NOSEL` one, a check or disabled entry in a plain box, indeterminate in a two-state check list. An owner-drawn box without `LBS_HASSTRINGS` is refused both ways (-1). The body's order is kept even in an `LBS_SORT` box. Eight cases in `ControlBridgeSuite`. `CDragListBox` needs nothing more. |
| 6 | `CTreeCtrl` | Structure, item data, expanded state, selection | **Done 2026-12-16.** Layout in `CTreeCtrl_Ext.h`: one item per tree item, children nested in its own Desc, with `@exp`, `@sel`, `@chk` and `@more`. Limits: 64 levels and 65,535 items, checked before the control is touched and refused when writing too. `@more` keeps the button of an item whose children are not loaded yet, so a tree filled on demand still works after a restore. Branches are opened without `TVN_ITEMEXPANDING`, so such a program does not add its children twice. The branches above the selected item are always opened, because a tree control cannot select an item it does not show. Not carried: images, bold and cut states, scroll position. **Not for a tree whose item data is memory freed in `TVN_DELETEITEM`.** Eight cases in `ControlBridgeSuite`; the full 65,535 items take about 3 s to write and 0.7 s to apply in a Debug build. |
| 7 | `CTabCtrl` | Tabs, item data, current tab | **Done 2026-12-16** (the pair). Layout in `CTabCtrl_Ext.h`: one item per tab, `@v` and `@CurSel` on the body; at most 1,024 tabs. Windows sends no notification when a program changes the tab, so the caller shows the page itself. A body with the tabs the control already has only moves the current tab, which keeps their images. Not for a control that called `SetItemExtra`. Five cases in `ControlBridgeSuite`. |
| 8 | `CSliderCtrl`, `CSpinButtonCtrl`, `CScrollBar` | Range, position, page, line or base | **Done 2026-12-17.** One layout for the three, in `CRangeCtrl_Ext.h`, so a body from one is read by another. A range may run downwards for a spin button only. Base 16 is refused with a range that crosses zero, because Windows itself moves the position to one end there. Tick marks, slider selection and spin acceleration are not carried. Five cases in `ControlBridgeSuite`. |
| 9 | `CDateTimeCtrl`, `CMonthCalCtrl` | Date, time, days selected, limits | **Done 2026-12-17.** One layout for the two, in `CDateCtrl_Ext.h`. Dates are `YYYYMMDD` integers as `COleTime_YYYYMMDD` writes them, times `HHMMSS`, with no time zone, so every reader shows the same day; a UTC time could show another. Limits are part of the state: a body without them takes them away. **The format is not carried:** Windows can set a picker's format but not report it. Four cases in `ControlBridgeSuite`. |
| 10 | `CRichEditCtrl` | RTF or plain text through `EM_STREAMOUT` / `EM_STREAMIN` | **Done 2026-12-17.** `CRichEditCtrl_Ext.h`: the `CEdit` layout plus an optional `Rtf`, so each reads the other's bodies. **Plain text unless the caller asks for formatting, on both sides.** A received RTF is checked against a list of allowed control words before the control sees it: no objects, pictures, links, hidden text, tables or binary data, and limits on size, nesting and font and colour numbers. One with anything else is rejected whole. At most 1,048,576 characters and 4 MiB of RTF. Six cases in `ControlBridgeSuite`, 33 hostile or broken inputs among them. |
| 11 | `CComboBoxEx` | Items with images and indents, selection | **Done 2026-12-17.** In `CComboBox_Ext.h`: `CComboBox`'s layout with `@img`, `@simg`, `@ovl` and `@ind` on each entry, so each reads the other's bodies. Only image indexes travel, and one past the end of the control's image list is rejected. Not for item data freed in `CBEN_DELETEITEM`. |
| 12 | `CHotKeyCtrl`, `CIPAddressCtrl`, `CNetAddressCtrl` | Key and modifiers; address | **Done 2026-12-17.** `CHotKeyCtrl_Ext.h` (`@Key`, `@Mods`) and `CIPAddressCtrl_Ext.h` (`@Address` as text). Blank is not 0.0.0.0, and a half typed address is not saved. Windows refuses an address outside `SetFieldRange` only after setting some of its fields, so the old ones are put back. `CNetAddressCtrl` is a `CEdit` and the `CEdit` pair serves it. |

**No pair, `Ui.Command` only:** push `CButton`, `CBitmapButton`, `CSplitButton`, `CLinkCtrl`
(clicks), `CAnimateCtrl`, `CToolTipCtrl`, `CPagerCtrl`. Add helpers only where a real gap shows
up. Don't add stubs.

## Phase 3: bars and layout

These are mainly **saved layout**, the original purpose of this library. They are rarely driven
by a hub, so they come after the adapters.

| Class | Body |
|---|---|
| `CHeaderCtrl` | **Done 2026-12-17.** Order, widths, sort arrows, in `CHeaderCtrl_Ext.h`. `CListCtrl_SerialiseHeader` delegates to it, so a saved list layout now keeps order and arrows too. The layout is the old blob of widths plus optional `@Order` and `@Sort`, still `@v` 1: layouts saved before load as they did, and an older reader ignores the new fields. A header with another number of columns takes the widths only. The three `CHeaderCtrl_*` helpers moved here, exported names unchanged, still declared through `CListCtrl_Ext.h`. `CHeaderCtrl_GetItemText` was declared without its column, a form that was never defined, so nobody could link it: corrected. |
| `CStatusBarCtrl` | **Done 2026-12-17.** One item per part in `CStatusBarCtrl_Ext.h`: text, right edge, `@style`. At most 255 parts, because Windows uses part 255 for the simple text. A bar in simple mode answers every part with that text, so the pair leaves simple mode while it works. An owner-drawn part is refused both ways. Not for a `CStatusBar`, whose panes MFC keeps itself. UiBinding adapter: `UiAdapter_StatusBar`. |
| `CToolBarCtrl` | **Done 2026-12-17.** One item per button in `CToolBarCtrl_Ext.h`: command ID, `@state`, `@sep` for a separator's width. Replaces `TB_SAVERESTORE`, which writes to the registry. Buttons are moved, never created or deleted, so pictures, texts and data stay. A body naming a button the toolbar does not have is rejected; a button the body does not name is hidden, so a later body can bring it back. |
| `CReBarCtrl` | **Done 2026-12-17.** One item per band in `CReBarCtrl_Ext.h`: ID, `@cx`, `@state` (line break, hidden). `@cx` is the width asked for, which the control keeps whatever it shows, so a layout suits a rebar of any width. `CReBar::AddBar` gives every band the ID 0, so a band without an ID goes by its child window's control ID; a rebar with two alike is refused both ways. As with the toolbar, an unknown band is rejected and one the body does not name is hidden. |
| `CToolBar`, `CStatusBar`, `CReBar`, `CDialogBar` | **Done 2026-12-17.** One pair for the whole frame, `CFrameWnd_SerialiseBarState` / `_DeserialiseBarState` in `CFrameWnd_Ext.h`, instead of the registry keys `SaveBarState` / `LoadBarState` use. A bar's place is only its place among the others, so there is no pair per bar. `CToolBar` here includes `CDlgToolBar` in a frame; in a dialog a bar cannot dock, so there is nothing to keep. MFC gathers and applies the state (`GetDockState`, `SetDockState`), but checks nothing: the pair checks the body against the frame first. Every bar needs its own control ID. A bar the body does not name is left alone, as `LoadBarState` does, so that a bar new in a program is seen although the saved state is older. The inside of a bar is for the `CToolBarCtrl`, `CStatusBarCtrl` and `CReBarCtrl` pairs. `CDialogBar` is not in the suite, because it needs a dialog resource. |

## Phase 4 (extra step): MFC Feature Pack controls

Start after phases 1–3. The rules, tests and checklist are the same.

**4.0: move the Feature Pack's own saved state to the store. Done 2026-12-17.** `CWinAppEx` saves
layout through `CSettingsStore` to the registry, and `CSettingsStoreSP::SetRuntimeClass` lets a
program replace that class. `CP2PmsgSettingsStore.h` has the replacement, a function that installs
it, and a `_Serialise` / `_Deserialise` pair for the settings as a whole.
- MFC makes a store object for each use, so the settings are kept in the library, not in the object
  or in a live `P3PmsgItem`. The pair moves them, so a received body is checked whole first.
- Every `CSettingsStore` virtual is overridden, or ends in one that is (`int`, `CRect` and
  `CObject` go through the `DWORD` and the binary one). MFC 14.52 reads and writes its state nowhere
  else, except: `CDockState` (plain `CControlBar`s, for which there is the bar-state pair) and the
  recent file list, through `CWinApp`'s profile functions, and the restart manager.
- The swap affects the whole process and needs `CWinAppEx`, so the program installs it, never the
  DLL.
- The binary values are MFC's own archives, which only MFC can read. A body is therefore for the
  program's own storage, not for a peer that is not trusted.
- Settings already in the registry are not taken over.
- This is about saving state, not messaging, and doesn't depend on UiBinding.

**Adapters**, in UiBinding order:

| # | Class | Body | Notes |
|---|---|---|---|
| 1 | `CMFCPropertyGridCtrl` | Property values by name, expanded groups | **Written 2026-12-18**, `CMFCPropertyGrid_Ext.h` (not `..._Ctrl_Ext.h`, the name of a TargetcoreMFC header). Rows are found by label path, a duplicate label by order, as decided with the owner. Values use Msgcore's `P2PmsgData_var` mapping, so a cell has the form of the store item a `P2PropertiesWnd` row was made from. A row of a class the pair does not know (TargetcoreMFC's pen, brush, bnum, enum, URL, CSV and font crx rows) goes to an optional handler; TargetcoreMFC supplies it (`CMFCPropertyGridCtrl_RowHandler`, 2026-12-18) and its `PropertyGrid` adapter uses it. Without one the save fails and the body is rejected. The handler's optional `pfnChanged` names the rows a body changed, so the adapter can announce them as user edits. |
| 2 | `CMFCMaskedEdit`, `CMFCEditBrowseCtrl` | Value without the mask; path and mode | |
| 3 | `CMFCButton`, `CMFCColorButton`, `CMFCMenuButton` | Check state; colour and custom colours; last menu item | |
| 4 | `CMFCFontComboBox` | Face as a `LOGFONTcrx` field through `CFont_Ext` | |
| 5 | `CMFCListCtrl` / `CMFCHeaderCtrl`, `CVSListBox` | Reuse the `CListCtrl`, `CHeaderCtrl` and `CListBox` pairs, plus multi-column sort | |
| 6 | `CMFCTabCtrl`, `CMFCColorPickerCtrl`, `CMFCColorBar` | Active tab and order; colour | |
| 7 | `CMFCShellListCtrl` / `CMFCShellTreeCtrl` | Folder and view mode | A hub setting a shell folder is a file-system action. Receive-only by default, and the binding's security note applies. |

**Command-only:** `CMFCLinkCtrl`. **Covered by an earlier pair:** `CMFCSpinButtonCtrl`.
**Bars and panes** (`CMFCToolBar`, `CMFCMenuBar`, `CMFCStatusBar`, `CMFCRibbonBar`,
`CMFCOutlookBar`, `CMFCCaptionBar`, `CMFCTasksPane`, `CMFCToolBox`, `CDockablePane`): 4.0 covers
their layout. Add pairs only for hub-driven content, such as status pane text or caption bar
message and icon.

## Checklist for each pair

- [ ] Add `CClass_Ext.h` / `.cpp` (or extend the existing file), with the body layout documented
      in the header
- [ ] Meet rules 1–7. The five tests pass in `ControlBridgeSuite.cpp`.
- [ ] Add `ClCompile` / `ClInclude` entries to `MsgcoreMFC(2026).vcxproj` and to `.filters`
- [ ] Update the `Readme.md` file table and the section 1 bridge list
- [ ] Tell TargetcoreMFC the pair is ready, so it can add the adapter (`UiBinding.md`, step 5)
- [ ] Build `Debug|x64` and `Release|x64` with Visual Studio 2026 (v18.x) only, then run
      `tests\build_run_suite.bat`

## Release

**Decided 2026-12-13: 4.0.0.0. Released 2026-12-18 (tag `v4.0.0`, tested against Msgcore 4.2.0).** `CComboBox_Deserialise` and `CListCtrl_DeserialiseHeader` take a
`const P3PmsgItem&` (rule 4), which changes both exported names, and `CComboBox_Deserialise` now
replaces instead of appending.
- Every consumer must be rebuilt against 4.0.0.0.
- In the MSCS tree only `_OldExamples/AKAssms` calls either function. It restores into empty combos
  during dialog setup, so its behaviour is unchanged.
- Later phases add exports only, so each ships as a minor bump (4.1, 4.2, …), **counted from the
  4.0.0.0 release**. Until 4.0.0.0 is tagged, new pairs go into it rather than bumping a version no
  release has carried (decided 2026-12-13: the `CEdit` pair is in 4.0.0.0).
- **Decided 2026-12-18: lengths are 1/96 inch** (MsgcoreUiLayouts R10). The `CHeaderCtrl`,
  `CListCtrl`, `CStatusBarCtrl`, `CToolBarCtrl`, `CReBarCtrl` and bar state pairs convert with the
  control's own DPI (`CWnd_LayoutDpi`), so a body saved at 150 % reads the same at 100 %. It goes
  into 4.0.0.0 so that no released body is in device pixels. `CWnd_SetLayoutDpiOverride` lets the
  suite show the conversion on a 96-DPI machine.
- Moving `CHeaderCtrl` and `CPictureBox` must not change exported names. If it has to, that
  release is a major version.
