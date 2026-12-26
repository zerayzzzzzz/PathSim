-- ============================================================
-- PathSim 教学 Demo 1：纯 Lua 脚本地图
-- ------------------------------------------------------------
-- 这个文件演示三件事：
--   1. 把脚本注册成 MapMod 里的地图类型；
--   2. 用 Lua 自己保存一份网格数据；
--   3. 用 Lua ABE 把地图画到 PathSim 的 OpenGL 画面上。
--
-- 运行方式：
--   打开 demo 项目，创建 DemoScriptGrid（mask 7），再运行本脚本；
--   也可以直接在编辑器打开本文件后点“操作 -> 运行”。
--
-- 坐标提醒：
--   D2_XZ 相机把地图画在 x/z 平面，y 轴用来抬高图层。
--   OX/OZ 是世界原点偏移，让 0..W-1 的格子落在默认相机视野中间。
-- ============================================================

-- 地图类型的名字，必须和 mapmod.json 中的 kindname 一致。
local MAP_NAME = "DemoScriptGrid"
-- 脚本相对 PathSim 根目录的路径；注册和运行都用它定位文件。
local SELF = "projects/demo/script_map.lua"

-- 1) 注册到 MapMod。
--    工程文件 mapmod.json 里已经预置了同名项；重复调用只是更新说明，
--    不会插入重复的地图类型。如果删掉 mapmod 项，这一行会重新补上。
sim.map.writeIntoList(MAP_NAME, "Complete Lua-drawn grid map (12x10, walls, start, goal)", SELF)

-- 2) 地图本身的尺寸和布局。
--    注意：脚本算法和实体脚本里也有同一份 WALLS/START/GOAL；
--    当前 API 没有把 MAP_SCRIPT 的网格暴露给别的 Lua 脚本，
--    所以修改这张地图时要同步修改另外两个脚本。
local W, H = 12, 10
local OX, OZ = -6, -5
local START_X, START_Z = 1, 1
local GOAL_X, GOAL_Z = 10, 8
local WALLS = {
  {4,1},{4,2},{4,3},{4,5},{4,6},{4,7},
  {7,2},{7,3},{7,4},{7,5},{7,7},{7,8},
  {2,5},{3,5},{9,3},{9,4}
}

-- 把 {x,z} 墙列表转换成一个“哈希表”，查询时是 O(1)。
-- 当前 Lua 沙箱只打开 base 和 math 库，不用依赖 table 库。
local wall = {}
for i = 1, #WALLS do wall[WALLS[i][1] * 100 + WALLS[i][2]] = true end

-- 把一个格子生成两个三角形（6 个顶点）。
-- s 是格子内缩比例：0.92 会让相邻格子之间留一点缝隙，方便看清网格。
-- 每个顶点格式是 {x, y, z}，对应 sim.render.pushVerts 的 posf=1。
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

-- 3) 建立 Lua 绘制批次（ABE）和 5 个绘制配置。
--    setABEFlag：创建/切换当前 Lua ABE。停止脚本时引擎会清掉这个批次。
--    setDrawcfg(name, posf, shaderf)：
--      posf=1   顶点是 3 个 float（x,y,z）
--      shaderf=1  三角形
--      shaderf=3  线段（网格线用）
local ABE = "DemoScriptMapABE"
assert(sim.render.setABEFlag(ABE))
assert(sim.render.setDrawcfg("dm_floor", 1, 1))
assert(sim.render.setDrawcfg("dm_wall", 1, 1))
assert(sim.render.setDrawcfg("dm_grid", 1, 3))
assert(sim.render.setDrawcfg("dm_start", 1, 1))
assert(sim.render.setDrawcfg("dm_goal", 1, 1))

-- 4) 地板：一个覆盖整个 12x10 区域的大矩形（2 个三角形）。
local floor = {
  {OX, 0.0, OZ}, {OX + W, 0.0, OZ}, {OX + W, 0.0, OZ + H},
  {OX, 0.0, OZ}, {OX + W, 0.0, OZ + H}, {OX, 0.0, OZ + H}
}
-- 颜色使用 {r,g,b,a}，范围 0..1。
-- 注意：pushVerts 每次调用会替换该配置的旧顶点，不是追加。
assert(sim.render.pushVerts(floor, {r=0.06,g=0.07,b=0.10,a=1}, "dm_floor", 1))

-- 5) 墙体：循环所有墙格，拼成一个三角形顶点数组后一次提交。
local wv = {}
for i = 1, #WALLS do add_cell(wv, WALLS[i][1], WALLS[i][2], 0.10) end
if #wv > 0 then assert(sim.render.pushVerts(wv, {r=0.80,g=0.25,b=0.18,a=1}, "dm_wall", 1)) end

-- 6) 网格线：每段线需要两个端点，所以同一个配置里的顶点数必须是偶数。
local gv = {}
for i = 0, W do
  gv[#gv+1] = {OX + i, 0.12, OZ}
  gv[#gv+1] = {OX + i, 0.12, OZ + H}
end
for j = 0, H do
  gv[#gv+1] = {OX, 0.12, OZ + j}
  gv[#gv+1] = {OX + W, 0.12, OZ + j}
end
assert(sim.render.pushVerts(gv, {r=0.20,g=0.45,b=0.75,a=1}, "dm_grid", 1))

-- 7) 起点和终点：用比普通格子更小的方块（0.72）突出显示。
local sv, ev = {}, {}
add_cell(sv, START_X, START_Z, 0.16, 0.72)
add_cell(ev, GOAL_X, GOAL_Z, 0.16, 0.72)
assert(sim.render.pushVerts(sv, {r=0.15,g=0.85,b=0.30,a=1}, "dm_start", 1))
assert(sim.render.pushVerts(ev, {r=0.95,g=0.75,b=0.10,a=1}, "dm_goal", 1))

-- 8) 脚本必须保持运行，ABE 才会持续显示。
--    sim.spin 按真实时间推进并休眠；停止按钮会打断这个循环。
--    不要在这里用 busy loop，否则 Lua 线程无法正常响应停止标志。
sim.print("DEMO_MAP_READY", W, H, #WALLS)
while true do sim.spin(0.25, 60) end








