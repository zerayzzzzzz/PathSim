-- ============================================================
-- PathSim 教学 Demo 2：纯 Lua 脚本算法（A*）
-- ------------------------------------------------------------
-- 这个文件演示：
--   1. 注册脚本算法到 AlgorithmMod；
--   2. 在 Lua 里自己实现四方向 A*；
--   3. 把路径、探索节点、统计结果提交给 PathSim；
--   4. 用 Lua ABE 画出地图、探索区域和路径。
--
-- 与脚本算法的关系：
--   脚本地图本身是 MAP_SCRIPT 占位类型，引擎不提供它的网格数据；
--   算法脚本运行在同一个 Lua 工作线程里，不能直接读另一个脚本的局部变量。
--   所以本文件复制了一份与 script_map.lua 相同的布局，用来独立计算和绘制。
--   另外，脚本算法不是调用 sim.alg.run 让引擎替它算：
--   这里由脚本自己完成 A*，再用 path_script/explored_script 把结果提交给 UI。
--
-- 运行方式：
--   创建 DemoScriptGrid（mask 7），选择 DemoScriptAStar（mask 11），
--   打开 script_algorithm.lua 后运行，或在地图/算法窗口点运行。
-- ============================================================

-- 算法名必须和 almod.json 中的 name 一致。
local ALG_NAME = "DemoScriptAStar"
-- 算法脚本的相对路径。
local SELF = "projects/demo/script_algorithm.lua"

-- 1) 注册到 AlgorithmMod。
--    {7} 表示只适配地图掩码 mask=7，也就是 DemoScriptGrid。
--    工程里已经预置了同一项；重复运行只会更新说明，不会新增重复算法。
sim.alg.writeIntoList(ALG_NAME, "Lua A* for DemoScriptGrid; draws map, explored cells, path and stats", {7}, SELF)

-- 2) 与 script_map.lua 相同的布局。
--    修改网格/墙体/起终点时，记得同步修改 script_map.lua、本文件、script_entity.lua。
local W, H = 12, 10
local OX, OZ = -6, -5
local START_X, START_Z = 1, 1
local GOAL_X, GOAL_Z = 10, 8
local WALLS = {
  {4,1},{4,2},{4,3},{4,5},{4,6},{4,7},
  {7,2},{7,3},{7,4},{7,5},{7,7},{7,8},
  {2,5},{3,5},{9,3},{9,4}
}
local wall = {}
for i = 1, #WALLS do wall[WALLS[i][1] * 100 + WALLS[i][2]] = true end

-- 判断 (x,z) 是否可走：在地图范围内，并且不是墙。
local function is_walk(x, z)
  return x >= 0 and x < W and z >= 0 and z < H and not wall[x * 100 + z]
end
-- 用整数当“节点键”。x 最大 11，所以 x*1000+z 不会冲突。
local function key(x, z) return x * 1000 + z end
-- A* 的启发函数：四方向移动用曼哈顿距离即可。
local function heuristic(x, z) return math.abs(x - GOAL_X) + math.abs(z - GOAL_Z) end

-- 3) A* 的数据结构。
--    open：待扩展节点数组；教学版用线性扫描选最小 f 值。
--    gscore：起点到节点的已知最短代价。
--    fromx/fromz：记录每个节点的前驱，用于最后回溯路径。
--    closed：已经扩展过的节点，避免重复。
--    explored：按扩展顺序保存节点，后面用来画探索区域。
local open = { {x = START_X, z = START_Z, f = heuristic(START_X, START_Z)} }
local gscore = { [key(START_X, START_Z)] = 0.0 }
local fromx, fromz = {}, {}
local closed, explored = {}, {}
local found = false
local dirs = { {1,0}, {-1,0}, {0,1}, {0,-1} }

while #open > 0 do
  -- 找出 f = g + h 最小的节点；真实项目可以换成二叉堆/优先队列。
  local bi = 1
  for i = 2, #open do if open[i].f < open[bi].f then bi = i end end

  -- 从 open 中删除当前节点：用最后一个元素填补当前槽位，再删除末尾。
  local cur = open[bi]
  open[bi] = open[#open]
  open[#open] = nil

  local ck = key(cur.x, cur.z)
  if not closed[ck] then
    closed[ck] = true
    explored[#explored + 1] = {x = cur.x, z = cur.z}

    -- 到达终点就可以停止扩展。
    if cur.x == GOAL_X and cur.z == GOAL_Z then found = true; break end

    -- 向四个方向扩展。
    for d = 1, 4 do
      local nx = cur.x + dirs[d][1]
      local nz = cur.z + dirs[d][2]
      if is_walk(nx, nz) then
        local nk = key(nx, nz)
        if not closed[nk] then
          -- 本 demo 每走一步的代价都是 1。
          local ng = (gscore[ck] or 0.0) + 1.0
          if (not gscore[nk]) or ng < gscore[nk] then
            gscore[nk] = ng
            -- 记录前驱；最后从终点一路反查到起点。
            fromx[nk] = cur.x
            fromz[nk] = cur.z
            open[#open + 1] = {x = nx, z = nz, f = ng + heuristic(nx, nz)}
          end
        end
      end
    end
  end
end

-- 4) 回溯路径。
--    fromx/fromz 记录的是“从终点往起点”的前驱；
--    倒序拼接后需要再反转一次，得到“起点 -> 终点”。
local path = {}
if found then
  local px, pz = GOAL_X, GOAL_Z
  while true do
    path[#path + 1] = {x = px, z = pz}
    if px == START_X and pz == START_Z then break end
    local pk = key(px, pz)
    local nx, nz = fromx[pk], fromz[pk]
    if not nx then break end
    px, pz = nx, nz
  end
  -- 原地反转，避免申请额外的反向数组。
  local n = #path
  for i = 1, math.floor(n / 2) do path[i], path[n - i + 1] = path[n - i + 1], path[i] end
end

-- 5) 转换成 PathSim 使用的 {x,y,z} 坐标。
--    格子平面是 x/z，y 只是图层高度；这里给 0，具体绘制时再加高度。
local path3, exp3 = {}, {}
for i = 1, #path do path3[#path3 + 1] = {x = path[i].x, y = 0, z = path[i].z} end
for i = 1, #explored do exp3[#exp3 + 1] = {x = explored[i].x, y = 0, z = explored[i].z} end

-- 把结果交给 PathSim：
--   path_script      写入 LastPath，后续脚本可以用 unit.follow 读取；
--                    注意 unit.follow 只支持内置数组地图，不支持脚本地图；
--   explored_script  写入 LastExplored，用于统计/调试；
--   stats_script     写入算法统计面板。
sim.alg.path_script(path3)
sim.alg.explored_script(exp3)
sim.alg.stats_script({
  {name = "path_nodes", ovalue = #path3 + 0.0, sameline = false, savedigit = 0},
  {name = "explored", ovalue = #exp3 + 0.0, sameline = false, savedigit = 0},
  {name = "cost", ovalue = (found and (gscore[key(GOAL_X, GOAL_Z)] or 0.0) or 0.0), sameline = false, savedigit = 2}
})

-- 6) 绘制辅助函数：与 script_map.lua 相同，把一个格子拆成两个三角形。
local function add_cell(dst, x, z, y, s)
  s = s or 0.92
  local x0 = OX + x + (1 - s) / 2
  local z0 = OZ + z + (1 - s) / 2
  dst[#dst+1] = {x0, y, z0}
  dst[#dst+1] = {x0 + s, y, z0}
  dst[#dst+1] = {x0 + s, y, z0 + s}
  dst[#dst+1] = {x0, y, z0}
  dst[#dst+1] = {x0 + s, y, z0 + s}
  dst[#dst+1] = {x0, y, z0 + s}
end

-- 7) 建立算法自己的 Lua ABE。
--    脚本算法当前没有把地图数据交给引擎，所以这里也画出地图底图，
--    这样单独运行算法时也能看到完整的地图。
local ABE = "DemoScriptAlgABE"
assert(sim.render.setABEFlag(ABE))
assert(sim.render.setDrawcfg("alg_floor", 1, 1))
assert(sim.render.setDrawcfg("alg_wall", 1, 1))
assert(sim.render.setDrawcfg("alg_grid", 1, 3))
assert(sim.render.setDrawcfg("alg_explored", 1, 1))
assert(sim.render.setDrawcfg("alg_path", 1, 3))
assert(sim.render.setDrawcfg("alg_start", 1, 1))
assert(sim.render.setDrawcfg("alg_goal", 1, 1))

local floor = {
  {OX, 0.0, OZ}, {OX + W, 0.0, OZ}, {OX + W, 0.0, OZ + H},
  {OX, 0.0, OZ}, {OX + W, 0.0, OZ + H}, {OX, 0.0, OZ + H}
}
assert(sim.render.pushVerts(floor, {r=0.06,g=0.07,b=0.10,a=1}, "alg_floor", 1))

-- 先画探索区域，再画墙体和网格，最后画路径/起终点。
-- 图层顺序就是这里 pushVerts 的顺序；y 值也逐层抬高一点，便于排查遮挡问题。
local ev = {}
for i = 1, #explored do add_cell(ev, explored[i].x, explored[i].z, 0.12, 0.90) end
if #ev > 0 then assert(sim.render.pushVerts(ev, {r=0.95,g=0.55,b=0.10,a=0.35}, "alg_explored", 1)) end

local wv = {}
for i = 1, #WALLS do add_cell(wv, WALLS[i][1], WALLS[i][2], 0.14) end
if #wv > 0 then assert(sim.render.pushVerts(wv, {r=0.80,g=0.25,b=0.18,a=1}, "alg_wall", 1)) end

local gv = {}
for i = 0, W do gv[#gv+1] = {OX + i, 0.16, OZ}; gv[#gv+1] = {OX + i, 0.16, OZ + H} end
for j = 0, H do gv[#gv+1] = {OX, 0.16, OZ + j}; gv[#gv+1] = {OX + W, 0.16, OZ + j} end
assert(sim.render.pushVerts(gv, {r=0.20,g=0.45,b=0.75,a=1}, "alg_grid", 1))

-- 路径用线段绘制：每两个相邻路径中心点组成一段线。
local pv = {}
for i = 1, #path - 1 do
  pv[#pv+1] = {OX + path[i].x + 0.5, 0.20, OZ + path[i].z + 0.5}
  pv[#pv+1] = {OX + path[i+1].x + 0.5, 0.20, OZ + path[i+1].z + 0.5}
end
if #pv >= 2 then assert(sim.render.pushVerts(pv, {r=0.10,g=1.00,b=0.20,a=1}, "alg_path", 1)) end

local sv, gv2 = {}, {}
add_cell(sv, START_X, START_Z, 0.22, 0.72)
add_cell(gv2, GOAL_X, GOAL_Z, 0.22, 0.72)
assert(sim.render.pushVerts(sv, {r=0.15,g=0.85,b=0.30,a=1}, "alg_start", 1))
assert(sim.render.pushVerts(gv2, {r=0.95,g=0.75,b=0.10,a=1}, "alg_goal", 1))

-- 8) 保持脚本运行，ABE 才会持续显示。
sim.print("DEMO_ALG_READY", #path3, #exp3, found and 1 or 0)
while true do sim.spin(0.25, 60) end








