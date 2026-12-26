#pragma once
// =============================================================================
//  PathSim × Lua 仿真脚本 API（header-only：加进工程不用改 vcxproj）
//  接入：LuaApp.cpp 的 Init 里
//      sol::table ps = lua["sim"].get_or_create<sol::table>();
//      LuaSim::Register(lua, ps);          // 一行替换掉 Init_Alg / Init_Map / ... 那 8 行
//  线程：这些函数都在 Lua 工作线程里跑，UI 是另一个线程
//      · 改地图按 EditMap 的约定加 MAPWLOCK，改完置 canvas_changed 让 UI 重建顶点
//      · 算法同步跑之前先 alth_pause()，再 ARIWLOCK 挡住 UI 的异步步进
//      · 相机 / ImGui / GL 一律不碰（只改 settings 里几个纯数据开关）
// =============================================================================

#if defined(LUASIM_TEST_STUBS)
#include "stub_project.h"                                                        // 单元测试用的桩件（你的工程不会走这里）
#else
#include "include.h"                                                             // 你的工程总头
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <vector>

bool switch_ari(int mask);                                              // main.cpp 里的算法工厂，补个声明
bool create_map(int mask, int& cmask);                                  // main.cpp 里的地图工厂（本文件暂不调用）

namespace LuaSim {

// =============================================================================
// 0. 小工具
// =============================================================================

//inline ProjectContext* Proj() { return sfmsg.actProj.get(); }           // 当前工程，可能为空
//inline void LogLine(const std::string& s) { if (Proj()) Proj()->logs.AddLog("[lua] " + s); }        // 进「脚本输出」
//inline void WarnLine(const std::string& s) { if (Proj()) Proj()->logs.AddRemind("[lua] " + s); }    // 进「运行日志」
//
//inline bool StopRequested() {                                            // 脚本是否被点了「停止」
//	return Proj() && Proj()->lua.th_luastop.load(std::memory_order_relaxed);  // 和 hook_cancel 读同一个标志
//}
//
//inline IMAP* CurMap() { return sfmsg.mapuser.GetMap(); }                 // 当前地图（可能为空）
//inline IARI* CurAri() { return sfmsg.mapuser.GetAri(); }                 // 当前算法实例（可能为空）

//inline MAP_2D_ARR1D* CurArrMap() {                                       // 数组型地图（2d4s/2d6s…），别的类型返回空
//	return dynamic_cast<MAP_2D_ARR1D*>(CurMap());                        // 图/导航网格会得到 nullptr
//}

//inline bool GridToWorld(int x, int y, glm::vec2& out) {                  // 格子坐标 → 世界坐标
//	MAP_2D_ARR1D* m = CurArrMap();                                       // 只有数组型有 MapToWorld
//	if (!m || !m->InMap({ x, y })) return false;                         // 越界直接失败
//	out = m->MapToWorld({ x, y });                                       // 2d4s 是恒等，等轴测会做变换
//	return true;
//}

//inline bool ReadPoint(const sol::object& o, glm::vec2& out) {             // 读 {x=,y=} 或 {1,2} 两种写法
//	if (!o.valid() || o.get_type() != sol::type::table) return false;    // 不是表就不认
//	sol::table t = o.as<sol::table>();                                   // 转成表
//	sol::object ox = t.get<sol::object>("x");                            // ★表取值用 get：代理没有 as<>()
//	sol::object oy = t.get<sol::object>("y");                            // 同上（命名字段）
//	if (ox.valid() && oy.valid() && ox.is<double>() && oy.is<double>()) {
//		out = { (float)ox.as<double>(), (float)oy.as<double>() };        // 命名字段命中
//		return true;
//	}
//	sol::object i1 = t.get<sol::object>(1);                              // 再试数组下标 1
//	sol::object i2 = t.get<sol::object>(2);                              // 数组下标 2
//	if (i1.valid() && i2.valid() && i1.is<double>() && i2.is<double>()) {
//		out = { (float)i1.as<double>(), (float)i2.as<double>() };        // 数组写法命中
//		return true;
//	}
//	return false;                                                        // 两种都不是
//}

//inline sol::table MakePoint(sol::state_view sv, float x, float y) {      // 造一个 {x=,y=}
//	sol::table t = sv.create_table(0, 2);                                // 哈希部分留 2 个槽
//	t["x"] = x;                                                          // 写 x
//	t["y"] = y;                                                          // 写 y
//	return t;
//}

// =============================================================================
// 1. 环境基础：时间 / 随机 / 深拷贝
// =============================================================================

//namespace detail {
//inline unsigned& RngSeed() { static unsigned s = 12345u; return s; }     // 记住种子，方便复现
//inline std::mt19937& Rng() { static std::mt19937 g(RngSeed()); return g; }// 进程内共用一个引擎
//} // namespace detail
//
//inline int64_t NowMs() {                                                 // 墙上时钟毫秒
//	return std::chrono::duration_cast<std::chrono::milliseconds>(
//		std::chrono::system_clock::now().time_since_epoch()).count();
//}
//
//inline sol::table DeepCopy(sol::state_view sv, sol::table src, int depth = 0) {  // 递归深拷贝表
//	sol::table dst = sv.create_table();                                  // 新建目标表
//	if (depth > 16) return dst;                                          // 防自引用表无限递归
//	for (auto& kv : src) {                                               // 逐键遍历
//		sol::object k = kv.first;                                        // 键（可能是数字/字符串）
//		sol::object v = kv.second;                                       // 值
//		if (v.get_type() == sol::type::table)                            // 值是表就递归
//			dst[k] = DeepCopy(sv, v.as<sol::table>(), depth + 1);        // 深一层
//		else
//			dst[k] = v;                                                  // 值不是表直接引用（数字/字符串/函数都按值或引用语义）
//	}
//	return dst;                                                          // 返回副本
//}

// =============================================================================
// 2. 实体（工程里没有实体系统，这层由脚本侧模拟器自己维护）
// =============================================================================

//struct Entity {
//	int   id = 0;                                                        // 实体 id（自增）
//	glm::vec2 pos = {};                                                  // 当前位置（世界坐标）
//	float speed = 3.0f;                                                  // 移动速度：世界单位/秒
//	bool  moving = false;                                                // 是否正在沿路径走
//	bool  arrived = false;                                               // 是否已到达
//	std::vector<glm::vec2> pts;                                          // 路径折线（世界坐标）
//	size_t seg = 0;                                                      // 当前在第几段
//};
//
//inline std::vector<Entity>& Entities() { static std::vector<Entity> v; return v; }  // 全局实体表（只在脚本线程访问）
//inline int& NextEntityId() { static int id = 1; return id; }                        // id 自增器
//
//inline Entity* FindEntity(int id) {                                      // 按 id 找实体
//	for (auto& e : Entities()) if (e.id == id) return &e;                // 线性查找够用
//	return nullptr;                                                      // 没找到
//}
//
//inline void Advance(Entity& e, float dt) {                               // 沿折线推进 dt 秒
//	if (!e.moving || e.pts.size() < 2) return;                           // 没在走或路径不足两点
//	float remain = e.speed * dt;                                         // 这一帧能走的距离
//	while (remain > 0.0f && e.moving) {                                  // 距离没走完就继续切段
//		if (e.seg + 1 >= e.pts.size()) { e.moving = false; e.arrived = true; break; }  // 已经到最后一段
//		glm::vec2 a = e.pts[e.seg], b = e.pts[e.seg + 1];                // 当前段起点/终点
//		float len = glm::length(b - a);                                  // 段长
//		if (len <= 1e-5f) { ++e.seg; continue; }                         // 退化段直接跳过
//		float left = len - glm::length(e.pos - a);                       // 当前段还剩多少
//		if (remain < left) {                                             // 走不完这一段
//			e.pos += glm::normalize(b - a) * remain;                      // 按方向推进
//			remain = 0.0f;                                               // 距离用完
//		}
//		else {                                                           // 能走完，进入下一段
//			e.pos = b;                                                    // 直接落到端点
//			remain -= left;                                               // 扣掉这一段
//			++e.seg;                                                      // 段号前进
//			if (e.seg + 1 >= e.pts.size()) { e.moving = false; e.arrived = true; }  // 到达终点
//		}
//	}
//}
//inline void FireUpdate(lua_State* L, double dt) {                        // 调脚本的 sim.onUpdate(dt)
//	sol::state_view sv(L);                                               // 包一层 state_view
//	sol::object o = sv.globals().get<sol::object>("sim");                // ★取 sim（别写 sv["sim"]，隐式转会走 get<table&>）
//	if (!o.valid() || o.get_type() != sol::type::table) return;          // 没有 sim 表就跳过
//	sol::object cb = o.as<sol::table>().get<sol::object>("onUpdate");    // ★用 get 取回调（o.as<table>()["k"] 是代理）
//	if (!cb.valid() || cb.get_type() != sol::type::function) return;     // 没设回调就跳过
//	sol::protected_function_result r = cb.as<sol::protected_function>()(dt);  // 保护调用，避免异常穿栈
//	if (!r.valid()) {                                                    // 回调报错
//		sol::error e = r;                                                // 取错误
//		WarnLine(std::string("onUpdate 回调出错：") + e.what());         // 记日志，不打断整帧
//	}
//}
//inline void FireArrive(lua_State* L, int id) {                           // 调脚本的 sim.onArrive(id)
//	sol::state_view sv(L);                                               // 同上
//	sol::object o = sv.globals().get<sol::object>("sim");                // ★取 sim
//	if (!o.valid() || o.get_type() != sol::type::table) return;          // 没有就跳过
//	sol::object cb = o.as<sol::table>().get<sol::object>("onArrive");    // ★用 get 取回调
//	if (!cb.valid() || cb.get_type() != sol::type::function) return;     // 没设就跳过
//	sol::protected_function_result r = cb.as<sol::protected_function>()(id);  // 传入实体 id
//	if (!r.valid()) {
//		sol::error e = r;                                                // 取错误
//		WarnLine(std::string("onArrive 回调出错：") + e.what());         // 记日志
//	}
//}
//inline int StepWorld(lua_State* L, double dt) {                          // 推进一帧：移动 + 回调
//	if (dt <= 0.0) return 0;                                             // 非法 dt 直接返回
//	int arrivedCount = 0;                                                // 本帧到达数
//	for (auto& e : Entities()) {                                         // 遍历所有实体
//		bool wasMoving = e.moving;                                       // 记下之前的状态
//		Advance(e, (float)dt);                                           // 推进一步
//		if (wasMoving && !e.moving && e.arrived) {                       // 这一帧刚好走完
//			++arrivedCount;                                              // 计数
//			FireArrive(L, e.id);                                         // 触发到达回调
//		}
//	}
//	FireUpdate(L, dt);                                                   // 每帧都触发更新回调
//	return arrivedCount;                                                 // 返回到达数
//}

// =============================================================================
// 3. 寻路：同步跑一次 / 取结果
// =============================================================================

//inline bool RunSyncOnce() {                                              // 在脚本线程里同步跑完整一次寻路
//	ProjectContext* proj = Proj();                                       // 工程
//	if (!proj) return false;                                             // 没工程
//	IARI* ari = CurAri();                                                // 算法实例
//	IMAP* imap = CurMap();                                               // 地图
//	if (!ari || !imap) return false;                                     // 没算法/没地图
//
//	proj->alth_pause();                                                  // 先让 UI 的异步线程停手
//	std::any mapAny = imap;                                              // 算法要 IMAP* 的 any
//	std::any startAny = imap->GetStartAny();                             // 起点用地图里的
//	std::any goalAny = imap->GetEndAny();                                // 终点同理
//
//	bool ok = false;                                                     // 结果
//	{
//		ARIWLOCK();                                                      // 和 alth_work_loop 的 ARIWLOCK 互斥
//		if (ari->SetAriAny(mapAny, startAny, goalAny)) {                 // 灌数据成功才跑
//			bool aborted = false;                                        // 是否被中途中止
//			int steps = 0;                                               // 步数计数
//			while (!aborted && ari->StepAny()) {                         // 单步循环（和 UI 的驱动方式一致）
//				if ((++steps & 63) == 0 && StopRequested()) aborted = true;  // 每 64 步查一次停止
//			}
//			if (!aborted) {                                              // 没被中止
//				ari->clear();                                            // 清临时集合
//				ari->FindPathAny();                                      // 生成路径
//				ok = true;                                               // 标记成功
//			}
//		}
//		ARIWUNLOCK();                                                    // 释放锁
//	}
//	if (ok && proj) {                                                    // 同步到 UI 的状态栏
//		proj->runmsg.findmod = 2;                                        // 0未开始/1进行中/2结束
//		proj->runmsg.getend = true;                                       // 假定找到（真正的结果在 PathResult）
//	}
//	return ok;                                                           // 返回是否跑完
//}
//
//template <typename T>
//inline bool FetchPres(PathResult<T>& out) {                              // 取一次 PathResult<T>
//	IARI* ari = CurAri();                                                // 当前算法
//	if (!ari) return false;                                              // 没有就算了
//	std::any a = ari->GetPresAny();                                      // 基类返回 any
//	if (auto p = std::any_cast<PathResult<T>>(&a)) { out = *p; return true; }  // 类型对上就取出
//	return false;                                                        // 类型不对（图/导航网格的 PResT 是 int）
//}
//
//inline std::vector<glm::ivec2>& LastPath() { static std::vector<glm::ivec2> v; return v; }  // 最近一次路径，供 unit.follow 默认用
//
//inline int AlgoMaskFromObject(const sol::object& o) {                    // 把 mask 或名字片段解析成 1..10
//	ProjectContext* proj = Proj();                                       // 工程
//	if (!proj) return 0;                                                 // 没工程
//	if (o.is<int>()) {                                                   // 传数字就按 mask 用
//		int m = o.as<int>();                                             // 取值
//		if (m >= 1 && m <= (int)proj->almod.ats.size()) return m;         // 范围合法
//		return 0;                                                        // 越界
//	}
//	if (!o.is<std::string>()) return 0;                                  // 只认数字和字符串
//	std::string want = o.as<std::string>();                              // 拷贝一份
//	std::transform(want.begin(), want.end(), want.begin(),
//		[](unsigned char c) { return (char)std::toupper(c); });           // 转大写便于忽略大小写
//	std::string mapkind = CurMap() ? CurMap()->GetMapMaskAny() : std::string();  // 当前地图类型
//	int fallback = 0;                                                    // 只按名字命中的备选
//	for (int i = 0; i < (int)proj->almod.ats.size(); ++i) {              // 逐个算法名比对
//		std::string name = proj->almod.ats[i].name;                      // 算法名
//		std::transform(name.begin(), name.end(), name.begin(),
//			[](unsigned char c) { return (char)std::toupper(c); });       // 也转大写
//		if (name.find(want) == std::string::npos) continue;              // 名字不含关键字
//		if (!mapkind.empty() && testMapUseAri(mapkind, proj->almod.ats[i].kindflag))
//			return proj->almod.ats[i].mask;                              // ★优先选和当前地图匹配的那个
//		if (!fallback) fallback = proj->almod.ats[i].mask;               // 记下第一个名字命中的
//	}
//	return fallback;                                                     // 没有完美匹配就退回名字命中的
//}

// =============================================================================
// 4. 注册：sim.* 顶层
// =============================================================================

//inline void InitSim(sol::state& lua, sol::table& ps) {
//	//ps.set_function("log", [](const std::string& s) { LogLine(s); });                    // 写「脚本输出」
//	//ps.set_function("warn", [](const std::string& s) { WarnLine(s); });                  // 写「运行日志」
//	//ps.set_function("clearLog", []() { if (Proj()) Proj()->logs.ClearLog(); });          // 清空脚本输出
//	//ps.set_function("assertTrue", [](sol::this_state ts, bool cond, sol::optional<std::string> msg) {  // 断言
//	//	lua_State* L = ts;                                                                // ★绑定函数第一参数要用 this_state，不能写 lua_State*
//	//	if (!cond) luaL_error(L, "断言失败: %s", msg ? msg->c_str() : "条件为假");        // 失败抛 Lua 错误
//	//});
//	//ps.set_function("assertEq", [](sol::this_state ts, sol::object a, sol::object b, sol::optional<std::string> msg) {  // 等值断言
//	//	lua_State* L = ts;                                                                // ★同上
//	//	std::string sa = a.is<std::string>() ? a.as<std::string>()                        // 字符串直接取
//	//		: (a.is<double>() ? std::to_string(a.as<double>()) : std::string("?"));       // 数字转字符串
//	//	std::string sb = b.is<std::string>() ? b.as<std::string>()                        // 同上
//	//		: (b.is<double>() ? std::to_string(b.as<double>()) : std::string("?"));       // 同上
//	//	if (sa != sb)                                                                     // 不相等就报错
//	//		luaL_error(L, "断言失败: %s ~= %s (%s)", sa.c_str(), sb.c_str(),
//	//			msg ? msg->c_str() : "assertEq");                                         // 带上说明
//	//});
//	//ps.set_function("now", [] { return NowMs(); });                                      // 当前毫秒时间戳
//	//ps.set_function("nowStr", [] {                                                       // 当前时间字符串 H:M:S
//	//	return TimePointToString_NY(std::chrono::system_clock::now());                    // 复用工程里的格式化
//	//});
//	//ps.set_function("wait", [](double ms) {                                              // 让出 CPU（可被停止打断）
//	//	double left = ms;                                                                 // 剩余毫秒
//	//	while (left > 0.0) {                                                              // 分片睡眠
//	//		if (StopRequested()) return;                                                  // 被停止就立刻返回
//	//		double slice = (std::min)(left, 10.0);                                        // 每片最多 10ms
//	//		std::this_thread::sleep_for(std::chrono::milliseconds((int)slice));           // 睡一小片
//	//		left -= slice;                                                                // 扣掉
//	//	}
//	//});
//	//ps.set_function("seed", [](unsigned s) { detail::RngSeed() = s; detail::Rng().seed(s); });  // 设随机种子
//	//ps.set_function("rand", [] { return std::uniform_real_distribution<double>(0.0, 1.0)(detail::Rng()); });  // [0,1)
//	//ps.set_function("randint", [](int a, int b) {                                        // 闭区间随机整数
//	//	if (b < a) std::swap(a, b);                                                       // 容忍反着传
//	//	return std::uniform_int_distribution<int>(a, b)(detail::Rng());                   // 均匀分布
//	//});
//	//sol::table tbl = ps["tbl"].get_or_create<sol::table>();                              // 表工具子表
//	//tbl.set_function("copy", [](sol::this_state ts, sol::table t) {                       // 深拷贝
//	//	return DeepCopy(sol::state_view(ts), t);                                          // 递归拷贝
//	//});
//	//tbl.set_function("each", [](sol::this_state ts, sol::table t, sol::protected_function fn) {  // 遍历
//	//	lua_State* L = ts;                                                                // 拿裸 L
//	//	for (auto& kv : t) {                                                              // 逐键
//	//		sol::protected_function_result r = fn(kv.first, kv.second);                   // 调 k,v
//	//		if (!r.valid()) {                                                             // 回调出错
//	//			sol::error e = r;                                                         // 取错误
//	//			std::string msg = e.what();                                               // 转字符串
//	//			lua_pushlstring(L, msg.c_str(), msg.size());                              // 压栈
//	//			lua_error(L);                                                             // 原样抛出去
//	//		}
//	//	}
//	//});
//	//tbl.set_function("merge", [](sol::this_state ts, sol::table a, sol::table b) {         // 合并两张表
//	//	sol::table out = DeepCopy(sol::state_view(ts), a);                                // 先深拷贝 a
//	//	for (auto& kv : b) out[kv.first] = kv.second;                                     // 再把 b 的键覆盖上去
//	//	return out;                                                                        // 返回新表
//	//});
//	//tbl.set_function("len", [](sol::table t) { return (int)t.size(); });                  // 元素个数
//	//tbl.set_function("keys", [](sol::this_state ts, sol::table t) {                        // 取所有键
//	//	sol::state_view sv(ts);                                                            // 包一层
//	//	sol::table out = sv.create_table();                                                // 结果表
//	//	int i = 1;                                                                         // 数组下标
//	//	for (auto& kv : t) out[i++] = kv.first;                                            // 逐个塞键
//	//	return out;                                                                        // 返回
//	//});
//
//	ps.set_function("onUpdate", [](sol::this_state ts, sol::protected_function fn) {       // 设帧回调
//		sol::state_view sv(ts);                                                            // 包一层
//		sol::object simObj = sv.globals().get<sol::object>("sim");                          // ★取 sim（别用 sv["sim"]，隐式转会崩）
//		if (!simObj.valid() || simObj.get_type() != sol::type::table) return;               // 没有 sim 表就退出
//		simObj.as<sol::table>().set("onUpdate", fn);                                        // 存进 sim 表（不存 C++，避免状态生命周期问题）
//	});
//	ps.set_function("onArrive", [](sol::this_state ts, sol::protected_function fn) {       // 设到达回调
//		sol::state_view sv(ts);                                                            // 包一层
//		sol::object simObj = sv.globals().get<sol::object>("sim");                          // ★同上
//		if (!simObj.valid() || simObj.get_type() != sol::type::table) return;               // 没有 sim 表就退出
//		simObj.as<sol::table>().set("onArrive", fn);                                        // 存进 sim 表
//	});
//	ps.set_function("update", [](sol::this_state ts, double dt) {                          // 手动推一帧
//		lua_State* L = ts;                                                                // ★同上
//		return StepWorld(L, dt);                                                           // 返回本帧到达数
//	});
//	ps.set_function("spin", [](sol::this_state ts, double seconds, sol::optional<double> fps) {  // 自动循环推进 N 秒（按真实时间）
//		lua_State* L = ts;                                                                // ★同上
//		double frame = 1.0 / (fps ? (std::max)(1.0, *fps) : 60.0);                         // 目标帧间隔
//		auto t0 = std::chrono::steady_clock::now();                                        // 起点
//		double last = 0.0;                                                                 // 上一帧的经过时间
//		for (;;) {
//			if (StopRequested()) return;                                                   // 被停止就退出
//			double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();  // 已过时间
//			if (elapsed >= seconds) break;                                                 // 到点结束
//			double dt = elapsed - last;                                                    // ★用真实间隔当 dt
//			last = elapsed;                                                                // 记住
//			if (dt > 0.1) dt = 0.1;                                                        // 卡顿保护：单步最多 0.1s
//			StepWorld(L, dt);                                                              // 推一帧
//			std::this_thread::sleep_for(std::chrono::milliseconds((int)(frame * 1000.0))); // 按帧率睡
//		}
//	});
//
//	ps.set_function("state", [](sol::this_state ts) {                                      // 读底层状态
//		sol::state_view sv(ts);                                                            // 包一层
//		sol::table t = sv.create_table();                                                  // 结果表
//		ProjectContext* proj = Proj();                                                     // 工程
//		if (proj) {
//			t["findmod"] = (int)proj->runmsg.findmod.load();                               // 寻路状态
//			t["found"] = (bool)proj->runmsg.getend.load();                                 // 是否找到
//			t["time_ms"] = (double)proj->runmsg.sectime.load();                            // 算法耗时
//			t["mem_mb"] = GetProcessMemoryMB();                                            // 进程内存
//			t["map"] = CurMap() ? CurMap()->GetMapMaskAny() : std::string();               // 地图类型
//			t["algo"] = CurAri() ? CurAri()->arimask : 0;                                  // 算法 mask
//		}
//		t["entities"] = (int)Entities().size();                                            // 实体数
//		return t;                                                                          // 返回
//	});
//
//	//ps.set_function("play", [] { if (Proj()) Proj()->alth_start(); });                     // 继续 UI 异步跑
//	//ps.set_function("pause", [] { if (Proj()) Proj()->alth_pause(); });                    // 暂停
//	//ps.set_function("stepOnce", [] { if (Proj()) Proj()->alth_ronce(); });                 // 单步
//	//ps.set_function("reset", [] {                                                          // 重置仿真
//	//	if (Proj()) { Proj()->alth_reset(); Proj()->runmsg.clear(); }                      // 复位算法 + 清统计
//	//	if (CurMap()) sfmsg.mapuser.canvas_changed = true;                                 // 让 UI 重画
//	//});
//}

// =============================================================================
// 4.1 地图与网格：sim.map.*
// =============================================================================

//inline void InitMap(sol::table& tab) {
//	tab.set_function("name", [] { return CurMap() ? CurMap()->name : std::string(); });    // 地图名
//	tab.set_function("setName", [](const std::string& n) { if (CurMap()) CurMap()->name = n; });  // 改名
//	tab.set_function("kind", [] { return CurMap() ? CurMap()->GetMapMaskAny() : std::string(); }); // "2d4s" 之类
//	tab.set_function("exists", [] { return CurMap() != nullptr; });                        // 有没有地图
//
//	tab.set_function("size", [](sol::this_state ts) {                                      // {w=,h=}
//		sol::state_view sv(ts);                                                            // 包一层
//		sol::table t = sv.create_table();                                                  // 结果表
//		MAP_2D_ARR1D* m = CurArrMap();                                                     // 数组地图
//		if (m) { t["w"] = m->w; t["h"] = m->h; }                                            // 有地图就填
//		else { t["w"] = 0; t["h"] = 0; }                                                    // 没有填 0
//		return t;                                                                          // 返回
//	});
//	tab.set_function("w", [] { MAP_2D_ARR1D* m = CurArrMap(); return m ? m->w : 0; });      // 只要宽
//	tab.set_function("h", [] { MAP_2D_ARR1D* m = CurArrMap(); return m ? m->h : 0; });      // 只要高
//
//	tab.set_function("setSize", [](sol::this_state ts, int w, int h) {                      // 重设尺寸（会清空内容）
//		lua_State* L = ts;                                                                // ★同上
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m) luaL_error(L, "当前地图不是数组型地图");                                     // 别的类型不支持
//		if (w <= 0 || h <= 0 || w > 512 || h > 512)                                        // 防呆
//			luaL_error(L, "地图尺寸非法: %d x %d（1..512）", w, h);                          // 抛错
//		{
//			MAPWLOCK();                                                                     // 按 EditMap 的约定加写锁
//			m->SetMapSize({ w, h });                                                        // 重建网格
//			m->ComputeMinPrice();                                                           // 重算最小代价
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI 重建顶点
//		return true;                                                                        // 成功
//	});
//
//	tab.set_function("inMap", [](int x, int y) {                                            // 坐标是否在地图内
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		return m && m->InMap({ x, y });                                                     // 命中才 true
//	});
//
//	tab.set_function("setObstacle", [](int x, int y, bool on) {                             // 设/清障碍
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return false;                                        // 越界失败
//		{
//			MAPWLOCK();                                                                     // 写锁
//			m->GetGridptr({ x, y }).hinder = on;                                            // hinder 就是障碍位
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return true;                                                                        // 成功
//	});
//	tab.set_function("isObstacle", [](int x, int y) {                                       // 是否障碍
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return false;                                        // 越界当没有
//		return m->GetGrid({ x, y }).hinder;                                                 // 读 hinder
//	});
//	tab.set_function("clearObstacles", [](sol::optional<int> cost) {                        // 清所有障碍（可选顺带刷代价）
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m) return 0;                                                                   // 没有就 0
//		int n = 0;                                                                          // 清了几个
//		{
//			MAPWLOCK();                                                                     // 写锁
//			for (auto& g : m->mapgrids) {                                                   // 遍历所有格
//				if (g.hinder) { g.hinder = false; ++n; }                                    // 清障碍并计数
//				if (cost) g.fprice = (float)*cost;                                          // 顺带统一代价
//			}
//			m->ComputeMinPrice();                                                           // 重算最小代价
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return n;                                                                           // 返回清理个数
//	});
//
//	tab.set_function("setCost", [](int x, int y, double v) {                                // 设单格通行代价
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return false;                                        // 越界失败
//		{
//			MAPWLOCK();                                                                     // 写锁
//			m->GetGridptr({ x, y }).fprice = (float)v;                                      // 写代价
//			m->ComputeMinPrice();                                                           // 重算最小代价
//		}
//		return true;                                                                        // 成功
//	});
//	tab.set_function("cost", [](int x, int y) {                                             // 读单格代价
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return -1.0;                                         // 越界返回 -1
//		return (double)m->GetGrid({ x, y }).fprice;                                          // 读 fprice
//	});
//
//	tab.set_function("isWalk", [](int x, int y) {                                           // 该格能不能走
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return false;                                        // 越界当不能走
//		return m->IsWalk({ x, y });                                                          // 走工程实现
//	});
//
//	tab.set_function("setStart", [](int x, int y) {                                         // 设起点
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return false;                                        // 越界失败
//		{
//			MAPWLOCK();                                                                     // 写锁
//			m->SetBegin({ x, y }, false);                                                   // ★先清掉旧的起点（工程实现只清自己那格）
//			m->GetGridptr({ x, y }).hinder = false;                                         // 起点不能压着障碍
//			m->SetBegin({ x, y }, true);                                                    // 再设新的
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return true;                                                                        // 成功
//	});
//	tab.set_function("setGoal", [](int x, int y) {                                          // 设终点（逻辑同上）
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m || !m->InMap({ x, y })) return false;                                        // 越界失败
//		{
//			MAPWLOCK();                                                                     // 写锁
//			m->SetEnd({ x, y }, false);                                                     // 先清旧的终点
//			m->GetGridptr({ x, y }).hinder = false;                                         // 终点也不能是障碍
//			m->SetEnd({ x, y }, true);                                                      // 再设新的
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return true;                                                                        // 成功
//	});
//	tab.set_function("start", [](sol::this_state ts) {                                      // 读起点
//		sol::state_view sv(ts);                                                             // 包一层
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		glm::ivec2 p = m ? m->GetStart() : glm::ivec2(-1, -1);                              // 没有就 -1,-1
//		return MakePoint(sv, (float)p.x, (float)p.y);                                       // 返回 {x=,y=}
//	});
//	tab.set_function("goal", [](sol::this_state ts) {                                       // 读终点（同上）
//		sol::state_view sv(ts);                                                             // 包一层
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		glm::ivec2 p = m ? m->GetEnd() : glm::ivec2(-1, -1);                                // 没有就 -1,-1
//		return MakePoint(sv, (float)p.x, (float)p.y);                                       // 返回 {x=,y=}
//	});
//
//	tab.set_function("gridToWorld", [](sol::this_state ts, int x, int y) {                  // 格子 → 世界坐标
//		sol::state_view sv(ts);                                                             // 包一层
//		glm::vec2 w;                                                                        // 输出
//		if (!GridToWorld(x, y, w)) return MakePoint(sv, -1, -1);                            // 失败给 -1,-1
//		return MakePoint(sv, w.x, w.y);                                                     // 成功给世界坐标
//	});
//
//	tab.set_function("info", [](sol::this_state ts) {                                       // 地图概览
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table t = sv.create_table();                                                   // 结果表
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m) { t["exists"] = false; return t; }                                          // 没有地图
//		int obst = 0;                                                                       // 障碍数
//		double sum = 0.0;                                                                   // 代价总和
//		for (auto& g : m->mapgrids) { if (g.hinder) ++obst; sum += g.fprice; }              // 一遍扫完
//		t["exists"] = true;                                                                 // 有地图
//		t["name"] = m->name;                                                                // 名字
//		t["kind"] = m->GetMapMaskAny();                                                     // 类型
//		t["w"] = m->w;                                                                      // 宽
//		t["h"] = m->h;                                                                      // 高
//		t["obstacles"] = obst;                                                              // 障碍数
//		t["avgCost"] = m->mapgrids.empty() ? 0.0 : sum / (double)m->mapgrids.size();        // 平均代价
//		glm::ivec2 s = m->GetStart(), e = m->GetEnd();                                      // 起终点
//		t["start"] = MakePoint(sv, (float)s.x, (float)s.y);                                 // 起点
//		t["goal"] = MakePoint(sv, (float)e.x, (float)e.y);                                  // 终点
//		return t;                                                                           // 返回
//	});
//
//	tab.set_function("presetRandom", [](int w, int h, sol::optional<double> rate) {         // 随机预设地图
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m) return false;                                                               // 不支持
//		double r = rate ? *rate : 0.3;                                                      // 默认障碍率 30%
//		{
//			MAPWLOCK();                                                                     // 写锁
//			m->SetMapSize({ w, h });                                                        // 重建
//			for (int i = 0; i < (int)m->mapgrids.size(); ++i) {                             // 逐格填
//				m->mapgrids[i].rbp = { i % w, i / w };                                      // 记网格坐标
//				m->mapgrids[i].fprice = (float)(1 + (int)(detail::Rng()() % 4));             // 代价 1..4
//				m->mapgrids[i].hinder = std::uniform_real_distribution<double>(0, 1)(detail::Rng()) < r;  // 按概率放障碍
//				m->mapgrids[i].begin = m->mapgrids[i].end = false;                          // 清起终点标记
//			}
//			if (m->InMap({ 0, 0 })) m->GetGridptr({ 0, 0 }).hinder = false;                 // 起点别是障碍
//			if (m->InMap({ w - 1, h - 1 })) m->GetGridptr({ w - 1, h - 1 }).hinder = false; // 终点别是障碍
//			m->SetBegin({ 0, 0 }, true);                                                    // 起点 (0,0)
//			m->SetEnd({ w - 1, h - 1 }, true);                                              // 终点右下角
//			m->ComputeMinPrice();                                                           // 重算最小代价
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return true;                                                                        // 成功
//	});
//
//	tab.set_function("save", [](const std::string& path) {                                  // 保存地图
//		IMAP* m = CurMap();                                                                 // 当前地图
//		if (!m) return false;                                                               // 没有地图
//		return m->Save(UTG(path));                                                          // 会写成 path+地图名+".sav"
//	});
//
//	tab.set_function("exportCosts", [](const std::string& path) {                           // 导出代价表
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m) return false;                                                               // 不支持
//		std::ofstream ofs(UTG(path));                                                       // 打开文件
//		if (!ofs.is_open()) return false;                                                   // 打不开
//		for (auto& g : m->mapgrids)                                                         // 每行 "x y cost"
//			ofs << g.rbp.x << ' ' << g.rbp.y << ' ' << g.fprice << '\n';                    // 写一行
//		return true;                                                                        // 成功
//	});
//
//	tab.set_function("loadCosts", [](const std::string& path) {                             // 读取代价表
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		if (!m) return false;                                                               // 不支持
//		std::ifstream ifs(UTG(path));                                                       // 打开文件
//		if (!ifs.is_open()) return false;                                                   // 打不开
//		std::vector<double> nums;                                                           // 收集所有数字
//		std::string tok;                                                                    // 一个词
//		while (ifs >> tok) {                                                                // 逐词读
//			char* endp = nullptr;                                                           // 解析终点
//			double v = std::strtod(tok.c_str(), &endp);                                     // 试转数字
//			if (endp && *endp == '\0') nums.push_back(v);                                   // ★只收真数字（旧的 -1 占位会误删 -1 代价）
//		}
//		if (nums.empty()) return false;                                                     // 一个数都没有
//		{
//			MAPWLOCK();                                                                     // 写锁
//			if (nums.size() == m->mapgrids.size()) {                                        // 正好铺满 → 按行优先
//				for (size_t i = 0; i < nums.size(); ++i) m->mapgrids[i].fprice = (float)nums[i];  // 直接覆盖
//			}
//			else if (nums.size() % 3 == 0) {                                                // 三列 "x y cost"
//				for (size_t i = 0; i + 2 < nums.size(); i += 3) {                           // 每三个一组
//					int x = (int)nums[i], y = (int)nums[i + 1];                             // 坐标
//					if (m->InMap({ x, y })) m->GetGridptr({ x, y }).fprice = (float)nums[i + 2];  // 写入
//				}
//			}
//			else { MAPWUNLOCK(); return false; }                                            // 数量对不上
//			m->ComputeMinPrice();                                                           // 重算最小代价
//		}
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return true;                                                                        // 成功
//	});
//}

// =============================================================================
// 4.2 寻路：sim.alg.*
// =============================================================================

//inline void InitAlg(sol::table& tab) {
//	tab.set_function("list", [](sol::this_state ts) {                                       // 列出所有算法
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table out = sv.create_table();                                                 // 结果表
//		ProjectContext* proj = Proj();                                                      // 工程
//		if (!proj) return out;                                                              // 没工程
//		for (int i = 0; i < (int)proj->almod.ats.size(); ++i) {                             // 逐个算法
//			sol::table t = sv.create_table();                                               // 一条记录
//			t["mask"] = proj->almod.ats[i].mask;                                            // mask
//			t["name"] = proj->almod.ats[i].name;                                            // 名字
//			t["kindflag"] = proj->almod.ats[i].kindflag;                                    // 适配的地图类型
//			t["usable"] = CurMap() ? testMapUseAri(CurMap()->GetMapMaskAny(),
//				proj->almod.ats[i].kindflag) : false;                                       // 当前地图能不能用
//			out[i + 1] = t;                                                                 // 塞进数组
//		}
//		return out;                                                                         // 返回
//	});
//
//	tab.set_function("current", [] { return CurAri() ? CurAri()->arimask : 0; });           // 当前算法 mask
//	tab.set_function("currentName", [] {                                                    // 当前算法名
//		ProjectContext* proj = Proj();                                                      // 工程
//		IARI* ari = CurAri();                                                               // 算法
//		if (!proj || !ari) return std::string();                                            // 没就空串
//		int m = ari->arimask;                                                               // mask
//		if (m >= 1 && m <= (int)proj->almod.ats.size()) return proj->almod.ats[m - 1].name; // 查名字
//		return std::string();                                                               // 越界空串
//	});
//
//	tab.set_function("set", [](sol::object which) {                                         // 切换算法
//		ProjectContext* proj = Proj();                                                      // 工程
//		if (!proj || !CurMap()) return false;                                               // 缺东西
//		int mask = AlgoMaskFromObject(which);                                               // 解析 mask
//		if (!mask) { WarnLine("找不到该算法"); return false; }                              // 没找到
//		std::string kindflag = proj->almod.ats[mask - 1].kindflag;                          // 适配类型
//		if (!testMapUseAri(CurMap()->GetMapMaskAny(), kindflag)) {                          // 类型不匹配
//			WarnLine("算法与地图类型不匹配：" + proj->almod.ats[mask - 1].name);            // 记一条
//			return false;                                                                   // 失败
//		}
//		if (!switch_ari(mask)) return false;                                                // 调工程工厂
//		proj->almod.atmask = mask;                                                          // 同步 UI 记录
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
//		return true;                                                                        // 成功
//	});
//
//	tab.set_function("run", [] { return RunSyncOnce(); });                                  // 同步跑一次
//
//	tab.set_function("path", [](sol::this_state ts) {                                       // 取路径点
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table out = sv.create_table();                                                 // 结果表
//		PathResult<glm::ivec2> pr;                                                          // 数组型算法的结果
//		if (!FetchPres(pr)) return out;                                                     // 图/导航网格取不到，返回空表
//		LastPath().clear();                                                                 // 清缓存的路径
//		for (size_t i = 0; i < pr.points.size(); ++i) {                                     // 逐点
//			out[i + 1] = MakePoint(sv, (float)pr.points[i].x, (float)pr.points[i].y);       // 转成 {x=,y=}
//			LastPath().push_back(pr.points[i]);                                             // 同时缓存
//		}
//		return out;                                                                         // 返回
//	});
//
//	tab.set_function("stats", [](sol::this_state ts) {                                      // 统计信息
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table t = sv.create_table();                                                   // 结果表
//		PathResult<glm::ivec2> pr;                                                          // 结果
//		if (!FetchPres(pr)) { t["ok"] = false; return t; }                                  // 取不到
//		double ms = 0.0;                                                                    // 耗时
//		pr.GetTime(ms);                                                                     // 工程里自带计时
//		t["ok"] = true;                                                                     // 有结果
//		t["found"] = pr.finded;                                                             // 是否找到
//		t["success"] = pr.success;                                                          // 是否成功
//		t["nodes"] = (int)pr.points.size();                                                 // 路径点数
//		t["time_ms"] = ms;                                                                  // 耗时
//
//		int explored = 0;                                                                   // 探索节点数
//		if (IARI* ari = CurAri()) {                                                         // 有算法
//			std::any ea = ari->GetExploredNodesAny();                                       // 探索列表
//			if (auto e1 = std::any_cast<std::vector<glm::ivec2>>(&ea)) explored = (int)e1->size();  // 数组型
//			else if (auto e2 = std::any_cast<std::vector<int>>(&ea)) explored = (int)e2->size();     // 图/导航网格
//		}
//		t["explored"] = explored;                                                           // 填进去
//
//		sol::table algs = sv.create_table();                                                // 算法自报指标
//		if (IARI* ari = CurAri()) {                                                         // 有算法
//			auto list = ari->GetAlgs();                                                     // VectoAlg 列表
//			for (int i = 0; i < (int)list.size(); ++i) {                                    // 逐条
//				sol::table a = sv.create_table();                                           // 一条
//				a["name"] = list[i].name;                                                   // 指标名
//				a["value"] = list[i].value;                                                 // 指标值
//				algs[i + 1] = a;                                                            // 塞数组
//			}
//		}
//		t["alg"] = algs;                                                                    // 挂上
//		return t;                                                                           // 返回
//	});
//
//	tab.set_function("explored", [](sol::this_state ts) {                                   // 探索过的格子列表
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table out = sv.create_table();                                                 // 结果表
//		IARI* ari = CurAri();                                                               // 算法
//		if (!ari) return out;                                                               // 没有
//		std::any ea = ari->GetExploredNodesAny();                                           // 取列表
//		if (auto e1 = std::any_cast<std::vector<glm::ivec2>>(&ea)) {                        // 数组型
//			for (size_t i = 0; i < e1->size(); ++i)
//				out[i + 1] = MakePoint(sv, (float)(*e1)[i].x, (float)(*e1)[i].y);          // 转点
//		}
//		return out;                                                                         // 返回
//	});
//
//	tab.set_function("reset", [] {                                                          // 只重置缓存
//		if (IARI* ari = CurAri()) { ari->reset(); ari->clear(); }                           // 复位算法
//		if (Proj()) Proj()->runmsg.clear();                                                 // 清统计
//	});
//
//	tab.set_function("bench", [](sol::this_state ts, sol::table names, sol::optional<int> rounds) {  // 批量对比
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table out = sv.create_table();                                                 // 结果表
//		int n = rounds ? (std::max)(1, *rounds) : 1;                                        // 每种算法跑几次
//		int idx = 1;                                                                        // 输出下标
//		for (size_t i = 1; i <= names.size(); ++i) {                                        // 逐个算法名
//			int mask = AlgoMaskFromObject(names[i]);                                        // 解析 mask
//			if (!mask) continue;                                                            // 无效跳过
//			ProjectContext* proj = Proj();                                                  // 工程
//			if (!proj || !CurMap()) continue;                                               // 缺东西
//			if (!testMapUseAri(CurMap()->GetMapMaskAny(),
//				proj->almod.ats[mask - 1].kindflag)) continue;                              // 类型不匹配跳过
//			if (!switch_ari(mask)) continue;                                                // 切换失败跳过
//			proj->almod.atmask = mask;                                                      // 同步记录
//
//			double best = 1e18, sum = 0.0;                                                  // 最好/累计耗时
//			int nodes = 0, okCount = 0;                                                     // 节点数 / 成功次数
//			bool found = false;                                                             // 是否找到
//			for (int r = 0; r < n; ++r) {                                                   // 重复跑
//				if (!RunSyncOnce()) continue;                                               // 这次没跑成
//				PathResult<glm::ivec2> pr;                                                  // 结果
//				if (!FetchPres(pr)) continue;                                               // 取不到
//				double ms = 0.0;                                                            // 耗时
//				pr.GetTime(ms);                                                             // 取
//				best = (std::min)(best, ms);                                                // 更新最好
//				sum += ms;                                                                  // 累计
//				nodes = (int)pr.points.size();                                              // 节点数
//				found = pr.finded;                                                          // 结果
//				++okCount;                                                                  // 成功一次
//			}
//			sol::table t = sv.create_table();                                               // 一行结果
//			t["mask"] = mask;                                                               // mask
//			t["name"] = proj->almod.ats[mask - 1].name;                                     // 名字
//			t["runs"] = okCount;                                                            // 成功次数
//			t["best_ms"] = okCount ? best : 0.0;                                            // 最好耗时
//			t["avg_ms"] = okCount ? sum / okCount : 0.0;                                    // 平均耗时
//			t["nodes"] = nodes;                                                             // 路径点数
//			t["found"] = found;                                                             // 是否找到
//			out[idx++] = t;                                                                 // 塞数组
//		}
//		return out;                                                                         // 返回
//	});
//}

// =============================================================================
// 4.3 实体与移动：sim.unit.*
// =============================================================================

//inline void InitUnit(sol::table& tab) {
//	tab.set_function("create", [](sol::object opt) {                                        // 创建实体
//		Entity e;                                                                           // 新实体
//		e.id = NextEntityId()++;                                                            // 分配 id
//		if (opt.valid() && opt.get_type() == sol::type::table) {                            // 给了参数表
//			sol::table t = opt.as<sol::table>();                                            // 转表
//			sol::object ox = t.get<sol::object>("x");                                       // ★用表 get 取值：t["x"] 是代理，没有 as<>()
//			sol::object oy = t.get<sol::object>("y");                                       // 同上，取 y
//			if (ox.valid() && ox.is<double>() && oy.valid() && oy.is<double>())             // x、y 都是数字才认
//				e.pos = { (float)ox.as<double>(), (float)oy.as<double>() };                 // 写位置
//			sol::object os = t.get<sol::object>("speed");                                   // 取 speed
//			if (os.valid() && os.is<double>()) e.speed = (float)os.as<double>();            // 有就覆盖默认速度
//			sol::object op = t.get<sol::object>("pos");                                     // 取 pos（{x=,y=} 表）
//			if (op.valid() && op.get_type() == sol::type::table) {                          // 是表才解析
//				glm::vec2 p;                                                                // 临时点
//				if (ReadPoint(op, p)) e.pos = p;                                            // 解析成功就覆盖
//			}
//		}
//		Entities().push_back(e);                                                            // 入表
//		return e.id;                                                                        // 返回 id
//	});
//
//	tab.set_function("destroy", [](int id) {                                                // 销毁
//		auto& v = Entities();                                                               // 实体表
//		for (size_t i = 0; i < v.size(); ++i)                                               // 找到就删
//			if (v[i].id == id) { v.erase(v.begin() + i); return true; }                     // 删除
//		return false;                                                                       // 没找到
//	});
//	tab.set_function("clear", [] { Entities().clear(); return 0; });                        // 清空所有
//	tab.set_function("count", [] { return (int)Entities().size(); });                       // 实体数
//
//	tab.set_function("setPos", [](int id, double x, double y) {                             // 直接摆位置
//		Entity* e = FindEntity(id);                                                         // 找实体
//		if (!e) return false;                                                               // 没有
//		e->pos = { (float)x, (float)y };                                                    // 写位置
//		e->moving = false;                                                                  // 打断当前移动
//		return true;                                                                        // 成功
//	});
//	tab.set_function("getPos", [](sol::this_state ts, int id) {                             // 读位置
//		sol::state_view sv(ts);                                                             // 包一层
//		Entity* e = FindEntity(id);                                                         // 找实体
//		return e ? MakePoint(sv, e->pos.x, e->pos.y) : MakePoint(sv, -1, -1);               // 返回
//	});
//	tab.set_function("setSpeed", [](int id, double v) {                                     // 设速度
//		Entity* e = FindEntity(id);                                                         // 找实体
//		if (!e) return false;                                                               // 没有
//		e->speed = (float)(std::max)(0.0, v);                                               // 不允许负速度
//		return true;                                                                        // 成功
//	});
//	tab.set_function("isMoving", [](int id) { Entity* e = FindEntity(id); return e && e->moving; });   // 在走吗
//	tab.set_function("isArrived", [](int id) { Entity* e = FindEntity(id); return e && e->arrived; }); // 到了吗
//
//	tab.set_function("follow", [](sol::this_state ts, sol::variadic_args va) {              // 沿路径走
//		lua_State* L = ts;                                                                // ★同上
//		if (va.size() < 1) luaL_error(L, "unit.follow 需要实体 id");                        // 参数检查
//		int id = va[0].as<int>();                                                           // 实体 id
//		Entity* e = FindEntity(id);                                                         // 找实体
//		if (!e) return false;                                                               // 没有
//		MAP_2D_ARR1D* m = CurArrMap();                                                      // 数组地图
//		std::vector<glm::ivec2> grid;                                                       // 格子坐标路径
//		if (va.size() >= 2 && va[1].get_type() == sol::type::table) {                        // 显式给了路径
//			sol::table t = va[1].as<sol::table>();                                          // 转表
//			for (size_t i = 1; i <= t.size(); ++i) {                                        // 逐点
//				glm::vec2 p;                                                                // 临时点
//				if (ReadPoint(t[i], p)) grid.push_back({ (int)p.x, (int)p.y });              // 收进来
//			}
//		}
//		else {
//			grid = LastPath();                                                              // 用最近一次的路径
//		}
//		if (grid.empty()) { WarnLine("unit.follow: 还没有路径，先 sim.alg.run()"); return false; }  // 没路径
//		if (!m) { WarnLine("unit.follow: 只支持数组型地图"); return false; }                // 图/导航网格不支持
//		e->pts.clear();                                                                     // 清旧折线
//		for (auto& g : grid) e->pts.push_back(m->MapToWorld(g));                            // 格子 → 世界
//		e->seg = 0;                                                                         // 从第一段开始
//		e->arrived = false;                                                                 // 清到达标记
//		e->moving = e->pts.size() >= 2;                                                     // 两点以上才走
//		if (!e->pts.empty()) e->pos = e->pts[0];                                            // 从头开始
//		return e->moving;                                                                   // 返回是否开始移动
//	});
//
//	tab.set_function("all", [](sol::this_state ts) {                                        // 列出所有实体
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table out = sv.create_table();                                                 // 结果表
//		int i = 1;                                                                          // 下标
//		for (auto& e : Entities()) {                                                        // 逐实体
//			sol::table t = sv.create_table();                                               // 一条
//			t["id"] = e.id;                                                                 // id
//			t["x"] = e.pos.x;                                                               // x
//			t["y"] = e.pos.y;                                                               // y
//			t["speed"] = e.speed;                                                           // 速度
//			t["moving"] = e.moving;                                                         // 在走
//			t["arrived"] = e.arrived;                                                       // 到达
//			out[i++] = t;                                                                   // 塞数组
//		}
//		return out;                                                                         // 返回
//	});
//}

// =============================================================================
// 4.4 视图与调试：sim.render.*
// =============================================================================

//inline void InitRender(sol::table& tab) {
//	tab.set_function("showGrid", [](bool on) {                                              // 背景网格开关（工程真有这个）
//		sfmsg.settings.DRAWbacknets = on;                                                   // isDrawBackNet() 读它
//		sfmsg.mapuser.canvas_changed = true;                                                // 通知重画
//		return on;                                                                          // 回显
//	});
//	tab.set_function("isShowGrid", [] { return sfmsg.settings.DRAWbacknets; });             // 查当前状态
//
//	tab.set_function("showObstacle", [](bool on) {                                          // 障碍绘制开关
//		WarnLine("showObstacle: 引擎按 DrawFlag 全量绘制，没有独立开关（只记录状态）");     // 说清楚
//		return on;                                                                          // 回显
//	});
//	tab.set_function("showPath", [](bool on) {                                              // 路径绘制开关
//		WarnLine("showPath: 路径由算法 getVerts_Line 自动画，暂无独立开关");                // 说清楚
//		return on;                                                                          // 回显
//	});
//
//	tab.set_function("setColor", [](const std::string& name, double r, double g, double b,
//		sol::optional<double> a) {                                                          // 按名字改绘制颜色
//		for (auto& item : sfmsg.settings.drawItems) {                                       // 遍历颜色项
//			if (item.name == name) {                                                        // 名字对上
//				item.color = { (float)r, (float)g, (float)b, (float)(a ? *a : 1.0) };       // 写入颜色
//				sfmsg.mapuser.canvas_changed = true;                                        // 通知重画
//				return true;                                                                // 成功
//			}
//		}
//		WarnLine("setColor: 找不到颜色项 " + name);                                         // 没找到
//		return false;                                                                       // 失败
//	});
//	tab.set_function("color", [](sol::this_state ts, const std::string& name) {             // 读某个颜色
//		sol::state_view sv(ts);                                                             // 包一层
//		sol::table t = sv.create_table();                                                   // 结果表
//		for (auto& item : sfmsg.settings.drawItems) {                                       // 遍历
//			if (item.name == name) {                                                        // 命中
//				t["r"] = item.color.x; t["g"] = item.color.y;                               // RGB
//				t["b"] = item.color.z; t["a"] = item.color.w;                               // BA
//				return t;                                                                   // 返回
//			}
//		}
//		return t;                                                                           // 没找到给空表
//	});
//
//	tab.set_function("redraw", [] { sfmsg.mapuser.canvas_changed = true; });                // 手动触发重画
//}

// =============================================================================
// 4.5 配置设置：sim.set.*   （引擎设置读写 + 脚本自己的配置中心）
// =============================================================================

//inline nlohmann::json TableToJson(sol::table t, int depth = 0) {                            // Lua 表 → json
//	nlohmann::json j = nlohmann::json::object();                                            // 按对象存（键统一转字符串）
//	if (depth > 16) return j;                                                               // 防自引用
//	for (auto& kv : t) {                                                                    // 逐键
//		std::string key;                                                                    // 键名
//		if (kv.first.is<std::string>()) key = kv.first.as<std::string>();                   // 字符串键直接用
//		else if (kv.first.is<int>()) key = std::to_string(kv.first.as<int>());              // 数字键转字符串
//		else continue;                                                                      // 其它类型键跳过
//		sol::object v = kv.second;                                                          // 值
//		switch (v.get_type()) {
//		case sol::type::boolean: j[key] = v.as<bool>(); break;                              // bool
//		case sol::type::number:  j[key] = v.as<double>(); break;                            // 数字统一按 double 存
//		case sol::type::string:  j[key] = v.as<std::string>(); break;                       // 字符串
//		case sol::type::table:   j[key] = TableToJson(v.as<sol::table>(), depth + 1); break; // 嵌套表
//		default: break;                                                                     // 函数/线程等跳过
//		}
//	}
//	return j;                                                                               // 返回
//}
//
//inline sol::object JsonToLua(sol::state_view sv, const nlohmann::json& j, int depth = 0) {  // json → Lua 值
//	if (depth > 16) return sol::make_object(sv.lua_state(), sol::nil);                      // 防过深
//	if (j.is_boolean()) return sol::make_object(sv.lua_state(), j.get<bool>());             // bool
//	if (j.is_number()) return sol::make_object(sv.lua_state(), j.get<double>());            // 数字
//	if (j.is_string()) return sol::make_object(sv.lua_state(), j.get<std::string>());       // 字符串
//	if (j.is_array()) {                                                                     // 数组 → 1..n 的表
//		sol::table t = sv.create_table();                                                   // 新建表
//		for (size_t i = 0; i < j.size(); ++i) t[i + 1] = JsonToLua(sv, j[i], depth + 1);    // 逐元素
//		return sol::make_object(sv.lua_state(), t);                                         // 返回表
//	}
//	if (j.is_object()) {                                                                    // 对象 → 键值表
//		sol::table t = sv.create_table();                                                   // 新建表
//		for (auto it = j.begin(); it != j.end(); ++it) t[it.key()] = JsonToLua(sv, it.value(), depth + 1);  // 逐键
//		return sol::make_object(sv.lua_state(), t);                                         // 返回表
//	}
//	return sol::make_object(sv.lua_state(), sol::nil);                                      // null → nil
//}

//inline void InitSet(sol::table& tab) {
//	// ---- 引擎设置（映射到 sfmsg.settings，白名单，只改数值不触发 SDL/GL 调用）----
//	tab.set_function("engine", [](sol::this_state ts, sol::variadic_args va) -> sol::object {  // 读/写一项引擎设置
//		sol::state_view sv(ts);                                                              // 包一层
//		lua_State* L = sv.lua_state();                                                       // 裸 L
//		if (va.size() < 1) return sol::make_object(L, sol::nil);                             // 没给 key
//		std::string k = va[0].as<std::string>();                                             // 设置名
//		Settings& st = sfmsg.settings;                                                       // 工程设置
//		if (va.size() >= 2) {                                                                // 给了值 = 写
//			sol::object v = va[1];                                                           // 新值
//			if (k == "fps" && v.is<int>()) st.DRAWfps = v.as<int>();                         // 目标帧率
//			else if (k == "vsync" && v.is<bool>()) st.DRAWsyn = v.as<bool>();                // 垂直同步（要 UI 应用才生效）
//			else if (k == "aa" && v.is<bool>()) st.DRAWanti_aliasing = v.as<bool>();         // 抗锯齿
//			else if (k == "lineWidth" && v.is<double>()) st.DRAWline_size = (float)v.as<double>();  // 线宽
//			else if (k == "backGrid" && v.is<bool>()) st.DRAWbacknets = v.as<bool>();        // 背景网格
//			else if (k == "worldRange" && v.is<double>()) st.WORLDrange = (float)v.as<double>();    // 世界尺寸
//			else if (k == "uiZoom" && v.is<double>()) st.UIzoom = (float)v.as<double>();     // UI 缩放
//			else if (k == "uiMod" && v.is<int>()) st.UImod = v.as<int>();                    // UI 配色模式 0/1/2
//			else if (k == "logMax" && v.is<int>()) st.LOGmaxsize = v.as<int>();              // 日志上限条数
//			else if (k == "logSave" && v.is<bool>()) st.LOGvolsave = v.as<bool>();           // 退出时存日志
//			else if (k == "camZoomMin" && v.is<double>()) st.CAMzoom_range.x = (float)v.as<double>();  // 相机最小缩放
//			else if (k == "camZoomMax" && v.is<double>()) st.CAMzoom_range.y = (float)v.as<double>();  // 相机最大缩放
//			else return sol::make_object(L, sol::nil);                                       // 不认识的 key
//			sfmsg.mapuser.canvas_changed = true;                                             // 让 UI 重画
//			return v;                                                                        // 回显新值
//		}
//		if (k == "fps") return sol::make_object(L, st.DRAWfps);                              // 读帧率
//		if (k == "vsync") return sol::make_object(L, st.DRAWsyn);                            // 读垂直同步
//		if (k == "aa") return sol::make_object(L, st.DRAWanti_aliasing);                     // 读抗锯齿
//		if (k == "lineWidth") return sol::make_object(L, (double)st.DRAWline_size);          // 读线宽
//		if (k == "backGrid") return sol::make_object(L, st.DRAWbacknets);                    // 读背景网格
//		if (k == "worldRange") return sol::make_object(L, (double)st.WORLDrange);            // 读世界尺寸
//		if (k == "uiZoom") return sol::make_object(L, (double)st.UIzoom);                    // 读 UI 缩放
//		if (k == "uiMod") return sol::make_object(L, st.UImod);                              // 读配色模式
//		if (k == "logMax") return sol::make_object(L, st.LOGmaxsize);                        // 读日志上限
//		if (k == "logSave") return sol::make_object(L, st.LOGvolsave);                       // 读日志保存开关
//		if (k == "camZoomMin") return sol::make_object(L, (double)st.CAMzoom_range.x);       // 读最小缩放
//		if (k == "camZoomMax") return sol::make_object(L, (double)st.CAMzoom_range.y);       // 读最大缩放
//		return sol::make_object(L, sol::nil);                                                // 不认识的 key
//	});
//
//	tab.set_function("engineAll", [](sol::this_state ts) {                                   // 引擎设置快照
//		sol::state_view sv(ts);                                                              // 包一层
//		sol::table t = sv.create_table();                                                    // 结果表
//		Settings& st = sfmsg.settings;                                                       // 工程设置
//		t["fps"] = st.DRAWfps;                                                               // 帧率
//		t["vsync"] = st.DRAWsyn;                                                             // 垂直同步
//		t["aa"] = st.DRAWanti_aliasing;                                                      // 抗锯齿
//		t["lineWidth"] = (double)st.DRAWline_size;                                           // 线宽
//		t["backGrid"] = st.DRAWbacknets;                                                     // 背景网格
//		t["worldRange"] = (double)st.WORLDrange;                                             // 世界尺寸
//		t["uiZoom"] = (double)st.UIzoom;                                                     // UI 缩放
//		t["uiMod"] = st.UImod;                                                               // 配色模式
//		t["logMax"] = st.LOGmaxsize;                                                         // 日志上限
//		t["logSave"] = st.LOGvolsave;                                                        // 日志保存
//		t["camZoomMin"] = (double)st.CAMzoom_range.x;                                        // 最小缩放
//		t["camZoomMax"] = (double)st.CAMzoom_range.y;                                        // 最大缩放
//		sol::table cam = sv.create_table();                                                  // 相机移动范围
//		cam["x1"] = (double)st.CAMmotion_range.x; cam["y1"] = (double)st.CAMmotion_range.y;   // 左下
//		cam["x2"] = (double)st.CAMmotion_range.z; cam["y2"] = (double)st.CAMmotion_range.w;   // 右上
//		t["camRange"] = cam;                                                                 // 挂上
//		sol::table mm = sv.create_table();                                                   // 地图移动范围
//		mm["x1"] = (double)st.MAPmotion_range.x; mm["y1"] = (double)st.MAPmotion_range.y;     // 左下
//		mm["x2"] = (double)st.MAPmotion_range.z; mm["y2"] = (double)st.MAPmotion_range.w;     // 右上
//		t["mapRange"] = mm;                                                                  // 挂上
//		return t;                                                                            // 返回
//	});
//
//	tab.set_function("engineSave", [] { sfmsg.saveSettings(); return true; });               // 写回 config/settings.json
//	tab.set_function("engineLoad", [] { sfmsg.loadSettings(); return true; });               // 从 settings.json 读
//	tab.set_function("engineReset", [] {                                                     // 恢复默认配色/绘制色
//		sfmsg.settings.flash_uicolor();                                                      // 恢复控件配色
//		sfmsg.settings.flash_drawcolor();                                                    // 恢复绘制配色
//		sfmsg.mapuser.canvas_changed = true;                                                 // 通知重画
//	});
//
//	// ---- 脚本配置中心（存在 sim._cfg 这张 Lua 表里，不占 C++ 存储）----
//	auto cfgOf = [](sol::state_view sv) -> sol::table {                                      // 取/建配置表
//		sol::object simObj = sv.globals().get<sol::object>("sim");                           // ★取 sim（别写 sv["sim"]，隐式转会走 get<table&> 报错）
//		if (!simObj.valid() || simObj.get_type() != sol::type::table)                        // 没有 sim 表（不该发生）
//			return sv.create_table();                                                        // 退回一张空表
//		sol::table sim = simObj.as<sol::table>();                                            // 转成表
//		sol::object o = sim.get<sol::object>("_cfg");                                        // 现有配置表
//		if (!o.valid() || o.get_type() != sol::type::table) {                                // 没有就建
//			sim.set("_cfg", sv.create_table());                                              // 新建并写回
//			o = sim.get<sol::object>("_cfg");                                                // 重新取
//		}
//		return o.as<sol::table>();                                                           // 返回
//	};
//
//	tab.set_function("get", [cfgOf](sol::this_state ts, const std::string& key, sol::object def) {  // 读配置（带默认值）
//		sol::state_view sv(ts);                                                              // 包一层
//		sol::table cfg = cfgOf(sv);                                                          // 配置表
//		sol::object v = cfg.get<sol::object>(key);                                           // ★用 get：cfg[key] 是代理
//		if (v.valid() && v.get_type() != sol::type::nil) return v;                           // 有值就用它（nil 也算没有）
//		return def;                                                                          // 否则用默认值
//	});
//	tab.set_function("put", [cfgOf](sol::this_state ts, const std::string& key, sol::object v) {    // 写配置
//		sol::state_view sv(ts);                                                              // 包一层
//		cfgOf(sv).set(key, v);                                                               // ★用 set：别写 cfg[key] = v
//		return v;                                                                            // 回显
//	});
//	tab.set_function("default", [cfgOf](sol::this_state ts, const std::string& key, sol::object v) { // 只在缺省时写默认值
//		sol::state_view sv(ts);                                                              // 包一层
//		sol::table cfg = cfgOf(sv);                                                          // 配置表
//		sol::object old = cfg.get<sol::object>(key);                                         // 现有值（用 get）
//		if (!old.valid() || old.get_type() == sol::type::nil) cfg.set(key, v);               // 缺省（含 nil）才写
//		return cfg.get<sol::object>(key);                                                    // 回显最终值（返回 sol::object）
//	});
//	tab.set_function("apply", [cfgOf](sol::this_state ts, sol::table src) {                  // 批量写入
//		sol::state_view sv(ts);                                                              // 包一层
//		sol::table cfg = cfgOf(sv);                                                          // 配置表
//		int n = 0;                                                                           // 写了几项
//		for (auto& kv : src) { cfg.set(kv.first, kv.second); ++n; }                          // 逐键覆盖（用 set）
//		return n;                                                                            // 返回条数
//	});
//	tab.set_function("all", [cfgOf](sol::this_state ts) {                                    // 全部配置（副本）
//		sol::state_view sv(ts);                                                              // 包一层
//		return DeepCopy(sv, cfgOf(sv));                                                      // 深拷贝，避免脚本改到内部表
//	});
//	tab.set_function("clear", [cfgOf](sol::this_state ts) {                                  // 清空配置
//		sol::state_view sv(ts);                                                              // 包一层
//		cfgOf(sv).clear();                                                                   // 清表
//	});
//
//	tab.set_function("save", [cfgOf](sol::this_state ts, const std::string& path) {          // 配置存成 json
//		sol::state_view sv(ts);                                                              // 包一层
//		nlohmann::json j = TableToJson(cfgOf(sv));                                           // 表转 json
//		std::ofstream ofs(UTG(path));                                                        // 打开文件
//		if (!ofs.is_open()) return false;                                                    // 打不开
//		ofs << j.dump(2);                                                                    // 缩进 2 存
//		return true;                                                                         // 成功
//	});
//	tab.set_function("load", [cfgOf](sol::this_state ts, const std::string& path) {          // 从 json 读配置
//		sol::state_view sv(ts);                                                              // 包一层
//		std::ifstream ifs(UTG(path));                                                        // 打开文件
//		if (!ifs.is_open()) return false;                                                    // 打不开
//		nlohmann::json j;                                                                    // 目标
//		try { ifs >> j; }                                                                    // 解析（容错）
//		catch (...) { WarnLine("sim.set.load: json 解析失败 " + path); return false; }        // 解析失败
//		if (!j.is_object()) return false;                                                    // 顶层必须是对象
//		sol::table cfg = cfgOf(sv);                                                          // 配置表
//		for (auto it = j.begin(); it != j.end(); ++it)                                       // 逐键
//			cfg[it.key()] = JsonToLua(sv, it.value());                                       // 写入
//		return true;                                                                         // 成功
//	});
//}

// =============================================================================
// 4.6 总入口
// =============================================================================
inline void Register(sol::state& lua, sol::table& ps) {
	InitSim(lua, ps);                                                                       // sim.* 顶层
	sol::table alg = ps["alg"].get_or_create<sol::table>();                                 // sim.alg
	InitAlg(alg);                                                                           // 寻路接口
	sol::table map = ps["map"].get_or_create<sol::table>();                                 // sim.map
	InitMap(map);                                                                           // 地图接口
	sol::table render = ps["render"].get_or_create<sol::table>();                           // sim.render
	InitRender(render);                                                                     // 视图接口
	sol::table unit = ps["unit"].get_or_create<sol::table>();                               // sim.unit
	InitUnit(unit);                                                                         // 实体接口
	sol::table set = ps["set"].get_or_create<sol::table>();                                 // sim.set
	InitSet(set);                                                                           // 配置设置接口
	WarnLine("Lua 仿真 API 已注册（sim.alg / sim.map / sim.render / sim.unit / sim.set）"); // 注册完打一条
}

} // namespace LuaSim
