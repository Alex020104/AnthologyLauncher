from pathlib import Path
import json
W=Path(__file__).parent
report=json.loads((W/'state_report.json').read_text('utf8'))
def lua(v):
 if v is None:return 'nil'
 if isinstance(v,bool):return 'true'if v else'false'
 if isinstance(v,str):return json.dumps(v,ensure_ascii=True)
 if isinstance(v,(int,float)):return str(v)
 if isinstance(v,list):return '{'+','.join(lua(x)for x in v)+'}'
 return '{'+','.join('['+lua(k)+']='+lua(x)for k,x in v.items())+'}'
cases=[]
for name,row in report.items():
 for id,profile in row.get('trade_manager',{}).items():
  cases.append({'id':int(float(id)),'profile':profile,'infos':{k:True for k in row['wg_world_info_strings']}})
assert len(cases)==2
(W/'saved_profiles.lua').write_text('return '+lua(cases)+'\n','utf8')
s=(W.parent/'wg_hades_20261025/test_stock.lua').read_text('utf8')
s=s.replace("function RegisterScriptCallback()end","local callbacks={}\nfunction RegisterScriptCallback(k,f)callbacks[k]=f end")
s=s.replace("db={actor={has_info=function(_,k)return infos[k]==true end}}", "db={actor={has_info=function(_,k)return infos[k]==true end},storage={}}")
s=s.replace("local function setup(fixed)","local function setup(fixed,id,currency)\n callbacks={};db.storage={}")
s=s.replace("local hades=npc(42,'stalker_western_goods_trader',true)","local hades=npc(id or 42,'stalker_western_goods_trader',currency~=false)\n db.storage[hades:id()]={}\n get_story_object_id=function()return hades:id()end\n level={object_by_id=function(i)if i==hades:id()then return hades end end}")
s=s.replace("get_trade_profile(42,'wg_hades_stock_revision')==1", "get_trade_profile(42,'wg_hades_stock_revision')==2")
s+='''

-- Original save profiles are used unchanged; only the engine objects are doubles.
local cases=assert(loadfile(arg[5]))()
for _,case in ipairs(cases)do
 infos=clone(case.infos)
 local fixed_scripts,fixed_configs=scripts,configs
 scripts=arg[6]..'/scripts';configs=arg[6]..'/configs'
 local previous,prior_npc=setup(true,case.id,false)
 trade_manager.trade_load({trade_manager={[case.id]=clone(case.profile)}})
 previous.trade_manager_update(prior_npc)
 assert(trade_manager.get_trade_profile(case.id,'current_buy_supplies')=='supplies_1','The actual v1 patch misses completed first-delivery saves')
 scripts,configs=fixed_scripts,fixed_configs
 local w,q=setup(true,case.id,false)
 trade_manager.trade_load({trade_manager={[case.id]=clone(case.profile)}})
 local identity=q:id()
 function get_story_object_id(key)assert(key=='stalker_western_goods_trader');return identity end
 level={object_by_id=function(id)if id==identity then return q end end}
 -- The stock sync must work even if another addon replaced the usual update.
 trade_manager.update=function()error('overridden manager path must not be required')end
 w.on_game_start();callbacks.actor_on_first_update()
 assert(q.rests==1 and q.stocks[1]=='supplies_2','Actual completed first-delivery save upgrades before any trade/dialog')
 assert(trade_manager.get_trade_profile(identity,'wg_hades_stock_revision')==2)
 for i=1,100 do callbacks.npc_on_update(q,db.storage[identity])end
 assert(q.rests==1,'Bounded native NPC observer does not duplicate stock')
 local saved={};trade_manager.trade_save(saved);trade_manager.trade_load(clone(saved));db.storage[identity]={}
 callbacks.actor_on_first_update();assert(q.rests==1,'Actual old profile migration stays applied after native save/load')
end

-- Every completed task in a chapter selects that chapter's unlocked stock.
for act,last in ipairs({3,2,4})do
 for task=1,last do
  infos={['western_goods_act_'..act..'_task_'..task..'_finished']=true}
  local w,q=setup(true);w.trade_manager_update(q)
  assert(q.stocks[1]=='supplies_'..(act+1))
 end
end

-- Active/ready/failed flags alone never unlock quest rewards.
for _,suffix in ipairs({'active','ready_finished','failed'})do
 infos={['western_goods_act_1_task_1_'..suffix]=true}
 local w,q=setup(true);w.trade_manager_update(q);assert(q.stocks[1]=='supplies_1')
end

-- Never replace the inventory behind an open trade cart.
infos={western_goods_act_1_task_1_finished=true};local w,q=setup(true)
trade_manager.trade_load({trade_manager={[42]={cfg_ltx=PATH,current_buy_supplies='supplies_1',resupply_time={Y=now,M=1,D=1,h=0,m=0,s=0,ms=0}}}})
ui_inventory={GUI={mode='trade',IsShown=function()return true end}}
local timer=trade_manager.get_trade_profile(42,'resupply_time')
w.on_game_start();callbacks.actor_on_first_update();callbacks.npc_on_update(q,db.storage[42])
assert(q.rests==0 and trade_manager.get_trade_profile(42,'resupply_time')==timer)
ui_inventory.GUI.IsShown=function()return false end;now=now+2
callbacks.npc_on_update(q,db.storage[42]);assert(q.rests==1 and q.stocks[1]=='supplies_2')
ui_inventory=nil

-- A trader coming online before trade initialization retries safely.
infos={western_goods_act_2_task_1_finished=true};local w,q=setup(true)
trade_manager.trade_load({trade_manager={}})
w.on_game_start();callbacks.npc_on_update(q,db.storage[42]);assert(q.rests==0,'No world work before actor first update');callbacks.actor_on_first_update();assert(q.rests==0)
trade_manager.trade_init(q,PATH);now=now+2;callbacks.npc_on_update(q,db.storage[42])
assert(q.rests==1 and q.stocks[1]=='supplies_3')
callbacks.actor_on_net_destroy();now=now+2;callbacks.npc_on_update(q,db.storage[42]);assert(q.rests==1,'No stock work after actor unload')
q.alive=function()return false end;now=now+2;callbacks.npc_on_update(q,db.storage[42]);assert(q.rests==1)
print('PASS two real saved profiles: completed first delivery -> tier 2 without currency dialog/manager override; all nine task flags; active/ready/failed excluded; open-cart safety; late profile retry; native save/load; bounded callbacks')
'''
(W/'test_stock_v2.lua').write_text(s,'utf8')
print('Prepared exact saved profiles and direct NPC integration tests')
