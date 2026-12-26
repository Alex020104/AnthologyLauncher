local scripts,configs,refs,before=assert(arg[1]),assert(arg[2]),assert(arg[3]),assert(arg[4])
local function module(file)
 local e=setmetatable({},{__index=_G});e.this=e
 local f=assert(loadfile(file));setfenv(f,e);f();return e
end
local function clone(t)
 if type(t)~='table'then assert(t==nil or type(t)=='string'or type(t)=='number'or type(t)=='boolean','non-serializable native profile');return t end
 local r={};for k,v in pairs(t)do r[clone(k)]=clone(v)end;return r
end
function string.trim(s)return s:match('^%s*(.-)%s*$')end
function printf()end
function printe(...)error(table.concat({...},' '))end
function callstack()end
function AddScriptCallback()end
function RegisterScriptCallback()end
function empty_table()return{}end
local now,infos=10000,{}
function time_global()return now*1000 end
game={CTime=function()return {
 set=function(self,Y,M,D,h,m,s,ms)self.t=Y end,
 get=function(self)return self.t,1,1,0,0,0,0 end,
 diffSec=function(self,other)return self.t-other.t end}end}
function game.get_game_time()local t=game.CTime();t.t=now;return t end
function alife()return{has_info=function(_,id,k)return infos[k]==true end}end
db={actor={has_info=function(_,k)return infos[k]==true end}}
AC_ID=0;xr_conditions={check_npc_mechanic=function()return false end};xr_effects={}
alife_storage_manager={get_state=function()return{}end}
game_difficulties={get_eco_factor=function(k)if k=='restock'then return 24 end;return 1 end}
western_goods_utils={dbg_printf=function()end,level_object_by_id=function()end}
local allow_injection=false
function SendScriptCallback(name,n,flags)if name=='western_goods_trade_eur_usd_on_trader_autoinject'then flags.result=allow_injection end end
function IsStalker(n)return n and n.human end
function hide_hud_inventory()return true end
local PATH='items\\trade\\trade_western_goods_trader.ltx'
local function config(path)
 local sections,active={},nil
 for line in io.lines(path)do
  local name=line:match('^%[([^%]]+)%]')
  if name then active=name;sections[name]={}
  elseif active then
   local k,v=line:match('^([%w_]+)%s*=%s*(.-)%s*$')
   if k then sections[active][k]=v:gsub('%s*;.*$','')end
  end
 end
 return {r_string_ex=function(_,s,k)return sections[s]and sections[s][k]end,
 section_exist=function(_,s)return sections[s]~=nil end}
end
local function npc(id,section,currency)
 local n={human=true,stocks={},rests=0,opens=0,id=function()return id end,section=function()return section end,
  name=function()return section end,alive=function()return true end,
  character_dialogs=function()return currency and{'western_goods_trade_eur_usd'}or{}end,
  start_trade=function(self)self.opens=self.opens+1 end}
 for _,k in ipairs({'buy_condition','sell_condition','buy_item_condition_factor','buy_item_exponent','sell_item_exponent'})do n[k]=function()end end
 function n:buy_supplies(c,s)assert(c:section_exist(s),'Native purchase list section exists');self.rests=self.rests+1;self.stocks[#self.stocks+1]=s end
 return n
end
local function setup(fixed)
 local source=fixed and scripts or before..'/scripts'
 local cfg=config((fixed and configs or before..'/configs')..'/'..PATH:gsub('\\','/'))
 ini_file=function()return cfg end
 xr_logic=module(refs..'/xr_logic.script')
 trade_manager=module(refs..'/trade_manager.script')
 local native=trade_manager.update
 trader_autoinject={TraderUpdate=native}
 western_goods_monkey_patches={trade_manager_update=native}
 local wg=module(source..'/western_goods_trade_eur_usd.script');trade_manager.update=wg.trade_manager_update
 local hades=npc(42,'stalker_western_goods_trader',true)
 trade_manager.trade_init(hades,PATH)
 return wg,hades,cfg
end
-- Reproduce both reported failures using the exact original WG/native sources.
infos={western_goods_act_3_finished=true,western_goods_act_2_finished=true,western_goods_act_1_finished=true}
local old,h=setup(false)
local saved={trade_manager={[42]={cfg_ltx=PATH,current_buy_supplies='supplies_1',resupply_time={Y=now,M=1,D=1,h=0,m=0,s=0,ms=0}}}}
trade_manager.trade_load(clone(saved));old.trade_manager_update(h)
assert(h.rests==0 and trade_manager.get_trade_profile(42,'current_buy_supplies')=='supplies_1','Original code leaves completed quests waiting for the restock timer')
now=now+86401;old.trade_manager_update(h)
assert(h.stocks[1]=='supplies_3','Original profile cannot select configured supplies_4 after Act 3')
-- A fully completed old save updates immediately, including a timer in the future.
local fixed,n=setup(true);saved.trade_manager[42].resupply_time.Y=now+50000
trade_manager.trade_load(clone(saved));fixed.start_trade(n,db.actor)
assert(n.rests==1 and n.stocks[1]=='supplies_4'and n.opens==1)
assert(trade_manager.get_trade_profile(42,'wg_hades_stock_revision')==1)
for i=1,20 do fixed.trade_manager_update(n);fixed.start_trade(n,db.actor)end
assert(n.rests==1,'Talking/trading repeatedly cannot refill stock')
local data={};trade_manager.trade_save(data);data=clone(data)
trade_manager.trade_load(data);trade_manager.trade_init(n,PATH);fixed.start_trade(n,db.actor)
assert(n.rests==1,'Migration remains applied after a real native profile save/load')
-- Progression while a conversation stays open: each new act unlocks one tier.
infos={};local wg,t=setup(true);wg.start_trade(t,db.actor)
assert(t.stocks[1]=='supplies_1')
for act=1,3 do
 infos['western_goods_act_'..act..'_finished']=true
 wg.start_trade(t,db.actor);assert(t.rests==act+1 and t.stocks[#t.stocks]=='supplies_'..(act+1))
 wg.start_trade(t,db.actor);assert(t.rests==act+1,'One refill per newly unlocked tier')
end
-- Terminal-task flags in older versions suffice without altering any quest state.
for act,last in ipairs({3,2,4})do
 infos={['western_goods_act_'..act..'_task_'..last..'_finished']=true}
 local w,q=setup(true);w.trade_manager_update(q)
 assert(q.stocks[1]=='supplies_'..(act+1))
 local count=0;for _ in pairs(infos)do count=count+1 end;assert(count==1,'No quest replay/reward or info flag mutation')
end
-- Even an already matching stale profile is refreshed once on an old completion.
infos={western_goods_act_1_finished=true};local w,q=setup(true)
trade_manager.trade_load({trade_manager={[42]={cfg_ltx=PATH,current_buy_supplies='supplies_2',resupply_time={Y=now,M=1,D=1,h=0,m=0,s=0,ms=0}}}})
w.trade_manager_update(q);w.trade_manager_update(q);assert(q.rests==1 and q.stocks[1]=='supplies_2')
-- Normal replenishment and callback routing are preserved.
now=now+86401;w.trade_manager_update(q);assert(q.rests==2,'Normal daily stock continues')
allow_injection=true
infos.western_goods_act_2_finished=true;w.trade_manager_update(q)
assert(q.rests==3 and q.stocks[3]=='supplies_3');allow_injection=false
-- No forced restock for other merchants, other profiles, dead NPCs or missing actor.
local other=npc(99,'other_western_trader',true);trade_manager.trade_init(other,PATH)
trade_manager.update(other);local p=trade_manager.get_trade_profile(99);p.resupply_time={Y=now,M=1,D=1,h=0,m=0,s=0,ms=0}
trade_manager.update(other);assert(other.rests==1 and not p.wg_hades_stock_revision)
local uninit=npc(77,'stalker_western_goods_trader',true);w.trade_manager_update(uninit);assert(uninit.rests==0)
local actor=db.actor;db.actor=nil
-- Preserve caller behavior while isolating the helper from native world-ready code.
local target=trader_autoinject.TraderUpdate;trader_autoinject.TraderUpdate=function()end
w.trade_manager_update(q);db.actor=actor;trader_autoinject.TraderUpdate=target
-- A failed native refresh must not mark a migration complete or hide its error.
infos={western_goods_act_3_finished=true};local a,b=setup(true)
local purchase=b.buy_supplies;b.buy_supplies=function()error('native purchase unavailable')end
assert(not pcall(a.trade_manager_update,b));assert(not trade_manager.get_trade_profile(42,'wg_hades_stock_revision'))
b.buy_supplies=purchase;a.trade_manager_update(b);assert(b.rests==1 and b.stocks[1]=='supplies_4')
print('PASS exact original failures reproduced; actual native condlists and trade manager; Acts 1/2/3; old completed saves and future timers; same-conversation unlock; one-time profile migration; save/load; daily restock; callback routing; unrelated traders; missing profile/actor; native failure retry without suppression')
