# Unified profile UI and blocked actions

The user's fresh log confirms 0.5.1 reaches `UI opened`, with no opening exception. The user clarified that selecting profiles and Back work while action buttons do not.

Root cause: 0.5.1's UpdateControls hid buttons belonging to other tabs, then independently enabled them when the selected profile contained character/cargo data. Several hidden buttons occupied exactly the same rectangles as visible actions. `CUIWindow::OnMouseAction` walks children in reverse draw order and checks IsEnabled, without an IsShown filter. `CUIWindow::Update` skips hidden children, so the invisible button catches the press without acquiring hover state to complete the release. This explains silent clicks.

Relevant engine references are src/xrGame/ui/UIWindow.cpp (OnMouseAction, Update), UIWindow.h (Show also calls Enable), UIButton.cpp (press/release and hover), and UIScriptWnd.cpp (Register sets message target). UI tests use these semantics and XML rectangles instead of calling handlers directly. The archived 0.5.1 source and XML are regression fixtures: both saves and Continue are blocked, while Back works.

0.6.0 removes internal tabs and overlapping controls. The main menu has one Profile entry. The unified screen contains the profile list/details, export name and buttons, flash marker, two cargo toggles, Continue, NG+, directory, Refresh and Back. Disabled actions remain visible with context explanations. The ordinary new-game equipment selector opens the same screen; full continuation is disabled in that context.

The 47 UI checks cover mouse-dispatched actions, empty/unavailable storage, errors, missing actor, busy import, inventory/stashes/both/none, native new-game selection/clearing/return, and Escape. They pass in PUC Lua and the isolated engine-library LuaJIT host. These are modeled native widgets; no native rendering or end-to-end world import was performed. The layout preview is schematic, rendered from current XML/localization with approximate font metrics. Geometry validation checks non-overlap and bounds.

Character/cargo storage format and existing exported data remain unchanged.
