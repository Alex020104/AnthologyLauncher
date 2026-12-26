from pathlib import Path
import subprocess,json,sys
sys.stdout.reconfigure(encoding='utf8');W=Path(__file__).parent
L='C:/Program Files (x86)/Lua/5.1/lua.exe'
commands=[
 ('Lua 5.1 syntax',[sys.executable,'X:/OpenAI/anomaly-codex-main/.skills/stalker-modding/scripts/luac_tool.py','check',str(W/'payload/gamedata/scripts')]),
 ('Native trader regression and completed-save migration',[L,str(W/'test_stock.lua'),str(W/'combined/gamedata/scripts'),str(W/'combined/gamedata/configs'),str(W/'refs/scripts'),str(W/'baseline/gamedata')]),
]
results=[]
for name,command in commands:
 r=subprocess.run(command,capture_output=True,encoding='utf8',errors='replace')
 results.append({'name':name,'command':command,'exit_code':r.returncode,'stdout':r.stdout,'stderr':r.stderr})
 print(name+': '+('PASS'if not r.returncode else'FAIL'),flush=True)
 print(r.stdout+r.stderr,flush=True)
 (W/'checks.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),'utf8')
assert all(r['exit_code']==0 for r in results)
