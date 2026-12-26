# Portable profile and adapter contract

Schema: `1`; file magic: `ACP1`. Two independent components: `character` and `cargo`.

Envelope fields: `schema`, `id`, `name`, `kind`, `world`, `revision`, `saved_at`, `payload`.
Names and item captions are engine strings; Russian Anthology strings use Windows-1251 bytes. Identifiers are section/story/map names. The profile ID is the hex encoding of the trimmed name's bytes, at most 48 name bytes. It never contains filesystem separators. Identical profile names overwrite only their own component slots.

Files: `<profiles-directory>/acp_<id>_<character|cargo>_<a|b>.acp`. Default directory: `$fs_root$/character_profiles/`, beside `fsgame.ltx`, independent of savegame and MO2 profile directories. `gamedata/configs/acp_storage.ltx`, section `[storage]`, key `directory` accepts a game-root-relative path or absolute Windows/UNC path. It is read once per game process; restart after changing it. Paths are installation settings, never embedded into exported profiles.

The writer verifies a complete new slot before returning success; the highest valid revision wins on read. Copy both slots. No manifest/pointer file is required: Anomaly's LuaFileSystem enumerates ordinary files in the configured directory, including files copied from another install. A corrupt newest slot falls back to the previous valid slot. The directory is created recursively on first use without shell commands or changes to `fsgame.ltx`. At most 8192 entries are scanned per menu refresh. An unavailable directory produces a visible error, with no fallback into savegames. Import reports are written alongside profiles; failure to write a report does not interrupt a completed import or location transition.

Version 0.1.0 files used `$game_saves$`; move those `.acp` files into the new directory manually. Schema and filenames are unchanged. The receiving game needs the addon and compatible API/adapters; portability of files alone does not establish support for another engine/platform. Do not write the same profile concurrently from several games.

Wire format:

```text
ACP1\n
<decimal Adler-32 checksum of body>\n
<typed body>

s<length>:<raw bytes>      string
n<length>:<ASCII number>   finite number
t / f                     boolean
m<count>:<key><value>...   table/map
```

Keys may be finite numbers or strings. Tables cannot have metatables or cycles. Nil is represented by an absent field. Input is bounded to 16 MiB, 250,000 nodes and depth 24. Functions, userdata, code, NaN, infinity and trailing bytes are rejected. There is no `loadstring`, `dofile` of profiles, or marshal code deserialization. This is a data format, not an authenticity/signature mechanism.

Character payload: basic actor attributes, `location={level,position={x,y,z}}`, `infos`, `info_definitions`, goodwill/faction relations, task records keyed by task ID, death records keyed by story ID, tracked-since timestamp, and `addons`.

Since 0.7.1, character payloads also carry `exporter_version`; this is informational and does not change schema compatibility. Missing wallet/progress components in older exports are displayed before import and recorded as `missing_profile_data` in full imports. No balances or skills are inferred from the destination save.

Cargo payload: `inventory` array; `stashes` array containing `name,section,level,position,items`; skipped-at-export count. Each item contains its section, class, translated name, condition, order, optional slot, upgrades and supported ammunition/attachment details, plus optional per-item adapters. Object IDs, parent IDs, graph IDs, binary packets and complete ALife state are never exported. Destination packet data is read from a newly created object using the destination runtime's `utils_stpk`; only supported semantic fields are overlaid.

Since 0.7.4, a marked `hidden_anom_stash` also carries `shared_stash={adapter="anomalous_stash",version=1,entrances={...}}`. Each entrance has `name,section,level,position,hint?`; at most 256 are accepted, with no source native IDs. Contents occur only on the shared container, never per entrance. Destination entrances receive destination navigation IDs and are registered in the native addon's `anom_stashes`; its `hidden_stash` points to the one recreated/reused inventory. Native save/load and cross-map access remain owned by that addon. Existing `anombp` labels/colors are untouched; restored entrances use that same native type and saved label. Ordinary profile stashes alone use the blue ACP texture. Unknown adapter versions, missing addon resources and removed maps are reported and skipped. Old exports lacking entrance descriptors use existing native access or one new entrance near the restored actor; this explicit partial recovery cannot infer original entrance locations. The hidden container's below-world coordinates are never used as navigable entrance coordinates.

The imported world's internal save journal is intentionally different: it contains destination object IDs paired with object names and sections to finish online properties after save/load. These are scoped to that one world and are not part of an exported character/cargo payload.

0.7.5 HF containers add `furniture={version=1,kind="stash"|"workshop",item_section,owner={name,section,level,position},angle={x,y,z}}`. A workshop's items remain on its single hidden `workshop_stash` entry; the owner descriptor describes the visible workbench. Import validates the bidirectional `item_section` / `placeable_section` relationship, resolves current navigation IDs, calls the native HF factory, and binds the new private inventory via `workshop_stashes`. Native ID/owner tables are not exported. Older cupboard records can infer section relationships from destination configs with a reported missing rotation; older hidden workshop records cannot infer their owner and require re-export. Missing stashes and unsupported story actions contribute to partial-import status.

## Registering an adapter

Version 0.4.0 adds `story.scenes={version=1,records,issues}`. A restrictor record contains only
`name,level,section,position,active,logic,file,signature,real_age,game_age,signals`.
`active="nil"` explicitly represents a terminated scene. Supported schemes are `sr_idle`
and `sr_timer`; unknown object pstor and non-boolean signals are rejected. Maximum:
4096 records, 128 signals per record, 512 sections/4096 lines/256 KiB per INI signature.
The signature uses the codec checksum and length of a canonical map of the full runtime
INI (including inherited fields); it is a compatibility check, not a security signature.
The receiving object's own config is resolved and compared before any activation;
an imported filename is never passed to `ini_file` as an authority.

`state.scenes` in the new native save holds snapshots and deferred records. Its local
`observed` CTime tables anchor offline game-time aging; they never enter portable exports.
Real-time offsets freeze while offline as in the native restrictor save/load path. Game-time
offsets age after import commit. A named object must already exist within 2 metres on the
same map/section; missing or ambiguous objects are skipped. Apply occurs once, before the
restrictor's first normal update, through current `configure_schemes` and
`activate_by_section(...,loading=true)`, without a transition condlist replay. Pending
records survive save/load and can themselves be re-exported. Source scenes on maps never
observed with ACP are not inferred from flags or decoded from old native object packets.

Preserved wrappers on restrictor `update`, `save`, `net_destroy` pause updates during
import and retain timeout offsets if the game is saved mid-import. Scene application
errors are diagnosed and removed from the pending queue to avoid frame-by-frame retries.
Actual deferred restores append to the last import report after a map transition.

0.4.0 also adds `story.progress.numeric_story`, `redemption`, `sgm`, `unsupported_state`.
The only numeric_story key is the reviewed `sad_b2_util_money`. Redemption uses its own
save/load handlers to transfer four elapsed CTime fields and an integer collected-item
count 0–8. SGM uses its variable accessors for six reviewed numbers, the string deposit
permission, and a relative deposit due day. Unknown IDs, private queues and tables are
excluded. `unsupported_story_state` reports detected Topi anomaly references and selected
SGM queues without copying their contents. These fields are never applied in cargo mode.

Version 0.2.0 adds optional `character.story={version=1,squads,counters,references}` and per-task `context={version=1,definition,fetch}`. Squad records contain current-config descriptors (section, story ID, allowed NPC definition), existence, smart name, and surviving member sections/story IDs. They contain no graph IDs, member IDs, AI scheme packets or complete inventories. Source-absent registered squads are removed only if their destination definition still matches. Existing squads are not replaced; composition differences are reported. Companions are skipped. A maximum of 2048 squad definitions and 64 living members per squad is accepted at capture. One squad job runs per timer event.

Counters and reference keys come from the generated, reviewed local-source catalog. Counter payloads contain finite numbers only. References use `{kind="story",sid,section}`, `{kind="smart",name,section}` or `{kind="member",sid,section}`; the last form requires a unique matching living member in the destination squad. Unresolvable source references are exported as `{kind="unmapped"}`, never numeric IDs. Each field is applied only when its current owner config/script exists. The generated catalog is source evidence, not a proof that all affected story scenes are supported.

Active tasks require matching init/target/functor/completion/condition definitions and valid fetch requirements. They are instantiated using the current `CGeneralTask` with `on_init` temporarily suppressed. Normal future completion remains enabled. Unsupported world-building init actions skip the active task with a report. No reward or historical task callback is replayed. Older profiles remain readable; old active tasks without context are skipped. During import, task issuance, update, complete and fail checks are suspended through preserved wrappers. Flags are applied in one event after world dependencies, cargo and addon state, immediately before task restoration. Other arbitrary addon callbacks and NPC schemes are not globally paused.

Version 0.3.0 additions are optional fields under the existing envelope/story schema. `story.progress.version=1` owns the following audited fields: `vars`, `timers`, `npc_counts`, `lttz`, `western`, `passive`, and `unsupported_tasks`. Task `clocks` contains `inited_time` and `timeout` as signed elapsed seconds, not native CTime values. Game-time values are reconstructed relative to destination time through `game.CTime`; Western Goods real-time deadlines store remaining milliseconds. Passive Income payday stores a bounded day offset; employer IDs are resolved from `{sid,section}`. Known lists are bounded and section-validated; old artifact IDs are replaced by destination actor-owned artifact IDs. Unknown progress versions are skipped.

`story.items` contains world quest-item records `{item,location,sid?,parent?,corpse?}`. Actor inventory and stash contents remain exclusively in cargo. Selected items have the destination-valid item class plus `quest_item`, or are explicitly named by an active task's `spawn_object` initialization. The audited Western Goods artifact quest also selects its target section. A parent uses `{sid,section}`; an unnamed dead stalker can use `{key,section,class,location}` where `key` is a profile-local ordinal shared by all items on that body. Native IDs never appear in these records. Corpses contain quest items only; live unnamed holders are skipped.

Locations use map name, coordinates and optionally `{name,point}` for an audited patrol anchor. The destination validates path existence, point bounds, level and proximity before using current navigation IDs. Otherwise the current map can resolve a nearby level vertex, or an offline map can use a game-graph anchor within 10 metres. Missing maps/anchors are skips, not arbitrary relocation across the map. A runtime index consumes existing matching objects once. The import journal stores only newly resolved body IDs/names in `created_quest_bodies`; this destination-only state survives a save/load between restoring two items on one body. Failed dependencies block the matching supported init action. An existing stable story item is reused, without automatic reparenting.

Known Passive Income update/item/death callbacks and Western Goods persistent-event processing are wrapped via callback unregister/register and resume normally after import. No private callback queue or helicopter state is deserialized. Active IGI runtime tasks outside the standard INI registry are included in diagnostics as `unsupported_igi_task`.

Ship a separate uniquely named script with `on_game_start()`. The base addon has no dependency on that script. Do not change the base files.

```lua
function on_game_start()
    acp_adapters.register("my_addon_progress", {
        version = 1,
        present = function()
            return my_addon and type(my_addon.export_portable) == "function"
                and type(my_addon.import_portable) == "function"
        end,
        export_character = function()
            return my_addon.export_portable()
        end,
        import_character = function(data, unused, report)
            -- Resolve all names against THIS world's configs and story registry.
            -- Ignore removed content and call report("reason", stable_name).
            my_addon.import_portable(data, report)
        end,
        export_item = function(server_object, online_object)
            -- Return a small portable table or nil. Never return engine objects.
            return nil
        end,
        import_item = function(data, new_server_object)
            -- Any saved references must be remapped before writing per-object data.
        end,
    })
end
```

An entry is stored as `{version=1,payload=...}`. A handler runs only when registered, `present()` succeeds and its version matches. Since 0.7.1, errors in character-adapter presence, capture or serialization abort the character export before writing any slot; old files remain intact. Import errors are logged and reported without aborting compatible components. Per-item errors are logged. The adapter author owns migration between its versions; increase its version when a previous representation becomes unsafe.

`import_character_late(data, unused, report)` runs once at completion after inventory has come online. The bundled `addon_progress` uses it for Haruka skills, purchased traits, class/talents/branch points, achievements, notes and favorite/junk flags. Talent state contains only stable gameplay values; 0.7.1 adds the optional `head_hunter` faction-flag map and rebuilds native item-weight effects after loading the talent levels. Native object IDs, temporary combat stacks and arbitrary functions are excluded. Legacy payloads without this map remain readable.

`export_character`/`import_character` never run during NG+. Item adapters run in both modes. The base adapters carry game statistics, existing route pairs and item-parts conditions (0–100, not 0–1).

Contract requirements:

1. Export only identified gameplay state: stages, booleans, counters and stable names.
2. Do not export timers relative to the old world's clock, NPC/squad object IDs, callback functions or full manager tables.
3. Resolve required configs, objects and modules before calling native APIs. `pcall` cannot recover from an engine assertion.
4. A missing object is a skip. Do not guess that another nearby object is the same quest target.
5. Import must be bounded and idempotent. A saved job cursor prevents the base importer from intentionally calling a completed operation twice, but an adapter must also tolerate partial failure inside its own callback.
6. If replay requires creating squads or executing task effects, implement the known quest's ordered migration explicitly. Blindly completing every historical task is not a safe adapter.

An engine port should first supply equivalents for actor properties, info registries, story-object lookup, new-world navigation, item descriptors/create/apply, menu lifecycle, save-state callbacks and file access. Keep this data schema independent of native save packets. The current packet adapter is specific to Anomaly 1.5.3's `utils_stpk` API.
