local UTIL  = require "illish.lib.util"
local TABLE = require "illish.lib.table"
local VEC   = require "illish.lib.vector"
local RAY   = require "illish.lib.ray"


local POS = {}


-- CONSTANTS --
  POS.INVALID_LVID = 4294967295

  POS.COVER = {0.3, 0.7, 0.9, 1.3, 1.5, 1.8}
  POS.COVER.SHOOT_LOW  = 0
  POS.COVER.PEEK_LOW   = POS.COVER[1]
  POS.COVER.SHOOT_MID  = POS.COVER[2]
  POS.COVER.PEEK_MID   = POS.COVER[3]
  POS.COVER.SHOOT_HIGH = POS.COVER[4]
  POS.COVER.PEEK_HIGH  = POS.COVER[5]
  POS.COVER.FULL       = POS.COVER[6]

  POS.AIM = {0.22, 0.94, 1.50}
  POS.AIM.LOW  = POS.AIM[1]
  POS.AIM.MID  = POS.AIM[2]
  POS.AIM.HIGH = POS.AIM[3]
--


-- CONVERT --
-- Bounds and vertex counts from this build's level.ai headers.
-- Let the engine evaluate finite positions on unknown maps.
do
  local byMap = {
    ["aver"] = {-500.149987787008, -500.149987787008, 500.149987787008, 500.149987787008, 1790762},
    ["az_radar"] = {-148.749993890524, -547.749963372946, 852.949975579977, 469.34999999404, 1746315},
    ["bar_stalker"] = {-2.4499998986721, -3.84999999403954, 115.84999999404, 118.649995416403, 3123},
    ["black_valley"] = {-296.450006097555, -285.249993890524, 315.349969476461, 351.749993890524, 650188},
    ["church"] = {174.65000000596, -192.150003045797, 375.550012201071, -31.8500122129917, 32920},
    ["collaider"] = {-40.9499984681606, -66.1499954164028, 182.34999999404, 64.0500045716763, 19431},
    ["collector22"] = {-299.950006097555, 271.250006109476, -80.1500152647495, 612.149987787008, 5414},
    ["deadlake"] = {-339.149987787008, -409.149987787008, 329.34999999404, 395.84999999404, 812492},
    ["digger_stash"] = {-25.5499988496304, -1.04999998211861, 13.6500011384487, 6.6500001847744, 154},
    ["fake_start"] = {-10.1500001847744, -10.1500001847744, 10.1500001847744, 10.1500001847744, 631},
    ["grimwood"] = {-306.950006097555, -306.950006097555, 352.450006097555, 318.849969476461, 570378},
    ["jupiter"] = {-456.749993890524, -502.950006097555, 501.549981683493, 498.749993890524, 1486320},
    ["jupiter_underground"] = {-60.550000756979, -243.249993890524, 85.7499938905239, 459.549981683493, 41001},
    ["k00_marsh"] = {-311.149987787008, -357.34999999404, 696.84999999404, 618.449975579977, 532432},
    ["k01_darkscape"] = {-637.34999999404, -643.649987787008, 634.549951165915, 676.550012201071, 1049091},
    ["k02_trucks_cemetery"] = {-379.749993890524, -412.649987787008, 379.749993890524, 465.149987787008, 909126},
    ["kanion"] = {168.349996954203, 311.849981695414, 591.149987787008, 633.149987787008, 38185},
    ["kasiani"] = {-544.949975579977, -710.84999999404, 699.650048822165, 724.84999999404, 2156578},
    ["kurchatov_37"] = {-238.34999999404, -207.549996942282, 248.149987787008, 253.750009149313, 206915},
    ["l01_escape"] = {-322.34999999404, -549.149987787008, 402.84999999404, 703.149987787008, 1002061},
    ["l02_garbage"] = {-353.149987787008, -403.549981683493, 359.449975579977, 304.150018304586, 407452},
    ["l03_agroprom"] = {-264.249993890524, -356.649987787008, 331.450006097555, 224.34999999404, 422724},
    ["l03u_agr_underground"] = {-17.1499992311001, -188.650003045797, 143.149987787008, 193.549996942282, 11608},
    ["l04_darkvalley"] = {-227.150003045797, -605.84999999404, 197.749978631735, 151.550012201071, 372057},
    ["l04u_labx18"] = {-50.050000756979, -37.4499984681606, 47.9499946534634, 78.7500015199184, 7605},
    ["l05_bar"] = {-311.149987787008, -502.249993890524, 418.250024408102, 383.950006097555, 133977},
    ["l06_rostok"] = {-365.049981683493, -369.249993890524, 97.6500183045864, 293.650018304586, 69913},
    ["l07_military"] = {-430.149987787008, -70.3499999940395, 185.149987787008, 467.949975579977, 387574},
    ["l08_yantar"] = {-261.450006097555, -401.450006097555, 286.64995726943, 99.0499816834927, 153746},
    ["l08u_brainlab"] = {-131.249993890524, -38.1499992311001, 152.249993890524, 18.550000756979, 8008},
    ["l09_deadcity"] = {-403.549981683493, -357.34999999404, 302.749993890524, 645.749963372946, 1356796},
    ["l10_limansk"] = {-77.3499999940395, -388.84999999404, 116.549996942282, 411.949975579977, 61559},
    ["l10_radar"] = {-38.1499992311001, -423.84999999404, 668.84999999404, 199.149987787008, 227348},
    ["l10_red_forest"] = {-208.949990838766, -468.649987787008, 332.84999999404, 190.750024408102, 164829},
    ["l10u_bunker"] = {-66.8499999940395, -89.9499984681606, 22.7500015199184, 59.1499954164028, 8821},
    ["l11_hospital"] = {-188.650003045797, -138.249993890524, 84.3499847352505, 869.750024408102, 65546},
    ["l11_pripyat"] = {-168.34999999404, -295.749993890524, 208.249993890524, 502.950006097555, 261774},
    ["l12_stancia"] = {-72.4499984681606, -747.949975579977, 1398.2500244081, 850.150048822165, 1676611},
    ["l12u_control_monolith"] = {-43.7499977052212, -43.7499977052212, 43.050000756979, 34.6499992311001, 4168},
    ["l12u_sarcofag"] = {-33.2499977052212, -32.550000756979, 75.9500060975552, 47.9499946534634, 11004},
    ["l13_generators"] = {-331.450006097555, -582.050012201071, 258.64995726943, 1.04995116591454, 435513},
    ["l13u_warlab"] = {-43.7499977052212, -68.2500015199184, 40.9500022828579, 58.4499984681606, 8557},
    ["l15u_pripyat_und"] = {-85.7500015199184, -54.9499984681606, 58.4499984681606, 54.2500015199184, 7272},
    ["la02_garbage"] = {-249.549996942282, -312.549981683493, 299.949975579977, 990.84999999404, 534608},
    ["la04_darkdolina"] = {-229.249993890524, -562.449975579977, 555.449975579977, 154.34999999404, 862624},
    ["la06_science_station"] = {-291.549981683493, -290.84999999404, 280.350030511618, 295.050012201071, 498087},
    ["la09_swamp"] = {-341.950006097555, -312.549981683493, 349.64995726943, 331.450006097555, 522580},
    ["la14_rostok_factory"] = {-220.84999999404, -206.84999999404, 266.34999999404, 225.749993890524, 229432},
    ["la17_outskirts"] = {-428.749993890524, -623.34999999404, 340.549981683493, 630.34999999404, 653716},
    ["la19_country"] = {-1460.54995116591, -493.149987787008, 1202.95009765029, 480.550012201071, 2934005},
    ["la22_forest"] = {-481.950006097555, -1023.05001220107, 500.849969476461, 1016.74996337295, 2256351},
    ["la23_oldroad"] = {-524.649987787008, -542.84999999404, 506.450036615133, 597.449975579977, 1598314},
    ["lab_audron"] = {-197.049996942282, -148.049996942282, 38.1500030457973, 37.4500060975552, 19333},
    ["labx11"] = {-36.7499977052212, -54.2499977052212, 35.3500038087368, 31.1499992311001, 8917},
    ["labx14"] = {-279.649987787008, -143.150003045797, 164.84999999404, 140.34998473525, 14622},
    ["labx2"] = {-201.249993890524, -101.84999999404, 78.7499938905239, 87.1500030457973, 6322},
    ["labx27"] = {-136.84999999404, -113.750001519918, 188.649987787008, 40.9499984681606, 18353},
    ["labx3"] = {-43.7499977052212, -43.7499977052212, 43.050000756979, 31.8500038087368, 3640},
    ["labx5"] = {-24.8499999940395, -159.249993890524, 125.650003045797, 62.6500030457973, 10015},
    ["labx6"] = {-38.8499999940395, -68.2500015199184, 40.9499984681606, 30.4499984681606, 7249},
    ["labx7"] = {-24.8499999940395, -159.249993890524, 125.650003045797, 62.6500030457973, 10015},
    ["labx8"] = {-116.549996942282, 54.2499984800816, -42.3499969542027, 118.650003045797, 6781},
    ["niichaz"] = {-242.549996942282, -218.749993890524, 157.150003045797, 180.950006097555, 285144},
    ["office"] = {-17.1499992311001, -25.5499988496304, 21.3499999940395, 19.2499996125698, 886},
    ["okrest"] = {-705.249963372946, -397.950006097555, 814.450036615133, 642.250024408102, 1702587},
    ["okrest_und_bar"] = {-2.4499998986721, -3.84999999403954, 120.750001519918, 124.250001519918, 3363},
    ["okrest_und_bunker"] = {-66.8499999940395, -89.9499984681606, 22.7500015199184, 59.1499954164028, 9831},
    ["okrest_und_fallstation"] = {-44.4499984681606, -19.2499996125698, 19.2500015199184, 82.9499984681606, 2062},
    ["okrest_und_lab_24"] = {-22.0499988496304, -17.1499992311001, 16.4500003755093, 54.2499977052212, 1258},
    ["okrest_und_mtrs"] = {-160.650003045797, -29.0499988496304, 117.949990838766, 45.8499999940395, 9655},
    ["poselok_ug"] = {-576.449975579977, -539.34999999404, 518.34999999404, 531.649926751852, 1577679},
    ["predbannik"] = {-715.749963372946, -365.749993890524, 242.550012201071, 576.449975579977, 1218450},
    ["pripyat"] = {-255.150003045797, -407.749993890524, 341.250024408102, 436.450006097555, 487255},
    ["promzona"] = {-467.950006097555, -396.549981683493, 537.250024408102, 503.650018304586, 893360},
    ["prostranstvenniy_puzir"] = {-108.84999999404, -90.6499954164028, 82.9499908387661, 79.4499984681606, 38377},
    ["puzir"] = {-250.249993890524, -250.249993890524, 249.549996942282, 249.549996942282, 377572},
    ["sad"] = {-453.249993890524, -425.950006097555, 499.450006097555, 463.049981683493, 716786},
    ["secret_forest"] = {-311.149987787008, -274.749993890524, 316.750024408102, 318.150018304586, 487057},
    ["station_digger"] = {43.0499977171421, 45.1500000059605, 120.749993890524, 134.749993890524, 2821},
    ["topi"] = {-614.949975579977, -178.150003045797, 695.449975579977, 931.349938958883, 1170786},
    ["vokzal"] = {-350.34999999404, -420.34999999404, 157.84999999404, 226.449975579977, 488971},
    ["way_in_zone"] = {-334.249993890524, -280.34999999404, 285.950006097555, 312.550012201071, 529114},
    ["y04_pole"] = {-481.950006097555, -614.949975579977, 427.349969476461, 446.250024408102, 300110},
    ["y05_anomles"] = {-880.249963372946, -785.050012201071, 551.950036615133, 1201.54995116591, 1708559},
    ["zaton"] = {-589.749963372946, -515.550012201071, 640.850061029196, 763.349938958883, 1851251},
  }
  function POS.inGraph(p)
    if not p then return false end
    local x,y,z = p.x,p.y,p.z
    if not (x and y and z and x > -math.huge and x < math.huge
      and y > -math.huge and y < math.huge and z > -math.huge and z < math.huge) then return false end
    local b = byMap[level.name()]
    return not b or (x >= b[1] and z >= b[2] and x < b[3] and z < b[4])
  end
  function POS.inRange(id)
    if type(id) ~= "number" or not (id >= 0 and id < 4294967295 and id % 1 == 0) then return false end
    local b = byMap[level.name()]
    return not b or id < b[5]
  end
end

  function POS.lvid(pos)
    if not POS.inGraph(pos) then return POS.INVALID_LVID end
    local vid = level.vertex_id(pos)
    return POS.inRange(vid) and vid or POS.INVALID_LVID
  end


  function POS.position(vid)
    return VEC.set(level.vertex_position(vid))
  end


  function POS.snap(pos)
    local vid = POS.lvid(pos)
    if vid == POS.INVALID_LVID then return nil, vid end
    return POS.position(vid), vid
  end
--


-- CLAIM LVID --
  function POS.claimLVID(npc, vid)
    POS.unclaimLVID(npc)
    db.used_level_vertex_ids[vid] = npc:id()
  end


  function POS.unclaimLVID(npc, vid)
    local used = db.used_level_vertex_ids

    if vid and used[vid] == npc:id() then
      used[vid] = nil
      return
    end

    for v, id in pairs(used) do
      if id == npc:id() then
        used[v] = nil
      end
    end
  end


  function POS.setLVID(npc, vid)
    POS.clearLVID(npc)
    POS.claimLVID(npc, vid)
    npc:set_dest_level_vertex_id(vid)
  end


  function POS.clearLVID(npc)
    POS.unclaimLVID(npc)
    npc:set_desired_position()
    npc:set_desired_direction()
    npc:set_path_type(game_object.level_path)
    npc:set_detail_path_type(move.line)
  end
--


-- VALIDATE LVID --
  function POS.isValidLVID(npc, vid)
    return npc and POS.inRange(vid)
      and npc:accessible(vid)
  end


  function POS.isUnclaimedLVID(npc, vid, space)
    space = space or 0.4

    if not POS.isValidLVID(npc, vid) then
      return false
    end

    if space > 0 then
      for v, id in pairs(db.used_level_vertex_ids) do
        if id ~= npc:id() then
          if v == vid or VEC.distance(POS.position(v), POS.position(vid)) < space then
            return false
          end
        end
      end
    end

    return true
  end


  function POS.isUnoccupiedLVID(npc, vid, space)
    local space = space or 0.8

    if not POS.isUnclaimedLVID(npc, vid, space) then
      return false
    end

    local pos = POS.position(vid)
    local unoccupied = true

    level.iterate_nearest(pos, space + 0.1, function(obj)
      if not IsStalker(obj) or obj:id() == npc:id() then
        return
      end

      local objPos = obj:position()
      local used = TABLE.keyof(db.used_level_vertex_ids, obj:id())

      if used and used ~= vid then
        objPos = POS.position(used)
      end

      if VEC.distance(pos, objPos) < space then
        unoccupied = false
        return true
      end
    end)

    return unoccupied
  end
--


-- GET LVID --
  function POS.bestOutsideLVID(npc, fromPos, pos, validator, spacing)
    spacing = spacing or 0.8

    local dirs      = 8
    local maxDist   = 8
    local baseAngle = 360 / dirs
    local baseDir   = VEC.direction(fromPos, pos)

    for dist = 0, maxDist, spacing do
      for i = 0, dirs - 1 do
        for f = -1, 1, 2 do
          local dir = VEC.rotate(baseDir, baseAngle * i * f)
          local vid = POS.lvid(VEC.offset(pos, dir, dist))

          if validator(npc, vid, spacing) then
            return vid
          end
        end
      end
    end

    return POS.INVALID_LVID
  end


  function POS.bestOutsideValidLVID(npc, fromPos, pos, spacing)
    return POS.bestOutsideLVID(npc, fromPos, pos, POS.isValidLVID, spacing)
  end


  function POS.bestOutsideUnclaimedLVID(npc, fromPos, pos, spacing)
    return POS.bestOutsideLVID(npc, fromPos, pos, POS.isUnclaimedLVID, spacing)
  end


  function POS.bestOutsideUnoccupiedLVID(npc, fromPos, pos, spacing)
    return POS.bestOutsideLVID(npc, fromPos, pos, POS.isUnoccupiedLVID, spacing)
  end


  function POS.bestInsideLVID(npc, fromPos, pos, validator, spacing)
    spacing = spacing or 1

    local castY    = 1.9
    local basePos  = VEC.set(fromPos):add(0, castY, 0)
    local baseDist = VEC.distance(basePos, pos)
    local baseDir  = VEC.direction(basePos, pos)
    baseDir.y = 0

    local castDist = RAY.distance(basePos, baseDir, baseDist)
    local dist = castDist

    while dist > 0 do
      local vid = POS.lvid(VEC.offset(basePos, baseDir, dist))

      if validator(npc, vid, spacing) then
        return vid
      end

      dist = dist - spacing
    end

    return POS.INVALID_LVID
  end


  function POS.bestInsideValidLVID(npc, fromPos, pos, spacing)
    return POS.bestInsideLVID(npc, fromPos, pos, POS.isValidLVID, spacing)
  end


  function POS.bestInsideUnclaimedLVID(npc, fromPos, pos, spacing)
    return POS.bestInsideLVID(npc, fromPos, pos, POS.isUnclaimedLVID, spacing)
  end


  function POS.bestInsideUnoccupiedLVID(npc, fromPos, pos, spacing)
    return POS.bestInsideLVID(npc, fromPos, pos, POS.isUnoccupiedLVID, spacing)
  end


  function POS.legacyLVID(npc, fromPos, pos, validator, spacing)
    spacing = spacing or 1

    local origin = POS.lvid(fromPos)
    if not POS.isValidLVID(npc, origin) or not POS.inGraph(pos) then return POS.INVALID_LVID end
    local dist = VEC.distance(fromPos, pos)
    local dir  = VEC.direction(fromPos, pos)

    while dist > 0 do
      local vid = level.vertex_in_direction(origin, dir, dist)

      if validator(npc, vid, spacing) then
        return vid
      end

      dist = dist - spacing
    end

    return POS.INVALID_LVID
  end


  function POS.legacyValidLVID(npc, fromPos, pos, spacing)
    return POS.legacyLVID(npc, fromPos, pos, POS.isValidLVID, spacing)
  end


  function POS.legacyUnclaimedLVID(npc, fromPos, pos, spacing)
    return POS.legacyLVID(npc, fromPos, pos, POS.isUnclaimedLVID, spacing)
  end


  function POS.legacyUnoccupiedLVID(npc, fromPos, pos, spacing)
    return POS.legacyLVID(npc, fromPos, pos, POS.isUnoccupiedLVID, spacing)
  end
--


-- POIs --
  function POS.nearbyCampfires(pos, radius)
    radius = radius or 32
    local fires = {}

    for id, binders in pairs(bind_campfire.campfires_all) do
      local dist = pos:distance_to(binders.object:position())

      if dist <= radius then
        fires[#fires + 1] = {
          id       = id,
          distance = dist,
          object   = binders.object,
          campfire = binders.campfire,
        }
      end
    end

    table.sort(fires, function(a, b)
      return a.distance < b.distance
    end)

    return fires
  end


  function POS.nearbyGrenades(pos, radius)
    radius = radius or 12
    local positions = {}
    local grenades  = {}

    level.iterate_nearest(pos, radius, function(thing)
      if IsGrenade(thing) and thing:name() == thing:section() then
        table.insert(positions, thing:position())
        table.insert(grenades, thing:id())
      end
    end)

    if #grenades > 0 then
      local avgPos = VEC.average(positions)
      return {
        avgPos   = avgPos,
        avgDir   = VEC.direction(pos, avgPos),
        avgDist  = VEC.distance(pos, avgPos),
        grenades = grenades,
      }
    end
  end


  function POS.assessSpace(pos, options)
    options = TABLE.merge({
      height    = 1.9,
      flags     = 15,
      distance  = 16,
      count     = 16,
      openDist  = 9.8,
      closeDist = 3.2,
    }, options)

    local castPos = VEC.set(pos):add(0, options.height, 0)
    local angle   = 360 / options.count
    local dir     = VEC.set(1, 0, 0)

    local distances = {}

    for i = 1, options.count do
      local castDir  = VEC.rotate(VEC.set(dir), -angle * (i - 1))
      local castDist = RAY.distance(castPos, castDir, options.distance, options.flags)
      distances[i]   = UTIL.round(castDist, 1)
    end

    table.sort(distances)
    local cullCount = UTIL.round(options.count / 10)

    for i = 1, cullCount do
      table.remove(distances, 1)
      table.remove(distances, #distances)
    end

    local avg = TABLE.average(distances)

    local type = avg >= options.openDist and "open"
      or avg >= options.closeDist and "enclosed"
      or "cramped"

    return type, avg
  end


  function POS.assessCover(coverPos, enemyPos, flags)
    local pos   = VEC.set(enemyPos):add(0, POS.AIM.HIGH, 0)
    local score = 0

    local __debug  = {}

    for index, height in ipairs(POS.COVER) do
      local epos = VEC.set(coverPos):add(0, height, 0)
      local dist = VEC.distance(pos, epos)
      local dir  = VEC.direction(pos, epos)
      local cast = RAY.distance(pos, dir, dist, flags)

      table.insert(__debug, {pos = pos, dir = dir, cast = cast})

      if math.floor(dist - cast) <= 0 then
        break
      end

      score = index
    end

    return score, __debug
  end


  function POS.sortByBestCover(vids, options)
    options = TABLE.merge({
      enemyPos = db.actor:position(),
      order    = nil,
    }, options)

    local scores = {}

    for i, vid in ipairs(vids) do
      local score = POS.assessCover(POS.position(vid), options.enemyPos)
      table.insert(scores, {score = score, vid = vid})
    end

    table.sort(scores, function(a, b)
      if options.order then
        local ia = TABLE.keyof(options.order, a.score)
        local ib = TABLE.keyof(options.order, b.score)

        if ia or ib then
          return (ib or #POS.COVER + 1) > (ia or #POS.COVER + 1)
        end
      end

      return b.score < a.score
    end)

    return scores
  end


  function POS.pickByBestCover(npc, points, options)
    options = TABLE.merge({
      findFn     = POS.bestOutsideUnclaimedLVID,
      enemyPos   = db.actor:position(),
      findFrom   = npc:position(),
      pickMethod = "random",
      minDist    = 0,
    }, options)

    local vids = {}

    for i, point in ipairs(points) do
      local vid = options.findFn(npc, options.findFrom, point)

      if POS.isValidLVID(npc, vid) and VEC.distance(POS.position(vid), options.enemyPos) >= options.minDist then
        table.insert(vids, vid)
      end
    end

    local all = POS.sortByBestCover(vids, {
      enemyPos = options.enemyPos,
      order    = options.order,
    })

    local best = TABLE.ipairscb(all, function(value)
      if value.score == all[1].score then
        return value
      end
    end)

    if not best then
      return
    end

    if options.pickMethod == "random" then
      best = TABLE.shuffle(best)
    end

    if options.pickMethod == "farthest" then
      best = TABLE.reverse(best)
    end

    return best[1]
  end


  function POS.getStrafePos(npc, options)
    options = TABLE.merge({
      findFn   = POS.legacyUnclaimedLVID,
      enemyPos = db.actor:position(),
      findFrom = npc:position(),
      range    = 10,
      distance = 8,
      spacing  = 1,
    }, options)

    local enemyDir = VEC.direction(options.findFrom, options.enemyPos)

    local dir1   = vec_rot(enemyDir, -90 + UTIL.randomRange(10))
    local dir2   = vec_rot(enemyDir,  90 + UTIL.randomRange(10))
    local pos1   = vec_offset(options.findFrom, dir1, options.distance)
    local pos2   = vec_offset(options.findFrom, dir2, options.distance)
    local vid1   = options.findFn(npc, options.findFrom, pos1, options.spacing)
    local vid2   = options.findFn(npc, options.findFrom, pos2, options.spacing)
    local valid1 = POS.isValidLVID(npc, vid1)
    local valid2 = POS.isValidLVID(npc, vid2)

    if not (valid1 or valid2) then
      return POS.INVALID_LVID
    end

    if not (valid1 and valid2) then
      return valid1 and vid1 or vid2
    end

    return vec_dist(options.findFrom, lvpos(vid2)) > vec_dist(options.findFrom, lvpos(vid1))
      and vid2
      or  vid1
  end


  function POS.legacySafeCover(npc, options)
    options = TABLE.merge({
      findFn   = POS.bestOutsideUnoccupiedLVID,
      findFrom = npc:position(),
      position = npc:position(),
      radius   = 32,
      distance = 1,
      spacing  = 1,
    }, options)

    local cover = npc:safe_cover(options.position, options.radius, options.distance)

    if not cover then
      return POS.INVALID_LVID
    end

    return options.findFn(npc, options.findFrom, cover:position(), options.spacing)
  end


  function POS.legacyBestCover(npc, options)
    options = TABLE.merge({
      findFn   = POS.bestOutsideUnoccupiedLVID,
      enemyPos = db.actor:position(),
      findFrom = npc:position(),
      spacing  = 1,
    }, options)

    local cover = npc:find_best_cover(options.enemyPos)

    if not cover then
      return POS.INVALID_LVID
    end

    return options.findFn(npc, options.findFrom, cover:position(), options.spacing)
  end


  function POS.legacyCover(npc, options)
    options = TABLE.merge({
      findFn       = POS.bestOutsideUnoccupiedLVID,
      enemyPos     = db.actor:position(),
      findFrom     = npc:position(),
      position     = npc:position(),
      radius       = 8,
      maxRadius    = 32,
      spacing      = 1,
      minEnemyDist = 1,
      maxEnemyDist = 128,
    }, options)

    local radius = options.radius

    while true do
      local cover = npc:best_cover(options.position, options.enemyPos, radius, options.minEnemyDist, options.maxEnemyDist)

      if cover then
        return options.findFn(npc, options.findFrom, cover:position(), options.spacing)
      end
      if radius >= options.maxRadius then
        break
      end

      radius = math.min(radius + math.min(options.radius, 4), options.maxRadius)
    end

    return POS.INVALID_LVID
  end
--


return POS
