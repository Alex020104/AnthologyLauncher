from pathlib import Path
import sys,json,hashlib,shutil
sys.stdout.reconfigure(encoding='utf8');sys.path.insert(0,r'C:/Users/chenc/AppData/Local/Temp/codex_winter_sniper_20261018')
from common import MO,GAME,ENABLED
W=Path(__file__).parent;p=json.loads((W/'paths.json').read_text('utf8'));MOD=Path(p['mod']);B=Path(p['backup']);O=W/'payload/gamedata'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
checks=json.loads((W/'checks.json').read_text('utf8'));assert len(checks)==2 and all(r['exit_code']==0 for r in checks)
assert not json.loads((W/'validation.json').read_text('utf8'))['errors']
assert json.loads((W/'quality_review.json').read_text('utf8'))['reviewed']
before=json.loads((B/'sha256.json').read_text('utf8'))
assert before=={f.relative_to(MOD).as_posix():sha(f)for f in MOD.rglob('*')if f.is_file()},'Installed addon changed after backup'
assert all(sha(B/'addon'/rel)==v for rel,v in before.items()),'Backup integrity failed'
files=sorted(f for f in O.rglob('*')if f.is_file());assert len(files)==2
roots=[MO/'overwrite']+[MO/'mods'/n for n in ENABLED]+[GAME]
manifest={}
for f in files:
 rel=f.relative_to(O);target=MOD/'gamedata'/rel
 assert sha(f)==sha(W/'combined/gamedata'/rel)
 provider=next((r/'gamedata'/rel for r in roots if(r/'gamedata'/rel).is_file()),None)
 assert provider==target,'VFS conflict '+str(provider)
 manifest[rel.as_posix()]={'before':sha(target),'after':sha(f)}
for f in files:shutil.copy2(f,MOD/'gamedata'/f.relative_to(O))
for rel,row in manifest.items():
 provider=next((r/'gamedata'/rel for r in roots if(r/'gamedata'/rel).is_file()),None)
 assert provider==MOD/'gamedata'/rel and sha(provider)==row['after']
changed={'gamedata/'+rel for rel in manifest}
assert all(sha(MOD/rel)==v for rel,v in before.items()if rel not in changed),'Unrelated resource changed'
report={'installed':str(MOD),'backup':str(B),'backup_files':len(before),'modified_files':len(files),'vfs_conflicts':0,
 'completed_saves_supported':True,'repeat_restock_prevented':True,'same_dialog_upgrade_supported':True,
 'new_game_required':False,'game_run':False,'engine_modified':False,'save_files_modified':False,'live_trade_verified':False}
(W/'manifest.json').write_text(json.dumps(manifest,indent=2),'utf8');(W/'deployment.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
docs=MOD/'docs/hades_stock_fix_20261025';docs.mkdir(parents=True,exist_ok=True)
for name in ['README.txt','build.py','test_stock.lua','checks.py','checks.json','review.py','quality_review.json','validation.json','trade_profile.diff','trade_restock.diff','manifest.json','deployment.json','deploy.py']:
 shutil.copy2(W/name,docs/name)
print(json.dumps(report,ensure_ascii=False,indent=2))
