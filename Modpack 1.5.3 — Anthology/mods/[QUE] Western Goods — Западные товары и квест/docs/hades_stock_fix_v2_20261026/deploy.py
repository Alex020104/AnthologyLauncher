from pathlib import Path
import sys,json,hashlib,shutil,re
sys.stdout.reconfigure(encoding='utf8');W=Path(__file__).parent
p=json.loads((W/'paths.json').read_text('utf8'));MO=Path(p['mo']);GAME=Path(p['game']);MOD=Path(p['mod']);B=Path(p['backup_v2']);O=W/'payload/gamedata'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
ini=(MO/'ModOrganizer.ini').read_text('utf8',errors='strict')
body=re.search(r'(?m)^selected_profile=@ByteArray\((.*)\)\s*$',ini).group(1)
name=re.sub(r'(?:\\x[0-9a-fA-F]{1,2})+',lambda m:bytes(int(v,16)for v in re.findall(r'\\x([0-9a-fA-F]{1,2})',m[0])).decode('utf8'),body)
profile=MO/'profiles'/name/'modlist.txt';assert profile.is_file(),profile
enabled=[line[1:]for line in profile.read_text('utf-8-sig').splitlines()if line.startswith('+')]
roots=[MO/'overwrite']+[MO/'mods'/n for n in enabled]+[GAME]
checks=json.loads((W/'checks.json').read_text('utf8'));assert len(checks)==2 and all(r['exit_code']==0 for r in checks)
assert not json.loads((W/'validation.json').read_text('utf8'))['errors']
assert json.loads((W/'quality_review.json').read_text('utf8'))['reviewed']
before=json.loads((B/'sha256.json').read_text('utf8'))
assert before=={f.relative_to(MOD).as_posix():sha(f)for f in MOD.rglob('*')if f.is_file()},'Installed addon changed after backup'
assert all(sha(B/'addon'/r)==v for r,v in before.items()),'Backup integrity failure'
files=sorted(f for f in O.rglob('*')if f.is_file());assert len(files)==2
manifest={}
for f in files:
 rel=f.relative_to(O);target=MOD/'gamedata'/rel
 assert sha(f)==sha(W/'combined/gamedata'/rel)
 provider=next((r/'gamedata'/rel for r in roots if(r/'gamedata'/rel).is_file()),None)
 assert provider==target,'Active-profile override '+str(provider)
 manifest[rel.as_posix()]={'before':sha(target),'after':sha(f)}
for f in files:shutil.copy2(f,MOD/'gamedata'/f.relative_to(O))
for rel,row in manifest.items():
 provider=next((r/'gamedata'/rel for r in roots if(r/'gamedata'/rel).is_file()),None)
 assert provider==MOD/'gamedata'/rel and sha(provider)==row['after']
changed={'gamedata/'+r for r in manifest}
assert all(sha(MOD/r)==v for r,v in before.items()if r not in changed)
report={'installed':str(MOD),'active_profile_verified':name,'backup':str(B),'backup_files':len(before),'modified_files':2,'vfs_conflicts':0,
 'revision':2,'completed_first_delivery_supported':True,'direct_npc_sync':True,'real_saved_profiles_tested':2,
 'open_inventory_protected':True,'game_run':False,'live_user_reproduction_verified':False,'engine_modified':False,'save_files_modified':False}
(W/'manifest.json').write_text(json.dumps(manifest,indent=2),'utf8');(W/'deployment.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
docs=MOD/'docs/hades_stock_fix_v2_20261026';docs.mkdir(parents=True,exist_ok=True)
for name in ['README.txt','build.py','prepare_tests.py','test_stock_v2.lua','saved_profiles.lua','checks.py','checks.json','review.py','quality_review.json','validation.json','trade_profile_v2.diff','trade_restock_v2.diff','state_report.json','manifest.json','deployment.json','deploy.py']:
 shutil.copy2(W/name,docs/name)
print(json.dumps(report,ensure_ascii=False,indent=2))
