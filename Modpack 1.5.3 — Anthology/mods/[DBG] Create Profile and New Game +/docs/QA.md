# Validation and game acceptance

0.7.5 acceptance (native game run still required):
- Latest profile dated 2026-11-14 includes five placeable_storage02, one placeable_blue_box, four workshop_stash inventories, and the shared anomalous inventory. The import report lists ten missing stashes. New HF exports attach owner descriptors and rotation; the actual HF creation/initialization and GetStash lookup are exercised in tests, including registry serialization/reload. Repeat in game with a cupboard and workbench on different maps, with flash drives and distinctive items. Save Cargo, restore, visit both maps, then save/reload and open both inventories. The blue marker must be on the visible workbench, not its hidden box. Anomalous markers must remain native.
- Legacy cupboard exports recover location/content but have no rotation. Legacy workbench boxes lack a recoverable owner descriptor and are explicitly skipped; re-export from the original save. Do not invent a furniture type from below-map coordinates. Changed item/placed-section relationships, missing models, missing addon and removed maps are guarded.
- Latest ISG profile has hb_escorted_strelok and hb_strelok_leaving and active lttz_hb_task_4_1_crossfire with title ending _7_name. Test the unchanged destination task definition and future completion callbacks; never recreate the departed Strelok or replay clear_smart_terrain. Earlier escort stages still require companion support and remain guarded.
- st_press_any_key translates to ЗОНА ЖДЕТ in the game's ui_st_screen.xml. The native game_loaded sequencer grabs input and pauses. ACP now suppresses keypress_on_start before profile startup and during resumed imports, retains the preference across intermediate maps, and restores it at final cleanup/error or clean menu. Import starts only after on_loading_screen_key_prompt/dismissed where available, because precache=0 can precede completion of engine warm-up. Test cold-menu continuation, continuation from loaded save, NG+, an interrupted import, ordinary save loading afterward, and returning to menu. Confirm no lingering prompt, input lock, or pause. Native rendering has not been exercised by these unit tests.
- Preserve installed AOE ID32 changes (object enumeration, widened saved references and get_children server-object arguments) while updating the renamed enabled MO2 folder. Check hashes of saves/profiles before and after installation.

0.7.4 acceptance (native game run still required):
- Latest captured log reports BusyHands from `acp_character.restore_task` at `give_task`, followed by `jup_b220_trapper_task_1 already inprocess`. Task reuse now checks active and archived entries and never re-adopts an existing native task. Tests use the actual CGeneralTask with stricter native-task stand-ins. The exact user's engine event has not been reproduced in a running game; verify it by a fresh Continue from Profile, then save/reload and inspect the journal/log.
- Native Anomalous Stash script is exercised unchanged for its save/load registry and UI redirection between Zaton and Jupiter. Tests cover one shared inventory, multiple entrances, preserved native labels, no blue override, legacy recovery, absent addon/models/maps/XML and repeat import. In-game: put a flash into the shared stash, export cargo, start a new full import and NG+; open two entrances on different maps and confirm both contain the same inventory. Save/reload. Picking up an entrance should still use native rules.
- The observed legacy export has 133 items in `hidden_anom_stash` but no entrance descriptors. It should recover through one native entrance by the actor when no destination entrance exists, with `legacy_shared_stash_entrance` and a partial-import message. Re-export from the original world to restore every original entrance instead.
- Ordinary backpack and stationary profile stashes must show the new blue icon and profile name on PDA/minimap after import and save/load. Anomalous entrances must retain native appearance and labels through put/take/export/refresh. DDS channel checks and real DXML tests verify the supplied blue asset references; native rendering remains untested.
- The import dialog starts only after native destination routing, has one opaque texture and monotonic progress, and runs one batch per native frame even if the holder updates it twice. Network drain waits do not freeze/unfreeze every frame. Confirm visually that the atlas/multiple images and screen flicker are gone. Native map loading stages still precede the import dialog; this addon does not combine engine level-load stages into one engine screen.

0.7.3 acceptance (native game run still required):
- Reproduced the missing `acp_profile_stash` definition with the actual Anthology map XML and engine DXML parser: `getRoot()` returns `map_spots`, while `findElement` only searches its descendants. The earlier baseline XML fixture returned the document wrapper and concealed this bug. The new regression failed against 0.7.2 before the fix.
- Real DXML discovery now registers separate map and menu modules. Both Anomaly and Anthology map files, bare roots, XML declarations and wide-screen names are covered. Existing declarations remain intact, repeated application is idempotent, and a missing style is repaired independently.
- Restart, load the save before the crash, put the flash drive into a placed backpack and inspect the blue icon and profile label on the PDA. Repeat with a stationary stash. Save/reload and verify the icon returns; take one of two drives, then the last drive. Only the last removal should clear the profile binding. These native UI/world actions have not been executed by the automated tests.
- Save Cargo after placing a drive. Restore with stashes-only and with both cargo scopes, then save/reload. The player backpack and its contents should return once, with the selected profile's label. Existing exports remain readable; exporting cargo again is required to include a newly marked stash.
- Controlled missing-definition tests verify that neither a missing custom type nor an incomplete style reaches native map creation. The vanilla fallback keeps the profile label; if XML validation or all supported types are unavailable, preserve metadata and any existing icon. Custom icons are transient and recreated from serialized stash metadata on first update, avoiding a custom-type dependency in new native map saves.

0.7.2 acceptance (native game run still required):
- Use the freshly exported 0.7.1 profile; it already contains 420 EUR, 320 USD and nine skills. Start a fresh Continue from Profile, rather than loading the failed transition autosave. Confirm `fake_start` goes directly to Zaton, without Topi or another random faction/story start. Finish import and save/reload.
- Native baseline and Anthology location-initialization/first-update code are exercised with a forced random Topi choice. Full imports suppress its routing in all cargo scopes; ordinary startup and cargo-only NG+ preserve it.
- Remove a destination map in a controlled test: before item creation, the worker must select the current rookie-village coordinates and resolve current graph IDs. A save/load during that fallback must not reissue the transition. If both destination and fallback are unavailable, report failure before spawning anything in `fake_start`.
- The observed fatal is a native cross-table assertion while loading Topi. Its actual table version/offset were not logged; malformed data and other native causes were not distinguished. This release removes the unintended route from full profile restoration, and does not patch engine assertions or `all.spawn`.

0.7.1 acceptance (native game run still required):
- Select the legacy export in the cold main menu: EUR/USD, skills and other absent components must say "not saved" and the restore hint must request a new export from the original save. Zero in a newly exported wallet is a recorded balance, not missing data.
- Restart after updating, load the original quicksave_3 and export both components under a new name. Before Continue, the profile screen must show 26692 rubles, 420 EUR, 320 USD, 9 skills, class merc and 2040 achievement points.
- Continue and save/reload the result. Compare all 9 skills, purchased traits, talent branches/points, achievement stages and currency balances. In the source, strength and endurance are level 15, scavenging 13 and bartering 30. Inspect restored_rubles/restored_currency_wallet/restored_skills/restored_talents/restored_achievements in the report.
- A failing character adapter must stop the export before writing and preserve previous profiles. A legacy full import must produce missing_profile_data and a partial-completion message; cargo-only NG+ must not expect wallet or character skills.
- Confirm favorite ammo sections containing dots survive. Source-based regressions compare 78 favorites, all skill/trait/talent progress and 115 achievement stages. Actual Haruka on_game_load is run with installed skill INI values to verify derived carry-weight coefficients. Native scene rendering, world callbacks and trait effect functors still require game acceptance.
- Check talent item weights immediately after import, before reloading: Prudent must reduce medical-item weight. Reapplying the imported state must not stack reductions. A source with nonempty Merc head-hunter faction history must retain its damage progression; the diagnostic source has an empty history, so an additional nonempty case is covered separately.

0.7.0 acceptance (native game run still required):
- Re-export **both components under a new name from the original quicksave_3**. Legacy exports lack the new wallet, addon progress, WTF targets and player-stash metadata. Keep original saves and exports.
- Continue from the cold main menu. Remain behind the loading screen while restoration runs; no control or visible item-by-item spawn. Verify equipment slots/conditions, saved Zaton position and no starter kit. Confirm controls, sound and pause return normally. Repeat save/load during a transfer and after completion.
- Find the six living members of the final Skabinsky squad, including Juk; confirm `ah_skabinsky_quest1` points to Skabinsky and the dialogue works. Verify Path in the Mist independently.
- Compare the source's 10 WTF tasks after a new export. Test the four Ghentuong families, target squads, parcels, ARA member IDs and the ready-to-turn-in transaction. Save/reload and hand in normally, with rewards exactly once. Old exports continue to report those tasks as unsupported.
- Verify **420 EUR / 320 USD**, source rubles, Haruka levels, purchased traits, class `merc`, talent branch points and Extra Achievements (2040 current / 39540 total). Verify a credited banknote awaiting deletion is not transferred a second time. No wallet/character progress in cargo-only NG+.
- Put the profile flash in both a stationary stash and a player-placed backpack. Export cargo. Check blue markers with profile name, backpack recreation at saved coordinates, contents, and survival after reload/re-export. Remove the last flash and check the profile marker clears. Removing map/item/backpack resources must skip with a report.
- Test missing optional addons and changed skill/talent/WTF definitions. Inspect `acp_import_report.txt`; missing data must never be presented as fully restored. Review `ADDON_COMPATIBILITY.md` for every active addon.
- Automated checks execute actual WTF class/controller and wallet scripts, native addon persistence functions/catalogs, plus modeled engine objects. This does not validate native spawning, UI rendering or complete gameplay. Twenty-four generic dynamic tasks in the comparison remain outside the implemented task adapters.

0.6.3 acceptance:
- Continue again from the existing export, with inventory cargo. After import finishes, the Path in the Mist `bar_cooperation` task must say to talk to Barkeep; confirm the corresponding dialogue at Barkeep.
- With the Talking Stone (`af_ah_f1`) already collected, `ah_skabinsky_quest1` must appear and point to Skabinsky. Check hand-in/refusal normally, without new copies of the artifact, a new Markov corpse, or an early reward.
- Make a separate named save after the completion message. Reload it and check both tasks and inventory. An autosave made during the initial map transfer is not evidence of final imported state.
- Unit coverage uses the actual task class and source quest definitions, including save/load; the condition selector and native engine objects are stand-ins. All 1057 flags of the diagnostic export were also passed through the fixed restore function: 1053 retained, 4 transient flags skipped, including recovery of all 672 previously rejected flags. This is not a native game playthrough.
- Existing cold-menu, item lifecycle, death and no-starter-kit checks remain required. Dynamic target tasks and WTF/IGI imports remain unsupported.

0.6.2 acceptance:
- Start the application without loading any save. Open Profile from the native menu, select an existing export, change cargo scope and launch Continue. Save/export and flash-drive actions remain disabled until an alive actor is loaded. Repeat after returning to menu from an unfinished import.
- Full continuation must not spawn the faction starter kit or its bonus ammunition/money, including inventory-only, stashes-only and no-cargo scopes. The actual baseline and Anthology `OnStartGame` and loadout callbacks are exercised with a populated default kit in the cold-start regression. Ordinary new game and NG+ remain separately selectable.
- Confirm the importer passes the unique-NPC death phase with equipped offline NPCs. `alife():kill_entity` is a combat API that asserts on attached children; use the same `se:kill()` path as vanilla `xr_effects.kill_squad`. Preserve corpse items. Missing identities/types must skip with diagnostics.
- Repeat the saved Zaton position near props/stairs. Resolve nearby current-world AI vertices, preserve the actual saved actor coordinates, and report failure only when no sufficiently close navigation exists. The native query scans the level graph once per placement; no actor-update polling is introduced.

The latest log reports `CALifeCombatManager::kill_entity`, `children.empty()`, called from `acp_character.restore_death`. It also confirms DXML gathering occurs before main menu startup and `start_game_callback` only after the user loads a save. New regressions cover this ordering, native menu callback construction, both native creation scripts, inventory-bearing deaths and non-grid positions. Engine-facing objects are controlled stand-ins; these checks do not establish a completed XRay import.

0.6.1 acceptance:
- Restart with the updated addon and use the existing exported Zaton profile through Continue from profile. Do not resume the 0.6.0 fatal save: its native object registrations may already be corrupt.
- Initial faction spawn may briefly be Cordon. The importer must announce the saved destination, transition before indexing/restoring world objects, place the actor at the saved navigable position and then restore data. Wait for completion and inspect the report before saving/loading again.
- Check world quest items, online actor inventory and offline stash items. Native `CALifeSimulator__spawn_item3(..., false)` already registers world/offline children. Only temporary online children need `register`, whose `reprocess_spawn` destroys its input and returns the replacement. Cleanup, adapters and metadata must use the returned object and ID.
- Remove a destination map or invalidate its navigation position: import must report the missing location and continue compatible data. A rejected transition must time out once without repeated ChangeLevel calls. NG+ must retain the selected new-game map.
- Save/load during the destination transition and item import, then after completion. Check that each item is restored once and that the selected cargo scope is respected.

The 28 item lifecycle checks and 14 location checks use controlled API models, including poisoned destroyed objects and serialized transition journals. They are regressions against inspected native semantics, not a successful XRay playthrough. The crash log has no resolved stack; the fatal save places the cursor directly after an unparented offline item and before any cargo job, consistent with the double-registration defect.

0.6.0 acceptance:
- Restart through MO2. Exactly one Profile entry must appear inside the native main-menu list before Settings. Continue is inside that screen. Check before loading, while alive and after death; the last native item must fit above the footer.
- Open Profile without an actor and with a loaded save. All actions must be visible on one screen, with no tabs. Inspect profile details and disabled-action explanations. Confirm Back/Esc restores the correct parent screen.
- With a loaded save and an existing character+cargo profile, click both save buttons. Check the confirmation and file timestamps. Then click each cargo switch, flash-drive button, folder button and Refresh. There must be no invisible controls capturing clicks. The log records `[ACP] UI action <name>` for each action.
- Save character and cargo, click Open profiles folder, and verify that Explorer shows the actual new files, including MO2 overwrite. An empty directory must remain usable.
- Continue from profile: selecting a profile and pressing Continue automatically starts a new game without manual character setup. Check identity, location, relations, tasks, objects and the import report. Missing factions must stop launch cleanly.
- Ordinary New Game: choose saved equipment inside the native options scroll, verify the selected name/scope, and clear it with No equipment. Scroll down to the existing options; none should overlap or become inaccessible. Back or opening an ordinary new game again must discard the previous selection.
- Run inventory only, marked stashes only, and both. Stash-only must preserve starting gear and character/story defaults; both must place each item in its correct owner/container. NG+ must never apply source rank, money or story.
- Save/load midway through import and after completion; verify no duplicated items. Repeat story-specific scenarios below. Actual GUI rendering and MO2 file redirection remain runtime acceptance items; offline tests do not substitute for them.

0.6.0: 47 UI checks now route pointer events through the XML geometry, reverse child order, native Show/Enable coupling, visibility-dependent focus updates, button press/release state and registered callback targets. The old 0.5.1 fixtures reproduce blocked Save/Continue while Back still works. The current layout passes those actions and NG+ round trips in Lua 5.1 and an executable linked against the engine LuaJIT libraries. Widget objects are still controlled stand-ins, not native XRay UI. Geometry validation rejects overlaps and out-of-bounds children. The 73 DXML checks cover one native Profile entry across 18 layouts. Actual native rendering and imported gameplay remain manual QA.

0.4.3: 296 checks plus a corpus audit of 31 XML files (3781 identifiers summed per file). The new suite exercises the actual character export path, completed/failed/active tasks, portable encoding of diagnostics, malformed Jupiter attributes, comments/CDATA, include cycles and missing files, and the exported INI callback contract. Its 28 checks also passed in the isolated engine-library LuaJIT executable; FS/actor/task interfaces are controlled stand-ins, not an XRay launch. The corpus contains empty IDs in `info_alife_switch.xml` and `info_yantar.xml`; these are skipped with diagnostics. A missing `>` in Spatial Anomaly is recovered only when a complete unambiguous ID is followed by its closing tag.

First retest for 0.4.3: enable only this version, restart through MO2, load the source save, open «Профиль», enter a name and click «Сохранить Профиль Персонажа». Confirm the success message and character `.acp` file; reopen the window and confirm the profile entry. Then save cargo separately. The log should say `[ACP] UI open 0.4.3`, without `CXml::Load` for `info_jupiter.xml` or `r_section` errors. Expected legacy-XML diagnostics are informational; inspect `info_definition_issues` for omitted definitions before story transfer testing.

Automated checks are executed on Lua 5.1 with controlled stand-ins for engine interfaces. They do not establish runtime compatibility with XRay or the user's complete modpack.

0.4.2: 268 checks in total, including 19 storage tests in an isolated Win64 process linked against the engine's actual `lua51.lib` and `lua_extensions.lib`. `tools/probe_engine_storage.py --engine ../anthology-lan-engine/engine-src --test-fixed` (adjust the path to the working directory) first reproduces the legacy `lfs.dir` access violation under SEH, then tests the replacement and portable storage using real files: empty/list/save/update/reload/copy, directory filtering, error cleanup, FFI declaration reload, and native process handle counts. The production addon never calls `lfs.dir`. Source and library hashes are recorded in `validation/native-storage-0.4.2.json`; packaging requires matching tested storage source bytes. Native UI rendering and MO2 path redirection still require an in-game retest.

0.4.1 additionally requires LuaJIT compilation of every shipped script, byte-for-byte catalog identifier checks against the original CP1251 LTX, and 14 mocked UI lifecycle checks (opening/Back, no actor, unavailable storage, construction/display failures, return to new game setup). `tools/run_checks.py` uses `lupa.luajit21`; install its binary wheel with `py -3 -m pip install --only-binary=:all: --target projects/anthology-character-profile/.codex-stalker/tooling lupa` from the workspace root. This is development tooling, not an addon dependency.

First in-game retest after the reported menu crash: restart the game through MO2; open «Профиль» before loading a save, go Back, load a save, open it again, then check the «Новая игра +» picker. The log should contain `[ACP] UI opened` and no catalog syntax error. UI stand-ins cannot confirm native widget rendering or catch an engine access violation. The original log's trailing `stack trace:` contained no native crash frames.

0.4.0: 224 checks in five suites, including the actual installed `task_objects.CGeneralTask`, `xr_logic`, `bind_restrictor`, `sr_idle` and `sr_timer` against controlled native interfaces. Source hashes are recorded in `validation/summary.json`. Tests include native restrictor save/load, timer expiry, source-calendar rebasing, absent/changed objects/configs, deferred map restoration, terminal scenes, a save during paused import, and no repeated application after errors. A late IGI-style task-method replacement is tested both during and after import.

## Дополнительный прогон 0.4.0 — все сюжеты

Установить одну версию аддона в исходную сборку и заново экспортировать персонажа и хабар. Для состояний на других локациях сначала посетить их с установленным 0.4.0 и сохранить игру. Для **каждой** строки ниже: экспорт в середине задания → новая игра «Продолжить по профилю» → сверка стадии, диалога и объектов → завершение текущего задания → получение следующего → сохранение/загрузка → переход на другую локацию и обратно. Сверять `pending_scene` / `restored_scene` и все пропуски в отчёте.

| Ветка | Что дополнительно проверить |
|---|---|
| Путь во мгле | Поиск тайника и спасение Борланда: остаток таймера до/после импорта; отдельный экспорт после окончания таймера/сцены |
| Пространственная Аномалия | Середина этапа в пространственной аномалии; цели, живые NPC и доступность следующего перехода |
| Атрибут | Текущий этап и накопленная сумма; отдельно экспорт перед сценой и после неё |
| Долина Шорохов | Сумма `sad_b2_util_money`, текущие диалоги и следующий этап |
| Забытый отряд | Этап с поиском группы; сканер/двери отмечать как отдельные неподтверждённые зависимости |
| Смерти вопреки | Состояние с `quest_anomaly`: ожидать явную диагностику, не считать его полной совместимостью |
| Тень Чернобыля, Зов Припяти, Чистое Небо | Основное и авторское побочное задание, таймеры исследования, состав отрядов |
| Живая легенда, Смертный грех, Послесвечение, HB/DP | По одному активному этапу каждой доступной ветки; предмет сбора, цель, таймер и следующая задача |
| STORYLINES и Охотники за артефактами | По одному этапу Последнего Рассвета, Операции Монолит и Охотников; нет дублей отрядов/награды |
| Hidden Threat, AZ, Redemption | По одному этапу каждой; Redemption — таймер ожидания и счётчик сданных лабораторных предметов |
| SGM | Вклад, срок выплаты, заказы Шустрого; отдельный сюжетный этап; частные очереди сверить с ограничениями |
| Duty Expansion, Fairy, iTheon, Western Goods, Passive Income | По одному этапу каждого установленного мода и соответствующие ограничения матрицы |
| WTF/IGI и PDA Taskboard | Отсутствие вылета; нестандартные IGI-задачи должны дать `unsupported_igi_task`, не ложный успех |

Отдельно для обеих версий мира: переименованный restrictor, изменённый INI, удалённая карта и исчезнувший мод дают пропуск. Для NG+ во всех случаях переносится только хабар. Ни один из этих игровых сценариев пока не выполнен агентом.

Covered automatically:

- lossless binary-string/number/table round trips; deterministic serialization;
- corrupt/truncated profiles, executable text, cyclic tables, functions, NaN/infinity and depth/name limits;
- newest-slot corruption and recovery of the previous valid profile;
- default game-root directory creation, relative and external configured paths;
- real disk copy to a second installation with no source saves or profile index;
- profiles found after a fresh module load; unknown/corrupt files ignored;
- unavailable storage does not redirect exports to the savegame folder;
- report written alongside profiles, without making report failure fatal to import;
- strict stash identity, ambiguous/missing/moved/other-map containers;
- gear-only mode never calls character/quest/death/location/route/statistics restoration;
- missing sections, models, changed item classes and unsupported resources;
- completion/reload and mid-import reload without duplicate inventory;
- launch request cancellation when loading an unrelated save;
- independently saved character/cargo from different worlds rejected for full restore;
- item condition, current-world parent/graph IDs, ammo section remapping, magazine clamp and removed upgrades;
- invalid packet cleanup registers an object before releasing it;
- optional subsystem removal, percentage units for item parts;
- missing infoportion IDs do not reach the native give API; sleep/UI flags excluded;
- obsolete known source flags removed while new-addon initialization flags remain;
- death resolves a new-world server object by story name and section;
- surviving story squad members exported by names, reconstructed with destination graph IDs, without resurrecting dead members;
- existing squads not duplicated; changed definitions, composition, removed smarts/members and companions reported;
- exact fetch section/quantity, changed task definitions and missing requirements;
- authored CoP secondary tasks distinguished from repeatable generated jobs;
- active task init suppressed, saved stage (including pending hand-in) restored, future completion handler retained;
- numeric counters restricted to catalog/current owner files, target references remapped to a new story-object ID;
- task issuance and complete/fail polling paused during import and resumed afterward;
- offline squad-member deaths recorded by stable identity;
- calls outside a loaded world return safely;
- matching RU/EN keys, UI string coverage and actual Windows-1251 Russian bytes.

Static scan: no HIGH findings after guard corrections. Remaining medium findings include documented narrow monkey patches and conservative pattern detections on table fields/context-guarded engine calls. The full scan is in `validation/quality-scan.json`.

Not yet performed — game acceptance:

1. Boot Anomaly 1.5.3 + the actual Anthology executable; verify module discovery and callbacks, both menu buttons, Russian text, 16:9 and 4:3 placement.
2. Load an existing named save. Export both parts. Verify `character_profiles` is created beside `fsgame.ltx` and the menu shows its path. Exit and restart; verify the profile list. Copy the folder alone to a second installation with this addon (without `.scop/.scoc` or the source installation); test both restore modes. Repeat with an absolute folder containing spaces configured in `acp_storage.ltx`. Disconnect or make the folder unwritable and verify a visible error and no files in `savedgames`. On MO2 verify files appear in the physical game-root directory shown by the menu.
3. Place flash drives in one static stash on the current level and one on another level. Include a 37% weapon with upgrades, a partial ammo box, armour and ordinary consumables. Export; verify item counts and conditions after importing.
4. Start NG+ in a different faction. Verify fresh money, rank, reputation, story, living unique NPCs and routes. Check only inventory/marked-stash contents are carried.
5. Test full restore using a short, known vanilla story milestone and a tracked unique NPC death. Check restored journal, NPC absence/death, reputation, faction, money and location. Verify dialogue and follow-up tasks separately.
6. Save in the middle of a large import, reload, wait for completion, save again, reload and change level. Verify item counts do not increase. Repeat in a second new game: one independent import is expected.
7. Remove a test item section, a marked stash and a test adapter in a copied test setup. Start a new game from the same profile; verify explicit skips and no attempts to spawn the missing objects.
8. Cancel profile selection/new-game setup and load a normal save. Verify that no equipment is added. Test repeated normal new games after using NG+.
9. Test a changed `all.spawn` with the same static stash names/coordinates, then one where a stash was renamed. The renamed one must be skipped.
10. Revalidate every additional story/item adapter against its concrete addon and engine build before claiming support.
11. STORYLINES: export during `cs_task4_storytask` / `cs_task6_storytask`, including a squad with a dead ordinary member. Verify no duplicate Dragun/Brodyaga/Gamajun, surviving composition and follow-up dialogue. Repeat with a destination containing a different existing squad; expect a composition report rather than replacement.
12. CoP: export `jup_b206_anomalous_grove` and its research counter; verify it remains an authored task despite `storyline=false`. Complete it normally and check the counter/reward only changes once.
13. LTTZ: export a medication-fetch stage, compare required section and quantity after import; export awaiting hand-in and verify no reward during import. Remove that item section and verify a reported skip.
14. Export an offline unique NPC death and an active task target stored in a known `_target_id` variable. Verify a new destination ID is used, never the source ID. Missing/ambiguous targets must be reported.
15. Western Goods / Fairy Tales / IGI: use the limitations in `STORY_COMPATIBILITY.md`; do not treat generic flag import as verified full-story support. Test first update, save/reload and another level transition with these modules enabled, even if their own migration is skipped.

The old save must be loaded and exported with its original compatible install before changing `all.spawn`. An old binary save that already cannot load is outside this addon's recovery path.

## Быстрый прогон 0.3.0

1. В MO2 включить только одну версию ACP. Загрузить исходный сейв и заново сохранить **оба** компонента одного профиля. Проверить файлы в `character_profiles`, затем скопировать эту папку в тестовую установку.
2. «Продолжить по профилю»: дождаться завершения, сохранить и загрузить новую игру. Сравнить активную стадию, цель и следующий диалог. Проверить `acp_import_report.txt`; окончание очереди само по себе не подтверждает перенос всех зависимостей.
3. «Новая игра +» из того же профиля: проверить только инвентарь и отмеченные тайники. Контракты, сюжетные предметы в мире, трупы, таймеры и прогресс должны остаться стартовыми.

## Дополнительные сюжетные случаи

| Проверка | Ожидаемый результат |
|---|---|
| LTTZ: экспорт с запущенным `impending_doom_timer`; ожидание пси-шлема; HB после получения тайника | Время ожидания соответствует оставшемуся сроку, новая дата не обнуляет прошедший интервал |
| Western Goods: акт 1 / задание 1; акт 2 / задание 1; акт 3 вне активного разговора | Та же стадия, выбранный артефакт, очки допроса; нет повторного init/reward; проверить очередной диалог и сдачу задания |
| Western Goods: акт 1 / задания 2–3, акт 2 / задание 2 | Явный `story_action_needs_adapter`, отсутствие запуска старого вертолёта/BTR по старым ID |
| Passive Income: накопленная зарплата и неполученное повышение | Работодатель тот же, сумма до получения не меняется, выплата и бонус выдаются один раз; проверить следующий день и повторную загрузку |
| Квестовый предмет на земле, у именованного NPC, на безымянном трупе | Поддержанный предмет доступен в нужном месте/у нового владельца; несколько вещей на трупе не создают несколько тел |
| Сохранение между двумя предметами одного трупа, затем загрузка | Одно тело, каждый предмет восстановлен один раз |
| Изменённая карта, удалённая точка пути, изменённый индекс точки, удалённая секция предмета | Пропуск с причиной до нативного создания, отсутствие вылета из-за обращения к старому vertex ID |
| Сюжетный ID NPC находится в `custom_data` | NPC сопоставляется с текущим определением; другой story ID даёт пропуск |
| «Страшные сказки»: PDA на уже погибшем носителе | Проверить перенос тела/предмета и доступность диалога; живой заслон и установленный сканер пока не поддержаны |
| Активная задача IGI/WTF | Для нового экспорта четырёх поддержанных семейств — новые цели, тот же статус и штатная сдача; для старого экспорта/других семейств — явный пропуск. Старые ID не используются |

Для разбора тестового сбоя нужны лог XRay, `acp_import_report.txt`, оба компонента тестового профиля и название/стадия задания. Оригинальный сейв нужен только если проблему нельзя воспроизвести на переносимом профиле.
