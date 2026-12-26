-- =============================================================================
--  PathSim 仿真脚本示例
--  用法：把本文件放进当前工程目录，在编辑器里打开并点「运行」
--  前提：LuaApp.cpp 的 LUAAPP::Init 里调了 LuaSim::Register(lua, ps)
--  依赖：只需要 base + math 两个标准库（不依赖 string / table，纯拼接手写）
-- =============================================================================

-- ---------------- 0. 小工具（不依赖 string 库的格式化） ----------------
local function n1(v)                                                          -- 保留 1 位小数
	local i = math.floor(v)                                                   -- 整数部分
	local f = math.floor((v - i) * 10 + 0.5)                                  -- 小数部分
	if f >= 10 then i, f = i + 1, 0 end                                        -- 进位
	return tostring(i) .. "." .. tostring(f)                                   -- 拼起来
end
local function n3(v)                                                          -- 保留 3 位小数
	local i = math.floor(v)                                                   -- 整数部分
	local f = math.floor((v - i) * 1000 + 0.5)                                -- 小数部分
	if f >= 1000 then i, f = i + 1, 0 end                                       -- 进位
	return tostring(i) .. "." .. tostring(f)                                   -- 拼起来
end

-- ---------------- 1. 配置（sim.set） ----------------
sim.set.default("algo", "AStar")                                              -- 默认算法：写进配置，缺省才写
sim.set.default("w", 40)                                                      -- 默认地图宽
sim.set.default("h", 30)                                                      -- 默认地图高
sim.set.apply({ rounds = 3, obstacle = 0.25 })                                -- 批量写：3 轮、25% 障碍率
sim.set.put("reportPath", "bench_report.txt")                                 -- 自定义键随便存
sim.log("配置: " .. sim.set.get("w") .. "x" .. sim.set.get("h")                -- 读配置（带默认值）
	.. " algo=" .. sim.set.get("algo"))

sim.log("帧率上限 = " .. tostring(sim.set.engine("fps")))                      -- 读引擎设置
sim.set.engine("fps", 120)                                                    -- 写引擎设置（重开设置面板才生效）
sim.render.showGrid(true)                                                     -- 打开背景网格
sim.render.setColor("路径边", 1.0, 0.9, 0.2, 1.0)                              -- 把路径边改成黄色

-- ---------------- 2. 地图与网格 ----------------
local map = sim.map                                                           -- 地图接口
if not map.exists() then                                                      -- 没地图就别跑了
	sim.warn("当前没有地图：先在 UI 里建一张 2D 正交四边形地图")               -- 提示
	return                                                                     -- 直接结束脚本
end
sim.log("地图: " .. map.kind() .. "  " .. map.w() .. "x" .. map.h())           -- 打印当前地图信息

map.clearObstacles(1)                                                         -- 清障碍，顺便把代价统一成 1
for y = 0, map.h() - 1 do                                                     -- 竖一堵墙
	if y ~= math.floor(map.h() / 2) then                                      -- 中间留个缺口
		map.setObstacle(20, y, true)                                          -- 设障碍
	end
end
map.setCost(5, 5, 8)                                                          -- 单格代价改成 8（绕路会更划算）
map.setStart(1, 1)                                                            -- 起点
map.setGoal(map.w() - 2, map.h() - 2)                                         -- 终点
sim.log("起点 (" .. map.start().x .. "," .. map.start().y .. ")"
	.. " 终点 (" .. map.goal().x .. "," .. map.goal().y .. ")"
	.. " 障碍 " .. map.info().obstacles .. " 格")                              -- 读回来确认

-- ---------------- 3. 寻路控制 ----------------
local alg = sim.alg                                                           -- 寻路接口
for _, a in ipairs(alg.list()) do                                             -- 看看哪些算法能用
	if a.usable then sim.log("可用算法 " .. a.mask .. "  " .. a.name) end      -- 逐个打印
end

if not alg.set(sim.set.get("algo")) then                                       -- 按配置切算法
	sim.warn("算法切换失败，退回默认")                                         -- 切不动就喊一声
end
sim.log("当前算法: " .. alg.currentName())                                    -- 确认当前算法

if not alg.run() then                                                          -- 同步跑一次（内部会先 pause UI）
	sim.warn("寻路失败：检查起终点是否被障碍堵死")                             -- 失败提示
	return                                                                     -- 结束
end

local path = alg.path()                                                       -- 取路径点
local st = alg.stats()                                                        -- 取统计
sim.log("路径 " .. #path .. " 点, 耗时 " .. n3(st.time_ms) .. " ms, 探索 "
	.. st.explored .. " 格, 找到=" .. tostring(st.found))                      -- 核心指标
for i = 1, math.min(3, #path) do                                              -- 打前三个点
	sim.log("  P" .. i .. " = (" .. path[i].x .. "," .. path[i].y .. ")")      -- 打印坐标
end

-- ---------------- 4. 实体与移动 ----------------
local unit = sim.unit                                                         -- 实体接口
unit.clear()                                                                  -- 清空旧实体
local id = unit.create({ pos = map.gridToWorld(1, 1), speed = 12 })            -- 在起点建一个，12 格/秒
unit.setSpeed(id, 15)                                                          -- 也可以后改速度
sim.log("创建实体 id=" .. id)                                                  -- 打印 id

local frames = 0                                                              -- 帧计数
sim.onArrive(function(who)                                                    -- 到达回调
	sim.log("实体 " .. who .. " 到达终点")                                    -- 打印
end)
sim.onUpdate(function(dt)                                                      -- 帧更新回调
	frames = frames + 1                                                       -- 累计帧
	if frames % 60 == 0 then                                                  -- 大约每秒打一次
		local p = unit.getPos(id)                                             -- 读位置
		sim.log("  t=" .. (frames // 60) .. "s 位置 (" .. n1(p.x) .. ", " .. n1(p.y) .. ")")  -- 打印
	end
end)

unit.follow(id)                                                               -- 让它沿刚才的路径走
sim.spin(6)                                                                   -- 自动推进 6 秒（点「停止」能打断）
sim.log("到达 = " .. tostring(unit.isArrived(id)))                            -- 检查是否到达
sim.log("实体数 = " .. unit.count())                                          -- 实体总数

-- ---------------- 5. 批量对比（性能测试） ----------------
local rows = alg.bench({ "BFS", "Dijkstra", "AStar", "JPS", "Theta", "HPA", "D*", "Flow" },
	sim.set.get("rounds"))                                                    -- 每个算法跑 rounds 轮
for i = 1, #rows do                                                           -- 逐行打印
	local r = rows[i]                                                         -- 一行结果
	sim.log(r.name .. "  最好 " .. n3(r.best_ms) .. " ms | 平均 " .. n3(r.avg_ms)
		.. " ms | 节点 " .. r.nodes)                                          -- 格式化输出
end

-- ---------------- 6. 配置与数据存盘 ----------------
map.exportCosts("costs.txt")                                                  -- 导出代价表
map.save("")                                                                  -- 存地图（工程会补上 地图名.sav）
sim.set.save("sim_cfg.json")                                                  -- 存脚本配置
sim.log("全部完成，耗时记录在「脚本输出」里")                                  -- 收尾

