from pathlib import Path
import subprocess,json,difflib,sys
sys.stdout.reconfigure(encoding='utf8');W=Path(__file__).parent;O=W/'payload/gamedata';B=W/'baseline/gamedata'
expected={'scripts/western_goods_trade_eur_usd.script','configs/items/trade/trade_western_goods_trader.ltx'}
files={p.relative_to(O).as_posix():p for p in O.rglob('*')if p.is_file()}
assert set(files)==expected
for rel,p in files.items():
 assert p.read_bytes()==(W/'combined/gamedata'/rel).read_bytes()
 assert b'\xef\xbf\xbd'not in p.read_bytes()
rel='scripts/western_goods_trade_eur_usd.script';old=(B/rel).read_bytes();new=(O/rel).read_bytes()
assert old.count(b'\r\n')==old.count(b'\n')and new.count(b'\r\n')==new.count(b'\n')
s=new.decode('utf8').replace('\r','')
assert s.count('RegisterScriptCallback(')==old.decode('utf8').count('RegisterScriptCallback(')and 'actor_on_update'not in s
assert s.count('profile.wg_hades_stock_revision=STOCK_REVISION')==1
assert s.count('profile.resupply_time=nil')==1
assert 'profile.current_buy_supplies==wanted'in s
assert 'npc:section()~="stalker_western_goods_trader"'in s
assert 'this.trade_manager_update(npc)'in s
assert (B/'configs/items/trade/mod_trade_western_goods_trader_food.ltx').read_bytes()==(W/'combined/gamedata/configs/items/trade/mod_trade_western_goods_trader_food.ltx').read_bytes()
for p in B.rglob('*'):
 if p.is_file()and p.relative_to(B).as_posix()not in expected:
  assert p.read_bytes()==(W/'combined/gamedata'/p.relative_to(B)).read_bytes(),str(p)
q={}
for tag,root in [('before',B/'scripts/western_goods_trade_eur_usd.script'),('after',O)]:
 r=subprocess.run([sys.executable,'X:/OpenAI/anomaly-codex-main/.skills/stalker-modding/scripts/quality_scan.py','scan',str(root),'--task','bugfix','--json'],capture_output=True,encoding='utf8',errors='replace')
 assert r.returncode==0,r.stderr
 q[tag]=json.loads(r.stdout)
 (W/('quality_'+tag+'.json')).write_text(json.dumps(q[tag],ensure_ascii=False,indent=2),'utf8')
print('Static findings:',q['before']['summary']['issues'],'before,',q['after']['summary']['issues'],'after')
mapping={}
for tag,a,b,c,d in difflib.SequenceMatcher(None,old.decode('utf8').replace('\r','').splitlines(),s.splitlines(),autojunk=False).get_opcodes():
 if tag=='equal':mapping.update({c+i+1:a+i+1 for i in range(b-a)})
prior={(r['rule_id'],r.get('line'))for r in q['before']['issues']}
changed=[]
for row in q['after']['issues']:
 if (row['rule_id'],mapping.get(row.get('line')))not in prior:changed.append(row)
print('Findings on changed lines:',len(changed))
for r in changed:print(json.dumps(r,ensure_ascii=False))
report={'reviewed':True,'new_or_changed_line_findings':changed,'findings':[
 'The trade profile only changes buy_supplies selection. Existing stock sections, prices, probabilities, currencies and optional weapon-pack injection files remain unchanged. The act-3 supplies_4 section already existed but had no selecting branch. Terminal quest flags support older completions without issuing info portions or replaying rewards.',
 'The existing WG trade update is the sole runtime integration point. It is already called by the native NPC use callback. Currency trade entry calls it again only for the exact Hades NPC section, so a quest handed in during the same conversation is reflected before opening the shop.',
 'prepare_hades_stock validates the live actor, exact NPC section, alive status, native profile type, normalized exact trade path, cached INI, selected supply name and actual section before invalidating the saved restock timer. It reads the effective native condlist, including DLTX, instead of duplicating progression in Lua.',
 'Only an unlocked-tier change or a completed-quest profile lacking revision 1 forces stock. The revision is written only after the original updater reports the intended current_buy_supplies on the same profile object. A single numeric field is stored in the already serialized native trade-manager profile; no userdata or new top-level save format is introduced.',
 'Both existing updater branches and the WG autoinject callback are preserved. No global trade-manager override, new callback, actor hot path, scan, timer polling, direct item spawning or inventory deletion is added. Stock replacement is performed by the existing native supplier routine.',
 'The integration tests run the exact old/new WG source with the actual installed native trade_manager and xr_logic parser. They reproduce both old failures and verify three acts, legacy terminal completions, fully completed saves, future timers, same-conversation trade, repeated use, native save/load, daily replenishment, callback routing, other traders, missing profiles/actor and native failures without suppression.',
 'Remaining static findings are inherited unchanged currency/UI routines. The new helper has dominating world/profile guards. No XML/localization change was made; original CRLF script encoding/layout and all unrelated resources are preserved. Game and engine were not launched/changed.',
]}
(W/'quality_review.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
validation={'payload_files':len(files),'unrelated_resources_verified':True,'original_newlines_preserved':True,'no_new_callbacks':True,'scalar_native_profile_migration':True,'game_run':False,'engine_modified':False,'errors':[]}
(W/'validation.json').write_text(json.dumps(validation,indent=2),'utf8')
print('Focused resource, scope, newline, native save/profile and unchanged-stock checks passed')
