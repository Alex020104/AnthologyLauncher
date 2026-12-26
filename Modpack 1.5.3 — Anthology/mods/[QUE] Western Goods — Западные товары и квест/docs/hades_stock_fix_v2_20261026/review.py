from pathlib import Path
import sys,json,subprocess
sys.stdout.reconfigure(encoding='utf8');W=Path(__file__).parent;B=W/'baseline/gamedata';O=W/'payload/gamedata'
expected={'scripts/western_goods_trade_eur_usd.script','configs/items/trade/trade_western_goods_trader.ltx'}
assert {f.relative_to(O).as_posix()for f in O.rglob('*')if f.is_file()}==expected
for f in O.rglob('*'):
 if f.is_file():assert f.read_bytes()==(W/'combined/gamedata'/f.relative_to(O)).read_bytes()
for f in B.rglob('*'):
 if f.is_file()and f.relative_to(B).as_posix()not in expected:
  assert f.read_bytes()==(W/'combined/gamedata'/f.relative_to(B)).read_bytes()
s=(O/'scripts/western_goods_trade_eur_usd.script').read_bytes()
assert s.count(b'\r\n')==s.count(b'\n')and b'\xef\xbf\xbd'not in s
text=s.decode('utf8').replace('\r','')
assert 'actor_on_update'not in text and'game_objects_iter'not in text and'iterate_object'not in text
assert 'st.wg_hades_next_stock_check_v2=now+1000'in text
assert 'local stock_world_ready=false'in text and'actor_on_net_destroy'in text
assert 'if gui and gui:IsShown() then return end'in text
assert 'profile.wg_hades_stock_revision=STOCK_REVISION'in text and'local STOCK_REVISION = 2'in text
ltx=(O/'configs/items/trade/trade_western_goods_trader.ltx').read_text('utf8')
assert '{+western_goods_act_1_task_1_finished} supplies_2'in ltx
assert '_ready_finished'not in ltx and'_active}'not in ltx
r=subprocess.run([sys.executable,'X:/OpenAI/anomaly-codex-main/.skills/stalker-modding/scripts/quality_scan.py','scan',str(O),'--task','bugfix','--json'],capture_output=True,encoding='utf8',errors='replace');assert r.returncode==0
quality=json.loads(r.stdout);(W/'quality.json').write_text(json.dumps(quality,ensure_ascii=False,indent=2),'utf8')
print(json.dumps(quality['summary'],ensure_ascii=False))
review={'reviewed':True,'findings':[
 'The first patch only recognized act completion and the final task of each act. Two read-only original save samples contain completed first-delivery flags and a tier-1 Hades profile. The exact v1 logic still selects supplies_1 for those samples; v2 selects supplies_2 with the actual installed xr_logic parser and native trade_manager.',
 'Each chapter now unlocks its associated tier after any actually finished task in that chapter: 2/3/4. Higher chapters have priority. Active, ready and failed flags do not qualify. Existing full-act completion flags and end-task compatibility remain valid. No quests, rewards or info portions are replayed/altered.',
 'World work is enabled only by actor_on_first_update and disabled on load/unload. That first-update callback resolves the one known story ID. The native NPC callback rejects all other sections and checks Hades at most once/second. There are no world scans or new actor_on_update callbacks.',
 'The observer calls the existing WG updater directly, so ordinary trading and a replaced global manager update cannot bypass migration. The original currency/autoinject branches are preserved. If the trade profile/config is not ready, no stock or revision is changed and a later NPC tick retries.',
 'Replenishment replaces inventory through the native routine, so the observer defers while the inventory UI is shown. It never invalidates an open cart. Existing dialogue refresh remains available before opening trade. Tests verify no timer/stock mutation for an open cart.',
 'Revision 2 is a single scalar in the native serialized trade profile. It is written only after the intended stock was applied to the same profile. Repeated updates/dialogues and save/load do not restock again. Per-NPC throttling/diagnostic fields are transient scalar values only.',
 'Diagnostic messages identify registration, applied refresh and status changes only; stable ticks do not log. The dominating actor/profile/INI guards cover static distant-line nil-safety warnings. All other static UI/currency warnings are inherited unchanged routines.',
 'Only two existing WG resources change. Prices, item quantities/chances, optional RAK payloads, XML/localization, source encodings/newlines, engine files and user saves are preserved. The active MO2 profile is resolved from ModOrganizer.ini for deployment, not inferred from the older common helper.',
 'Lua syntax and native-source integration tests pass. They include two original saved profiles, all nine completed-task flags, save/load, ordinary daily stock, no currency dialog, an overwritten global update, delayed profile initialization, open-cart safety and actor unload. Game was not launched; current user reproduction save was unavailable.',
]}
(W/'quality_review.json').write_text(json.dumps(review,ensure_ascii=False,indent=2),'utf8')
(W/'validation.json').write_text(json.dumps({'errors':[],'files':2,'real_saved_profiles_tested':2,'unrelated_resources_verified':True,'game_run':False,'engine_modified':False},indent=2),'utf8')
print('Scope, original files, lifecycle, UI safety and bounded observer checks passed')
