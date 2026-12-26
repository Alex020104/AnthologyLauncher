from pathlib import Path
import re,shutil,difflib
W=Path(__file__).parent;B=W/'baseline/gamedata';O=W/'payload/gamedata';(O/'scripts').mkdir(parents=True,exist_ok=True)
rel='configs/items/trade/trade_western_goods_trader.ltx';raw=(B/rel).read_bytes()
conditions=[]
for act,tier,count in [(3,4,4),(2,3,2),(1,2,3)]:
 for info in [f'western_goods_act_{act}_finished']+[f'western_goods_act_{act}_task_{task}_finished'for task in range(1,count+1)]:
  conditions.append('{+'+info+'} supplies_'+str(tier))
value=', '.join(conditions+['supplies_1'])
new,n=re.subn(rb'(?m)^(buy_supplies\s*=\s*)[^\r\n]+',lambda m:m[1]+value.encode('ascii'),raw);assert n==1
(O/rel).parent.mkdir(parents=True,exist_ok=True);(O/rel).write_bytes(new)
(W/'trade_profile_v2.diff').write_text(''.join(difflib.unified_diff(raw.decode('utf8').splitlines(True),new.decode('utf8').splitlines(True),fromfile='v1/'+rel,tofile='v2/'+rel)),'utf8')
rel='scripts/western_goods_trade_eur_usd.script';raw=(B/rel).read_bytes();old=raw.decode('utf8').replace('\r','');s=old
assert old.replace('\n','\r\n').encode('utf8')==raw
replacements=[
 ('local STOCK_REVISION = 1','local STOCK_REVISION = 2'),
 ('    return force_refresh\nend\n\nfunction trade_manager_update', '    return force_refresh,nil,wanted\nend\n\nfunction trade_manager_update'),
 ('    force_refresh,profile,wanted=prepare_hades_stock(npc,force_refresh)\n    local flags',
  '    force_refresh,profile,wanted=prepare_hades_stock(npc,force_refresh)\n    local previous=profile and profile.current_buy_supplies\n    local flags'),
 ('        profile.wg_hades_stock_revision=STOCK_REVISION',
  '''        profile.wg_hades_stock_revision=STOCK_REVISION
        printf("[WG_HADES_STOCK_V2] refreshed id=%s %s -> %s revision=%s",tostring(npc:id()),tostring(previous),tostring(wanted),tostring(STOCK_REVISION))''')
]
for a,b in replacements:assert s.count(a)==1,(a,s.count(a));s=s.replace(a,b,1)
s+='''

-- Native NPC updates also cover ordinary trading and already-completed saves.
local stock_world_ready=false
local function sync_hades_stock(npc,st)
    if not stock_world_ready or not npc or not st or not db or not db.actor or npc:section()~="stalker_western_goods_trader" then return end
    if not npc:alive() then return end
    local now=time_global()
    if now<(st.wg_hades_next_stock_check_v2 or 0) then return end
    st.wg_hades_next_stock_check_v2=now+1000
    local gui=ui_inventory and ui_inventory.GUI
    -- Native replenishment replaces inventory; wait until its UI is closed.
    if gui and gui:IsShown() then return end
    local _,pending,wanted=prepare_hades_stock(npc,false)
    if pending then this.trade_manager_update(npc,true) end
    local profile=trade_manager.get_trade_profile(npc:id())
    local key=profile and table.concat({tostring(profile.cfg_ltx),tostring(wanted),tostring(profile.current_buy_supplies),tostring(profile.wg_hades_stock_revision)},"|") or "waiting-profile"
    if st.wg_hades_stock_diagnostic_v2~=key then
        st.wg_hades_stock_diagnostic_v2=key
        printf("[WG_HADES_STOCK_V2] status id=%s %s",tostring(npc:id()),key)
    end
end

local function first_stock_check()
    stock_world_ready=db and db.actor and true or false
    if not db or not db.actor or not db.storage or not level or type(get_story_object_id)~="function" then return end
    local id=get_story_object_id("stalker_western_goods_trader")
    local npc=id and level.object_by_id(id)
    if npc then sync_hades_stock(npc,db.storage[id]) end
end

function on_game_start()
    RegisterScriptCallback("actor_on_first_update",first_stock_check)
    RegisterScriptCallback("npc_on_update",sync_hades_stock)
    RegisterScriptCallback("load_state",function()stock_world_ready=false end)
    RegisterScriptCallback("actor_on_net_destroy",function()stock_world_ready=false end)
    printf("[WG_HADES_STOCK_V2] direct NPC stock synchronization registered")
end
'''
(O/rel).write_bytes(s.replace('\n','\r\n').encode('utf8'))
(W/'trade_restock_v2.diff').write_text(''.join(difflib.unified_diff(old.splitlines(True),s.splitlines(True),fromfile='v1/'+rel,tofile='v2/'+rel)),'utf8')
shutil.copytree(B,W/'combined/gamedata',dirs_exist_ok=True);shutil.copytree(O,W/'combined/gamedata',dirs_exist_ok=True)
print('Prepared completed-task gating and direct bounded NPC synchronization, revision 2')
