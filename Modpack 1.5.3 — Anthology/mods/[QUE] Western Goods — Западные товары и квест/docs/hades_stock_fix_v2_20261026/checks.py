from pathlib import Path
import json,subprocess,sys
sys.stdout.reconfigure(encoding='utf8');W=Path(__file__).parent;P=W.parent/'wg_hades_20261025'
commands=[
 ('Lua 5.1 syntax',[sys.executable,'X:/OpenAI/anomaly-codex-main/.skills/stalker-modding/scripts/luac_tool.py','check',str(W/'payload/gamedata/scripts')]),
 ('Actual saved profiles and native stock integration',['C:/Program Files (x86)/Lua/5.1/lua.exe',str(W/'test_stock_v2.lua'),str(W/'combined/gamedata/scripts'),str(W/'combined/gamedata/configs'),str(P/'refs/scripts'),str(P/'baseline/gamedata'),str(W/'saved_profiles.lua'),str(W/'baseline/gamedata')]),
]
results=[]
for name,command in commands:
 r=subprocess.run(command,capture_output=True,encoding='utf8',errors='replace')
 results.append({'name':name,'command':command,'exit_code':r.returncode,'stdout':r.stdout,'stderr':r.stderr})
 print(name+': '+('PASS'if not r.returncode else'FAIL'),flush=True);print(r.stdout+r.stderr,flush=True)
 (W/'checks.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),'utf8')
assert all(x['exit_code']==0 for x in results)
