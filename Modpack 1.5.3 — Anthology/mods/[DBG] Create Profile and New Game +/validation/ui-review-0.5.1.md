# UI correction 0.5.1

The user reported the guarded ACP error banner when opening Profile and requested native main-menu entries instead of the floating buttons shipped in 0.5.0.

The installed log shows `acp_ui.script:72: attempt to call method 'SetText' (a nil value)`. Engine exports confirm that CUI3tButton inherits CUIStatic, with caption methods on CUILines through TextControl. Correcting the test widget contract first reproduced the opening failure; the production call now uses TextControl():SetText.

`modxml_zzzz_acp_menu.script` inserts named entries in the five existing single-player menu groups after Anthology's theme callback. `acp_ui.menu_init` registers callbacks for those native names and creates no root-level buttons. Existing menu font, colours and native navigation remain owned by CUIMMShniaga. The group moves upward only when the extended list would cross the screen footer. Narrow text regions expand around their existing centre for the longer Continue caption.

NG+ controls are XML children of main_dialog/options and runtime children of UINewGame.templ_options. Existing option coordinates and template height are extended by 74 units, preserving the native scroll viewport. The old floating menu and new-game XML nodes were removed.

Reference snapshots: dxml_core.script and slaxml.script came from projects/anthology-runtime-seasons-integration/engine-src/gamedata/scripts; MCM XML came from ai_workspace/Anomaly-Mod-Configuration-Menu-main/gamedata/configs/ui. They are test references only and are not shipped in gamedata. Hashes and results are in menu-xml-0.5.1.json and summary.json.

Offline checks passed; actual XRay rendering and an end-to-end imported playthrough remain untested. Character and cargo formats/storage are unchanged.

The real Anthology menu-theme callback was also executed for all four themes at 16:9 and 21:9 before applying ACP. The ACP script sorts after modxml_zz_anth_menu_theme. Source snapshots came from the local Sota UI reference/extraction; these checks cover XML layout, not the theme's custom runtime gear animation.
