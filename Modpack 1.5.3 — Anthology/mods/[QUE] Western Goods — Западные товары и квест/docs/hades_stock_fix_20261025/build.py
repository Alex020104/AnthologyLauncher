from pathlib import Path
import re,difflib,shutil
W=Path(__file__).parent;B=W/'baseline/gamedata';O=W/'payload/gamedata';(O/'scripts').mkdir(parents=True,exist_ok=True)
rel='configs/items/trade/trade_western_goods_trader.ltx'
raw=(B/rel).read_bytes()
conditions=[]
for act,tier,last in [(3,4,4),(2,3,2),(1,2,3)]:
 for info in [f'western_goods_act_{act}_finished',f'western_goods_act_{act}_task_{last}_finished']:
  conditions.append('{+'+info+'} supplies_'+str(tier))
value=', '.join(conditions+['supplies_1'])
new,count=re.subn(rb'(?m)^(buy_supplies\s*=\s*)[^\r\n]+',lambda m:m[1]+value.encode('ascii'),raw)
assert count==1 and b'[supplies_4]:supplies_3'in new
(O/rel).parent.mkdir(parents=True,exist_ok=True);(O/rel).write_bytes(new)
(W/'trade_profile.diff').write_text(''.join(difflib.unified_diff(raw.decode('utf8').splitlines(True),new.decode('utf8').splitlines(True),fromfile='before/'+rel,tofile='after/'+rel)),'utf8')
rel='scripts/western_goods_trade_eur_usd.script';raw=(B/rel).read_bytes();text=raw.decode('utf8').replace('\r','')
newline='\r\r\n'if b'\r\r\n'in raw else'\r\n'if b'\r\n'in raw else'\n'
assert text.replace('\n',newline).encode('utf8')==raw,'Mixed newline layout: use byte-preserving replacements'
old='''function trade_manager_update(npc, force_refresh)
    local flags = { result = false }
    SendScriptCallback("western_goods_trade_eur_usd_on_trader_autoinject",npc,flags)
    if this.is_eur_usd_trader(npc) and not flags.result then
        trader_autoinject.TraderUpdate(npc, force_refresh)
    else
        western_goods_monkey_patches.trade_manager_update(npc, force_refresh)
    end
end'''
new='''local STOCK_REVISION = 1
local HADES_TRADE = "items\\\\trade\\\\trade_western_goods_trader.ltx"

local function prepare_hades_stock(npc, force_refresh)
    if not npc or not db or not db.actor or npc:section()~="stalker_western_goods_trader" then return force_refresh end
    if not npc:alive() then return force_refresh end
    local profile=trade_manager.get_trade_profile(npc:id())
    if type(profile)~="table" or type(profile.cfg_ltx)~="string" then return force_refresh end
    if string.lower(profile.cfg_ltx):gsub("/","\\\\")~=HADES_TRADE then return force_refresh end
    local config=trade_manager.get_trade_cfg(profile.cfg_ltx)
    if not config then return force_refresh end
    local expression=config:r_string_ex("trader","buy_supplies")
    if not expression then return force_refresh end
    local list=xr_logic.parse_condlist(npc,"trader","buy_supplies",expression)
    local wanted=list and xr_logic.pick_section_from_condlist(db.actor,npc,list)
    if type(wanted)~="string" or not string.match(wanted,"^supplies_%d+$") or not config:section_exist(wanted) then return force_refresh end
    local migrate=wanted~="supplies_1" and profile.wg_hades_stock_revision~=STOCK_REVISION
    if profile.current_buy_supplies~=wanted or migrate then
        -- Invalidate the saved timer once, including legacy dates in the future.
        profile.resupply_time=nil
        return true,profile,wanted
    end
    return force_refresh
end

function trade_manager_update(npc, force_refresh)
    local profile,wanted
    force_refresh,profile,wanted=prepare_hades_stock(npc,force_refresh)
    local flags = { result = false }
    SendScriptCallback("western_goods_trade_eur_usd_on_trader_autoinject",npc,flags)
    if this.is_eur_usd_trader(npc) and not flags.result then
        trader_autoinject.TraderUpdate(npc, force_refresh)
    else
        western_goods_monkey_patches.trade_manager_update(npc, force_refresh)
    end
    if profile and trade_manager.get_trade_profile(npc:id())==profile and profile.current_buy_supplies==wanted then
        -- The native trade profile is already serialized; store only a revision.
        profile.wg_hades_stock_revision=STOCK_REVISION
    end
end'''
assert text.count(old)==1
changed=text.replace(old,new,1)
needle='    if not this.is_eur_usd_trader(npc) then return end\n    if hide_hud_inventory() then'
assert changed.count(needle)==1
changed=changed.replace(needle,'    if not this.is_eur_usd_trader(npc) then return end\n    if npc:section()=="stalker_western_goods_trader" then this.trade_manager_update(npc) end\n    if hide_hud_inventory() then',1)
(O/rel).write_bytes(changed.replace('\n',newline).encode('utf8'))
(W/'trade_restock.diff').write_text(''.join(difflib.unified_diff(text.splitlines(True),changed.splitlines(True),fromfile='before/'+rel,tofile='after/'+rel)),'utf8')
shutil.copytree(B,W/'combined/gamedata',dirs_exist_ok=True);shutil.copytree(O,W/'combined/gamedata',dirs_exist_ok=True)
print('Prepared ascending quest tiers and a one-time native-profile migration inside the existing WG trade update')
