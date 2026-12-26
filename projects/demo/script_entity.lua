-- ============================================================
-- PathSim 教学 Demo 3：实体移动（sim.unit）
-- ------------------------------------------------------------
-- 这个文件不注册到 MapMod，也不注册到 AlgorithmMod。
-- 它只作为“实体使用示例”，从编辑器打开后单独运行。
--
-- 为什么这里手动画地图、手动改位置：
--   1. 当前脚本地图是 MAP_SCRIPT 占位类型，没有原生数组地图接口；
--      sim.unit.follow() 只支持内置数组地图，所以不能在脚本地图上直接 follow。
--   2. 实体的位置/沿着路线移动由本脚本用 sim.unit.setPos 控制。
--   3. PathSim 不会自动绘制实体，需要脚本自己把实体画成一个圆点。
--
-- 注意：
--   三个脚本共用同一个 Lua 工作线程，不能同时运行。
--   运行本脚本前，先停止地图/算法脚本。
-- ============================================================

-- 与 script_map.lua 相同的布局；修改时三个脚本同步改。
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

-- 绘制辅助函数：把格子中心附近的区域拆成 2 个三角形。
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

-- 1) 准备实体路线。
--    这里用一条固定安全路线：沿左边向下，再沿底边向右，最后走到终点。
--    为什么要固定路线？这是为了把重点放在 sim.unit 的移动和绘制上；
--    第四个教学练习可以把它换成脚本算法计算出的路径。
local route = {}
for z = START_Z, H - 1 do route[#route + 1] = {x = START_X, z = z} end
for x = START_X + 1, GOAL_X do route[#route + 1] = {x = x, z = H - 1} end
route[#route + 1] = {x = GOAL_X, z = GOAL_Z}

-- 把“格子坐标”转换成“世界坐标”。
-- 实体使用世界坐标；格子中心是 x+0.5 / z+0.5，再加 OX/OZ 平移。
local world_route = {}
for i = 1, #route do
  world_route[#world_route + 1] = {x = OX + route[i].x + 0.5, z = OZ + route[i].z + 0.5}
end

-- 2) 创建实体。
--    每次运行前清掉旧实体，避免重复运行后出现多个实体。
--    unit.create 的 x/y 是平面坐标：x 对应世界 x，y 对应世界 z。
--    当前实体 speed 字段只作为数据保存；本脚本的移动由下面的 speed 手动推进。
sim.unit.clear()
local entity = sim.unit.create({x = world_route[1].x, y = world_route[1].z, speed = 2.2})
if not entity then
  sim.print("DEMO_ENTITY_CREATE_FAILED")
  while true do sim.spin(0.25, 60) end
end

-- 3) 建立绘制批次和配置。
--    静态地图只画一次；实体圆点每帧用同一个 ent_dot 配置重画。
--    pushVerts 对同一配置是替换语义，所以不会留下拖尾。
local ABE = "DemoScriptEntityABE"
assert(sim.render.setABEFlag(ABE))
assert(sim.render.setDrawcfg("ent_floor", 1, 1))
assert(sim.render.setDrawcfg("ent_wall", 1, 1))
assert(sim.render.setDrawcfg("ent_grid", 1, 3))
assert(sim.render.setDrawcfg("ent_route", 1, 3))
assert(sim.render.setDrawcfg("ent_start", 1, 1))
assert(sim.render.setDrawcfg("ent_goal", 1, 1))
assert(sim.render.setDrawcfg("ent_dot", 1, 1))

local floor = {
  {OX, 0.0, OZ}, {OX + W, 0.0, OZ}, {OX + W, 0.0, OZ + H},
  {OX, 0.0, OZ}, {OX + W, 0.0, OZ + H}, {OX, 0.0, OZ + H}
}
assert(sim.render.pushVerts(floor, {r=0.06,g=0.07,b=0.10,a=1}, "ent_floor", 1))

-- 墙体。
local wv = {}
for i = 1, #WALLS do add_cell(wv, WALLS[i][1], WALLS[i][2], 0.10) end
if #wv > 0 then assert(sim.render.pushVerts(wv, {r=0.80,g=0.25,b=0.18,a=1}, "ent_wall", 1)) end

-- 网格线。
local gv = {}
for i = 0, W do gv[#gv+1] = {OX + i, 0.12, OZ}; gv[#gv+1] = {OX + i, 0.12, OZ + H} end
for j = 0, H do gv[#gv+1] = {OX, 0.12, OZ + j}; gv[#gv+1] = {OX + W, 0.12, OZ + j} end
assert(sim.render.pushVerts(gv, {r=0.20,g=0.45,b=0.75,a=1}, "ent_grid", 1))

-- 路线预览：相邻世界路点连成线。
local rv = {}
for i = 1, #world_route - 1 do
  rv[#rv+1] = {world_route[i].x, 0.18, world_route[i].z}
  rv[#rv+1] = {world_route[i+1].x, 0.18, world_route[i+1].z}
end
assert(sim.render.pushVerts(rv, {r=0.10,g=0.80,b=1.00,a=0.85}, "ent_route", 1))

-- 起终点。
local sv, ev = {}, {}
add_cell(sv, START_X, START_Z, 0.16, 0.72)
add_cell(ev, GOAL_X, GOAL_Z, 0.16, 0.72)
assert(sim.render.pushVerts(sv, {r=0.15,g=0.85,b=0.30,a=1}, "ent_start", 1))
assert(sim.render.pushVerts(ev, {r=0.95,g=0.75,b=0.10,a=1}, "ent_goal", 1))

-- 4) 画实体圆点。
--    用 14 个三角形拼成一个近似圆；每次调用替换 ent_dot 的顶点。
local function draw_dot(x, z)
  local dst = {}
  local r = 0.32
  local y = 0.30
  local n = 14
  for i = 1, n do
    local a0 = (i - 1) * 2 * math.pi / n
    local a1 = i * 2 * math.pi / n
    dst[#dst+1] = {x, y, z}
    dst[#dst+1] = {x + math.cos(a0) * r, y, z + math.sin(a0) * r}
    dst[#dst+1] = {x + math.cos(a1) * r, y, z + math.sin(a1) * r}
  end
  sim.render.pushVerts(dst, {r=1.00,g=0.15,b=0.90,a=1}, "ent_dot", 1)
end

-- 5) 逐帧移动。
--    sim.time() 返回 Unix 毫秒；用相邻两帧的差值算 dt。
--    dt 限制到 0.1 秒，避免卡顿后实体瞬移太远。
--    route[1] 是起点，所以 seg 从 2 开始，表示“当前要走向的下一个路点”。
local seg = 2
local speed = 2.2
local last = sim.time()
local arrived_reported = false
sim.print("DEMO_ENTITY_READY", entity, #route)

while true do
  local now = sim.time()
  local dt = (now - last) / 1000.0
  last = now
  if dt < 0 then dt = 0 end
  if dt > 0.1 then dt = 0.1 end

  -- unit.getPos 返回 {x,y}，其中 y 是平面坐标里的 z。
  local pos = sim.unit.getPos(entity)
  if seg <= #world_route then
    local target = world_route[seg]
    local dx = target.x - pos.x
    local dz = target.z - pos.y
    local dist = math.sqrt(dx * dx + dz * dz)
    local step = speed * dt

    -- 如果这一帧能走到目标，就直接落到目标点，seg 前进；
    -- 否则沿单位方向走一小段。
    if dist <= step then
      sim.unit.setPos(entity, target.x, target.z)
      seg = seg + 1
    elseif dist > 0 then
      sim.unit.setPos(entity, pos.x + dx / dist * step, pos.y + dz / dist * step)
    end
  elseif not arrived_reported then
    arrived_reported = true
    sim.print("DEMO_ENTITY_ARRIVED", entity)
  end

  -- PathSim 不会自动绘制实体；脚本每帧取当前位置再画一次。
  local p = sim.unit.getPos(entity)
  draw_dot(p.x, p.y)

  -- 推进 0.03 秒并让出线程；sim.spin 也会响应停止标志。
  sim.spin(0.03, 60)
end








