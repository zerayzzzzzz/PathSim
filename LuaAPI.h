#pragma once
#include"include.h"
#include <random>

bool switch_ari(int mask, bool IsScript);                                              // main.cpp 里的算法工厂，补个声明
bool create_map(int mask, int& cmask, bool IsScript, std::string name);

namespace luaapi {
	//一些基础工具
	inline ProjectContext* getProj() { return sfmsg.actProj.get(); }
	inline MapUser* getMU() { return &sfmsg.mapuser; }
	inline void Log(const std::string& str) { if (getProj())getProj()->logs.AddLog(str); }
	inline void Remind(const std::string& str) { if (getProj())getProj()->logs.AddRemind("[lua]" + str); }
	
	inline bool luath_Stop() { return getProj() && getProj()->lua.th_luastop.load(std::memory_order_relaxed); }

	inline nlohmann::json TableToJson(sol::table t, int depth = 0, std::vector<const void*>* seen = nullptr) {
		nlohmann::json j = nlohmann::json::object();
		if (depth > 16) return j;
		// 顶层调用时创建访问记录
		std::vector<const void*> local_seen;
		if (seen == nullptr) seen = &local_seen;
		const void* table_id = reinterpret_cast<const void*>(t.pointer());
		// 当前路径已经出现过，说明存在自引用
		for (const void* old_id : *seen) { if (old_id == table_id) { return j; } }
		seen->push_back(table_id);
		// 先统计字符串键和从 1 开始的连续整数键
		bool has_string_key = false;
		bool has_outside_array = false;
		size_t array_count = 0;
		for (auto& kv : t) {
			if (kv.first.is<std::string>()) {
				has_string_key = true;
				has_outside_array = true;
			}
			else if (kv.first.is<size_t>()) {
				size_t index = kv.first.as<size_t>();
				if (index >= 1) {
					if (index == array_count + 1) { array_count = index; }
					else { has_outside_array = true; }
				}
				else { has_outside_array = true; }
			}
			else { has_outside_array = true; }
		}
		// 没有字符串键、没有杂键，而且是 1..n 连续表：
		// 直接转换成 JSON 数组
		if (array_count > 0 && !has_string_key && !has_outside_array) {
			nlohmann::json array = nlohmann::json::array();
			for (size_t i = 1; i <= array_count; ++i) {
				sol::object v = t[i];
				switch (v.get_type()) {
				case sol::type::boolean: array.push_back(v.as<bool>()); break;
				case sol::type::number: array.push_back(v.as<double>()); break;
				case sol::type::string: array.push_back(v.as<std::string>()); break;
				case sol::type::table: array.push_back( TableToJson( v.as<sol::table>(), depth + 1, seen)); break;
				default:
					// 保持位置，不执行 push_back
					array.push_back(nullptr);
					break;
				}
			}
			seen->pop_back();
			return array;
		}
		// 普通对象：所有键统一转成字符串
		for (auto& kv : t) {
			std::string key;
			sol::object v = kv.second;
			if (kv.first.is<std::string>()) { key = kv.first.as<std::string>(); }
			else if (kv.first.is<size_t>()) { key = std::to_string(kv.first.as<size_t>()); }
			else if (kv.first.is<int>()) { key = std::to_string(kv.first.as<int>()); }
			else if (kv.first.is<double>()) { key = std::to_string(kv.first.as<double>()); }
			else {
				// boolean、function、thread 等键不写入 JSON
				continue;
			}
			switch (v.get_type()) {
			case sol::type::boolean: j[key] = v.as<bool>(); break;
			case sol::type::number: j[key] = v.as<double>(); break;
			case sol::type::string: j[key] = v.as<std::string>(); break;
			case sol::type::table: j[key] = TableToJson( v.as<sol::table>(), depth + 1, seen); break;
			default:
				// 函数、线程、userdata 等不写入
				break;
			}
		}

		seen->pop_back();
		return j;
	}
	inline sol::object JsonToLua(sol::state_view sv, const nlohmann::json& j, int depth = 0) {
		lua_State* L = sv.lua_state();
		if (depth > 16) return sol::make_object(L, sol::nil);
		if (j.is_null()) return sol::make_object(L, sol::nil);
		if (j.is_boolean()) return sol::make_object(L, j.get<bool>());
		if (j.is_number_integer()) return sol::make_object(L, j.get<int64_t>());
		if (j.is_number_unsigned()) return sol::make_object(L, j.get<uint64_t>());
		if (j.is_number_float()) return sol::make_object(L, j.get<double>());
		if (j.is_string()) return sol::make_object(L, j.get<std::string>());
		if (j.is_array()) {
			sol::table t = sv.create_table();
			for (size_t i = 0; i < j.size(); ++i) {
				// JSON null 赋值为 nil，相当于不创建该位置
				t[i + 1] = JsonToLua(sv, j[i], depth + 1);
			}
			return sol::make_object(L, t);
		}
		if (j.is_object()) {
			sol::table t = sv.create_table();
			for (auto it = j.begin(); it != j.end(); ++it) {
				t[it.key()] = JsonToLua(sv, it.value(), depth + 1);
			}
			return sol::make_object(L, t);
		}
		return sol::make_object(L, sol::nil);
	}

	inline IMAP* getMap() { return sfmsg.mapuser.GetMap(); }
	inline MAP_2D_ARR1D* getArrMap() {                                       // 数组型地图（2d4s/2d6s…），别的类型返回空
		return dynamic_cast<MAP_2D_ARR1D*>(getMap());                        // 图/导航网格会得到 nullptr
	}
	inline IARI* getAri() { return sfmsg.mapuser.GetAri(); }
	//获取lua和sol版本号
	inline std::string getLuaVersion() {
		sol::state lua;
		lua.open_libraries(sol::lib::base);
		sol::object ver_obj = lua["_VERSION"];
		if (ver_obj.is<std::string>()) {
			return ver_obj.as<std::string>();
		}
		return "unknown lua";
	}
	inline std::string getSolVersion() {
#ifdef SOL_VERSION_MAJOR
		return std::to_string(SOL_VERSION_MAJOR) + "." +
			std::to_string(SOL_VERSION_MINOR) + "." +
			std::to_string(SOL_VERSION_PATCH);
#else
		return "unknown sol";
#endif
	}

	inline sol::table MakePoint_2(sol::state_view sv, float x, float y) {      // 造一个 {x=,y=}
		sol::table t = sv.create_table(0, 3);                                // 哈希部分留 2 个槽
		t["x"] = x;                                                          // 写 x
		t["y"] = y;                                                          // 写 y
		return t;
	}
	inline sol::table MakePoint_3(sol::state_view sv, float x, float y, float z) {      // 造一个 {x=,y=,z=}
		sol::table t = sv.create_table(0, 3);                                // 哈希部分留 2 个槽
		t["x"] = x;                                                          // 写 x
		t["y"] = y;                                                          // 写 y
		t["z"] = z;                                                          // 写 y
		return t;
	}

	inline bool ReadPoint_2(const sol::object& o, glm::vec2& out) {             // 读 {x=,y=} 或 {1,2} 两种写法
		if (!o.valid() || o.get_type() != sol::type::table) return false;    // 不是表就不认
		sol::table t = o.as<sol::table>();                                   // 转成表
		sol::object ox = t.get<sol::object>("x");                            // ★表取值用 get：代理没有 as<>()
		sol::object oy = t.get<sol::object>("y");                            // 同上（命名字段）
		if (ox.valid() && oy.valid() && ox.is<double>() && oy.is<double>()) {
			out = { (float)ox.as<double>(), (float)oy.as<double>() };        // 命名字段命中
			return true;
		}
		sol::object i1 = t.get<sol::object>(1);                              // 再试数组下标 1
		sol::object i2 = t.get<sol::object>(2);                              // 数组下标 2
		if (i1.valid() && i2.valid() && i1.is<double>() && i2.is<double>()) {
			out = { (float)i1.as<double>(), (float)i2.as<double>() };        // 数组写法命中
			return true;
		}
		return false;                                                        // 两种都不是
	}
	inline bool ReadPoint_3(const sol::object& o, glm::vec3& out) {             // 读 {x=,y=} 或 {1,2} 两种写法
		if (!o.valid() || o.get_type() != sol::type::table) return false;    // 不是表就不认
		sol::table t = o.as<sol::table>();                                   // 转成表
		sol::object ox = t.get<sol::object>("x");                            // ★表取值用 get：代理没有 as<>()
		sol::object oy = t.get<sol::object>("y");                            // 同上（命名字段）
		sol::object oz = t.get<sol::object>("z");                            // 同上（命名字段）
		if (ox.valid() && oy.valid() && oz.valid() && ox.is<double>() && oy.is<double>() && oz.is<double>()) {
			out = { (float)ox.as<double>(), (float)oy.as<double>(), (float)oz.as<double>() };        // 命名字段命中
			return true;
		}
		sol::object i1 = t.get<sol::object>(1);                              // 再试数组下标 1
		sol::object i2 = t.get<sol::object>(2);                              // 数组下标 2
		sol::object i3 = t.get<sol::object>(3);
		if (i1.valid() && i2.valid() && i3.valid()  && i1.is<double>() && i2.is<double>() && i3.is<double>()) {
			out = { (float)i1.as<double>(), (float)i2.as<double>(), (float)i3.as<double>() };        // 数组写法命中
			return true;
		}
		return false;                                                        // 两种都不是
	}

	inline bool GridToWorld(int x, int y, glm::vec2& out) {                  // 格子坐标 → 世界坐标
		MAP_2D_ARR1D* m = getArrMap();                                       // 只有数组型有 MapToWorld
		if (!m || !m->InMap({ x, y })) return false;                         // 越界直接失败
		out = m->MapToWorld({ x, y });                                       // 2d4s 是恒等，等轴测会做变换
		return true;
	}

	namespace detail {//保存种子与引擎
		inline unsigned& RngSeed() { static unsigned s = 12345u; return s; }
		inline std::mt19937& Rng() { static std::mt19937 g(RngSeed()); return g; }
	}
	//获取当前时钟毫秒
	inline int64_t nowMs() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }
	//深拷贝表  递归拷贝
	inline sol::table deepCopy(sol::state_view sv, sol::table src, int depth = 0) {
		sol::table tab = sv.create_table();
		if (depth > 16)return tab;
		for (auto& kv : src) {
			sol::object k = kv.first;//键
			sol::object v = kv.second;//值
			if (v.get_type() == sol::type::table)tab[k] = deepCopy(sv, v.as<sol::table>(), depth + 1);
			else tab[k] = v;
		}
		return tab;
	}
	//休眠
	inline void sleep(double ms) {
		double time = ms;
		while (time > 0) {
			if (luath_Stop())return;//主线程点了终止脚本
			double slice = (std::min)(time, 20.0);//分片 每片最多10ms
			std::this_thread::sleep_for(std::chrono::milliseconds((int)slice));
			time -= slice;
		}
	}

	//移动实体
	struct Entity {
		int   id = 0;                                                        // 实体 id（自增）
		glm::vec2 pos = {};                                                  // 当前位置（世界坐标）
		float speed = 3.0f;                                                  // 移动速度：世界单位/秒
		float half = 1.0f;													 //体积半径
		bool  moving = false;                                                // 是否正在沿路径走
		bool  arrived = false;                                               // 是否已到达
		std::vector<glm::vec2> pts;                                          // 路径折线（世界坐标）
		size_t seg = 0;                                                      // 当前在第几段
	}; 
	
	inline std::vector<Entity>& Entities() { static std::vector<Entity> v; return v; }  // 全局实体表（只在脚本线程访问）
	inline int& NextEntityId() { static int id = 1; return id; }                        // id 自增器
	inline Entity* FindEntity(int id) {                                      // 按 id 找实体
		for (auto& e : Entities()) if (e.id == id) return &e;                // 线性查找够用
		return nullptr;                                                      // 没找到
	}
	inline void Advance(Entity& e, float dt) {                               // 沿折线推进 dt 秒
		if (!e.moving || e.pts.size() < 2) return;                           // 没在走或路径不足两点
		float remain = e.speed * dt;                                         // 这一帧能走的距离
		while (remain > 0.0f && e.moving) {                                  // 距离没走完就继续切段
			if (e.seg + 1 >= e.pts.size()) { e.moving = false; e.arrived = true; break; }  // 已经到最后一段
			glm::vec2 a = e.pts[e.seg], b = e.pts[e.seg + 1];                // 当前段起点/终点
			float len = glm::length(b - a);                                  // 段长
			if (len <= 1e-5f) { ++e.seg; continue; }                         // 退化段直接跳过
			float left = len - glm::length(e.pos - a);                       // 当前段还剩多少
			if (remain < left) {                                             // 走不完这一段
				e.pos += glm::normalize(b - a) * remain;                      // 按方向推进
				remain = 0.0f;                                               // 距离用完
			}
			else {                                                           // 能走完，进入下一段
				e.pos = b;                                                    // 直接落到端点
				remain -= left;                                               // 扣掉这一段
				++e.seg;                                                      // 段号前进
				if (e.seg + 1 >= e.pts.size()) { e.moving = false; e.arrived = true; }  // 到达终点
			}
		}
	}
	//这两个回调我不明白
	inline void FireUpdate(lua_State* L, double dt) {                        // 调脚本的 sim.onUpdate(dt)
		sol::state_view sv(L);                                               // 包一层 state_view
		sol::object o = sv.globals().get<sol::object>("sim");                // ★取 sim（别写 sv["sim"]，隐式转会走 get<table&>）
		if (!o.valid() || o.get_type() != sol::type::table) return;          // 没有 sim 表就跳过
		sol::object cb = o.as<sol::table>().get<sol::object>("_onUpdate");    // ★用 get 取回调（o.as<table>()["k"] 是代理）
		if (!cb.valid() || cb.get_type() != sol::type::function) return;     // 没设回调就跳过
		sol::protected_function_result r = cb.as<sol::protected_function>()(dt);  // 保护调用，避免异常穿栈
		if (!r.valid()) {                                                    // 回调报错
			sol::error e = r;                                                // 取错误
			Remind(std::string("_onUpdate 回调出错：") + e.what());         // 记日志，不打断整帧
		}
	}
	inline void FireArrive(lua_State* L, int id) {                           // 调脚本的 sim.onArrive(id)
		sol::state_view sv(L);                                               // 同上
		sol::object o = sv.globals().get<sol::object>("sim");                // ★取 sim
		if (!o.valid() || o.get_type() != sol::type::table) return;          // 没有就跳过
		sol::object cb = o.as<sol::table>().get<sol::object>("_onArrive");    // ★用 get 取回调
		if (!cb.valid() || cb.get_type() != sol::type::function) return;     // 没设就跳过
		sol::protected_function_result r = cb.as<sol::protected_function>()(id);  // 传入实体 id
		if (!r.valid()) {
			sol::error e = r;                                                // 取错误
			Remind(std::string("_onArrive 回调出错：") + e.what());         // 记日志
		}
	}
	inline int StepWorld(lua_State* L, double dt) {                          // 推进一帧：移动 + 回调
		if (dt <= 0.0) return 0;                                             // 非法 dt 直接返回
		int arrivedCount = 0;                                                // 本帧到达数
		for (auto& e : Entities()) {                                         // 遍历所有实体
			bool wasMoving = e.moving;                                       // 记下之前的状态
			Advance(e, (float)dt);                                           // 推进一步
			if (wasMoving && !e.moving && e.arrived) {                       // 这一帧刚好走完
				++arrivedCount;                                              // 计数
				FireArrive(L, e.id);                                         // 触发到达回调
			}
		}
		FireUpdate(L, dt);                                                   // 每帧都触发更新回调
		return arrivedCount;                                                 // 返回到达数
	}

	//内置算法操作 记得加锁
	inline bool RunSyncOnce() {                                              // 在脚本线程里同步跑完整一次寻路
		ProjectContext* proj = getProj();                                       // 工程
		if (!proj) return false;                                             // 没工程
		IARI* ari = getAri();                                                // 算法实例
		IMAP* imap = getMap();                                               // 地图
		if (!ari || !imap) return false;                                     // 没算法/没地图

		proj->alth_pause();                                                  // 先让 UI 的异步线程停手
		std::any mapAny = imap;                                              // 算法要 IMAP* 的 any
		std::any startAny = imap->GetStartAny();                             // 起点用地图里的
		std::any goalAny = imap->GetEndAny();                                // 终点同理

		bool ok = false;                                                     // 结果
		{
			if (ari->SetAriAny(mapAny, startAny, goalAny)) {                 // 灌数据成功才跑
				bool aborted = false;                                        // 是否被中途中止
				int steps = 0;                                               // 步数计数
				while (!aborted) {											// 单步循环（和 UI 的驱动方式一致）
					ARIWLOCK();
					if (!ari->StepAny()) break;
					ARIWUNLOCK();
					if ((++steps & 63) == 0 && luath_Stop()) aborted = true;  // 每 64 步查一次停止
				}
				if (!aborted) {                                              // 没被中止
					ARIWLOCK();
					ari->clear();                                            // 清临时集合
					ari->FindPathAny();                                      // 生成路径
					ok = true;                                               // 标记成功
					ARIWUNLOCK();
				}
			}
		}
		if (ok && proj) {                                                    // 同步到 UI 的状态栏
			proj->runmsg.findmod = 2;                                        // 0未开始/1进行中/2结束
			if (ari->IsTP())proj->runmsg.getend = true;						 // 假定找到（真正的结果在 PathResult）
		}
		return ok;                                                           // 返回是否跑完
	}  
	template <typename T>
	inline bool FetchPres(PathResult<T>& out) {                              // 取一次 PathResult<T>
		IARI* ari = getAri();                                                // 当前算法
		if (!ari) return false;                                              // 没有就算了
		std::any a = ari->GetPresAny();                                      // 基类返回 any
		if (auto p = std::any_cast<PathResult<T>>(&a)) { out = *p; return true; }  // 类型对上就取出
		return false;                                                        // 类型不对（图/导航网格的 PResT 是 int）
	}
	inline std::vector<glm::ivec3>& LastPath() { static std::vector<glm::ivec3> v; return v; }  // 最近一次路径，供 unit.follow 默认用
	inline std::vector<glm::ivec3>& LastExplored() { static std::vector<glm::ivec3> v; return v; }

	//渲染相关	
	inline std::vector<std::string>& getShaderFlag() { static std::vector<std::string>shaderflag = {}; return shaderflag; }
	inline std::string& getABEFlag() { static std::string abeflag = {}; return abeflag; }
	inline std::vector<DrawFlag>& getDrawFlag() { static std::vector<DrawFlag> drawcfg = {}; return drawcfg; }
	inline std::vector<customDrawFlag>& getDrawFlag_custom() { static std::vector<customDrawFlag>cdrawcfg = {}; return cdrawcfg; }
	inline std::string& getCameraFlag() { static std::string camflag = "cam"; return camflag; }
	inline std::vector<CameraMsg>& getCameracfg() { static std::vector<CameraMsg> cameracfg = {}; return cameracfg; }

	struct funcmsgs { std::string name = {}; std::string func = {}; };
	inline std::vector<funcmsgs>& getFuncmsgs() { 
		static std::vector<funcmsgs>funcms = {
		{"sim.version",        "输出当前 Lua 与 sol 版本到脚本输出"},
		{"sim.getFuncs",       "返回函数清单表"},
		{"sim.assertTrue",     "条件为假时抛出 Lua 错误，可附带提示信息"},
		{"sim.assertEq",       "两值不相等时抛出 Lua 错误，可附带提示信息"},
		{"sim.warn",           "向运行日志写入一条提示"},
		{"sim.clearPrint",     "清空脚本输出面板"},
		{"sim.print",          "向脚本输出打印任意个值，用制表符分隔"},
		{"sim.wait",           "阻塞等待指定毫秒数，可被停止打断"},
		{"sim.time",           "返回当前 Unix 时间戳（毫秒）"},
		{"sim.time_str",       "返回当前时间的可读字符串"},
		{"sim.seed",           "设置随机数种子"},
		{"sim.randf",          "返回 [0,1) 区间随机小数"},
		{"sim.randi",          "返回 [min,max] 区间随机整数，min/max 颠倒会自动交换"},
		{"sim.copy",           "深拷贝一个表（递归，最多 16 层）"},
		{"sim.each",           "遍历表并对每个键值调用 fn(k, v)"},
		{"sim.merge",          "深拷贝 a 后合并 b 的键值，返回新表"},
		{"sim.len",            "返回表中所有键值对的数量"},
		{"sim.keys",           "返回表所有键组成的数组"},
		{"sim.onUpdate",       "设置每帧更新回调 fn(dt)"},
		{"sim.onArrive",       "设置实体到达回调 fn(id)"},
		{"sim.update",         "手动推进一帧（移动实体并触发回调），返回到达实体数"},
		{"sim.spin",           "按真实时间自动推进若干秒（可指定 fps，默认 60），可被停止打断"},
		{"sim.state",          "返回寻路/地图/算法/实体等状态快照"},
		//23
		{"sim.alg.play",             "继续 UI 异步寻路"},
		{"sim.alg.pause",            "暂停 UI 异步寻路"},
		{"sim.alg.stepOnce",         "单步执行一次 UI 异步寻路"},
		{"sim.alg.reset",            "重置算法并清空运行统计"},
		{"sim.alg.run",              "同步运行一次寻路，返回是否执行完成"},
		{"sim.alg.list",             "返回所有算法列表（mask/name/maps_vector/usable）"},
		{"sim.alg.current",          "返回当前算法的 mask，未选择返回 0"},
		{"sim.alg.currentName",      "返回当前算法的名称"},
		{"sim.alg.switch",           "按 mask 切换算法，返回是否成功"},
		{"sim.alg.path_builtin",     "返回最近一次内置寻路的路径点（需传相机名如 'cam'）"},
		{"sim.alg.explored_builtin", "返回内置算法已探索的节点数组"},
		{"sim.alg.stats_builtin",    "返回内置算法统计（ok/found/success/nodes/time_ms/explored/alg）"},
		{"sim.alg.bench_builtin",    "依次切换算法同步跑多轮，返回耗时对比表"},
		{"sim.alg.stats_script",     "把脚本算法的统计项写入运行统计（字段 name/ovalue/sameline/savedigit）"},
		{"sim.alg.path_script",      "把脚本算法路径写入 LastPath 缓存（点含 x/y/z）"},
		{"sim.alg.explored_script",  "把脚本算法探索节点写入 LastExplored 缓存"},
		{"sim.alg.writeIntoList",    "把脚本算法注册进工程算法列表（name/explain/maps_vector/scriptPath）"},
		{"sim.alg.delAlgbyList",     "按名称从工程算法列表删除脚本算法"},
		//18
		{"sim.map.createAMap",      "按地图类型 mask 创建地图，可指定名称"},
		{"sim.map.deleteAMap",      "按名称删除地图"},
		{"sim.map.switch",          "按名称切换当前显示的地图"},
		{"sim.map.list",            "返回所有地图类型列表（mask/name）"},
		{"sim.map.current",         "返回当前地图类型 mask，没有返回 0"},
		{"sim.map.currentName",     "返回当前地图类型名称"},
		{"sim.map.clist",           "返回当前工程所有地图名称数组"},
		{"sim.map.name",            "返回当前地图名称"},
		{"sim.map.setName",         "重命名当前地图"},
		{"sim.map.kind",            "返回当前地图类型标识"},
		{"sim.map.exists",          "判断当前是否有地图"},
		{"sim.map.size",            "返回数组地图尺寸 {w=,h=}，非数组地图为 0"},
		{"sim.map.w",               "返回数组地图宽度，非数组地图为 0"},
		{"sim.map.h",               "返回数组地图高度，非数组地图为 0"},
		{"sim.map.setSize",         "重设数组地图尺寸（单轴范围 1..512）"},
		{"sim.map.inMap",           "判断坐标是否在地图范围内"},
		{"sim.map.setObstacle",     "设置/清除指定格子的障碍"},
		{"sim.map.isObstacle",      "判断指定格子是否为障碍"},
		{"sim.map.clearObstacles",  "清除全部障碍，可同时统一通行代价，返回清除数量"},
		{"sim.map.setCost",         "设置单格通行代价"},
		{"sim.map.cost",            "读取单格通行代价，越界返回 -1"},
		{"sim.map.isWalk",          "判断单格是否可通行，越界返回 false"},
		{"sim.map.setStart",        "设置起点（清旧起点，并取消该格障碍）"},
		{"sim.map.setGoal",         "设置终点（清旧终点，并取消该格障碍）"},
		{"sim.map.start",           "读取起点坐标 {x=,y=}"},
		{"sim.map.goal",            "读取终点坐标 {x=,y=}"},
		{"sim.map.gridToWorld",     "格子坐标转世界坐标，失败返回 -1,-1"},
		{"sim.map.info",            "返回数组地图概览（名称/类型/尺寸/障碍数/平均代价/起终点）"},
		{"sim.map.presetRandom",    "生成随机预设地图（宽/高/障碍率/最低代价/代价轮数）"},
		{"sim.map.save",            "保存当前地图为 path+地图名+.sav"},
		{"sim.map.writeIntoList",   "把脚本地图注册进工程地图类型列表（name/explain/scriptPath）"},
		{"sim.map.delMapbyList",    "按名称从工程地图类型列表删除脚本地图"},
		//32
		{"sim.render.setShaderFlag",      "用源码或文件创建脚本着色器（name/vert/frag/geom/ispath）"},
		{"sim.render.setABEFlag",         "切换当前绘制批次（ABE）名称"},
		{"sim.render.setDrawcfg",         "注册 Lua 渲染配置（名称/点类型 1..2/图形 1三角 2点 3线）"},
		{"sim.render.setDrawcfgBycustom", "按配置表注册自定义着色器绘制（cfgflag/shaderflag/postype/shaderkind/vertexSize/possize/typesize/vs）"},
		{"sim.render.setDrawcfg_uniform", "设置自定义绘制配置的 uniform（cfgflag/uniformName/type/value）"},
		{"sim.render.createCamera",       "创建一个相机"},
		{"sim.render.switchCamera",       "更换使用相机（更换后除目标相机外的其它相机皆设为停用状态）"},
		{"sim.render.getShaderFlag",      "返回已提交的脚本着色器名称数组"},
		{"sim.render.getABEFlag",         "返回当前 ABE 名称"},
		{"sim.render.getDrawcfg",         "返回所有内置 Lua 渲染配置数组"},
		{"sim.render.getCameracfg",       "返回所有 Lua 创建的相机信息"},
		{"sim.render.nowCamera",          "返回当前正在使用的相机名称"},
		{"sim.render.getModdle",          "返回地图视图中心与缩放 {x,y,zoom}"},
		{"sim.render.getSide",            "返回地图可视区域裁剪边界 {minX,minZ,maxX,maxZ}"},
		{"sim.render.getView",            "返回当前相机 view 矩阵（16 个 float，列主序）"},
		{"sim.render.getProj",            "返回当前相机 projection 矩阵（16 个 float，列主序）"},
		{"sim.render.pushVerts",          "向指定渲染配置提交顶点数据（poss/color/cfgflag/posf，posf 1位置 2圆点 3int 4float）"},
		{"sim.render.delShader",          "按名称删除脚本着色器"},
		{"sim.render.delABE",			  "删除当前 Lua ABE"},
		{"sim.render.delCamera",		  "按名称删除 Lua 相机"},
		{"sim.render.showGrid",           "开关背景网格并刷新"},
		{"sim.render.isShowGrid",         "查询背景网格开关状态"},
		{"sim.render.showObstacleValue",  "开关障碍代价显示并刷新"},
		{"sim.render.isShowObstacleValue","查询障碍代价显示开关"},
		{"sim.render.getColorsList",      "返回全部可调颜色项（name/flag）"},
		{"sim.render.setColor",           "按颜色编号设置 RGBA"},
		{"sim.render.color",              "按颜色编号读取 {r,g,b,a}"},
		{"sim.render.redraw",             "手动触发地图重绘"},
		//14
		{"sim.unit.create",    "创建实体并返回 id，参数表支持 x/y 或 pos={x,y}、speed"},
		{"sim.unit.destroy",   "销毁指定 id 的实体，返回是否找到"},
		{"sim.unit.clear",     "清空全部实体"},
		{"sim.unit.count",     "返回实体数量"},
		{"sim.unit.setPos",    "直接设置实体位置并停止当前移动"},
		{"sim.unit.getPos",    "读取实体位置 {x=,y=}，不存在返回 -1,-1"},
		{"sim.unit.setSpeed",  "设置实体移动速度，负数按 0 处理"},
		{"sim.unit.isMoving",  "判断实体是否正在移动"},
		{"sim.unit.isArrived", "判断实体是否已到达终点"},
		{"sim.unit.follow",    "让实体沿最近路径或指定路径移动（cameraflag, id, 可选路径）"},
		{"sim.unit.all",       "返回全部实体数组（id/x/y/speed/moving/arrived）"},
		//11
		{"sim.set.engine",      "读/写引擎设置（fps/vsync/aa/lineWidth/backGrid/obsvalue/worldRange/uiZoom/uiMod/logMax/logSave/camZoomMin/camZoomMax），只传 key 为读"},
		{"sim.set.engineAll",   "返回全部引擎设置快照（含 camRange/mapRange）"},
		{"sim.set.engineSave",  "把引擎设置写回 config/settings.json"},
		{"sim.set.engineLoad",  "从 config/settings.json 读取引擎设置"},
		{"sim.set.engineReset", "恢复默认 UI 配色与绘制配色"},
		{"sim.set.get",         "读取脚本配置，缺省时返回 def"},
		{"sim.set.put",         "写入脚本配置并回显"},
		{"sim.set.default",     "仅当该配置项缺省时写入默认值"},
		{"sim.set.apply",       "批量写入配置表，返回写入项数"},
		{"sim.set.all",         "返回脚本配置表的深拷贝"},
		{"sim.set.clear",       "清空脚本配置表"},
		{"sim.set.save",        "把脚本配置另存为 JSON 文件"},
		{"sim.set.load",        "从 JSON 文件载入配置并覆盖"}
		//13
		};
		return funcms; }

	inline void Init_Alg(sol::state& lua, sol::table& tab) {
		tab.set_function("play", [] { if (getProj()) getProj()->alth_start(); });                     // 继续 UI 异步跑
		tab.set_function("pause", [] { if (getProj()) getProj()->alth_pause(); });                    // 暂停
		tab.set_function("stepOnce", [] { if (getProj()) getProj()->alth_ronce(); });                 // 单步
		tab.set_function("reset", [] {                                                          // 重置仿真
			if (getProj()) { getProj()->alth_reset(); getProj()->runmsg.clear(); }                      // 复位算法 + 清统计
			if (getMap()) sfmsg.mapuser.canvas_changed = true;                                 // 让 UI 重画
			});
		//完整跑一次算法：单步跑完统计数据+完整跑统计时间
		tab.set_function("run", [] { return RunSyncOnce(); });                                  // 同步跑一次

		tab.set_function("list", [](sol::this_state ts) {
			sol::state_view sv(ts);                                                             // 包一层
			sol::table out = sv.create_table();                                                 // 结果表
			ProjectContext* proj = getProj();                                                      // 工程
			if (!proj) return out;                                                              // 没工程
			for (int i = 0; i < (int)proj->almod.ats.size(); ++i) {                             // 逐个算法
				sol::table t = sv.create_table();                                               // 一条记录
				t["mask"] = proj->almod.ats[i].mask;                                            // mask
				t["name"] = proj->almod.ats[i].name;                                            // 名字
				sol::table arr = sv.create_table();
				for (int n = 0; n < proj->almod.ats[i].maps.size(); ++n) {                      // 适配的地图类型
					arr[n + 1] = proj->almod.ats[i].maps[n];
				}
				t["maps"] = arr;
				t["usable"] = getMap() ? testMapUseAri(getMap()->mapmask, proj->almod.ats[i].maps) : false;// 当前地图能不能用
				out[i + 1] = t;                                                                 // 塞进数组
			}
			return out;                                                                         // 返回
			});
		tab.set_function("current", [] { return getAri() ? getAri()->arimask : 0; });           // 当前算法 mask
		tab.set_function("currentName", [] {                                                    // 当前算法名
			ProjectContext* proj = getProj();                                                      // 工程
			IARI* ari = getAri();                                                               // 算法
			if (!proj || !ari) return std::string();                                            // 没就空串
			int m = ari->arimask;                                                               // mask
			if (m >= 1 && m <= (int)proj->almod.ats.size()) return proj->almod.ats[m - 1].name; // 查名字
			return std::string();                                                               // 越界空串
			});
		//切换算法
		tab.set_function("switch", [](sol::optional<int> f) {                                         // 切换算法
			ProjectContext* proj = getProj();                                                      // 工程
			if (!proj || !getMap()) return false;                                               // 缺东西
			int mask = f ? *f : 0;
			if (mask <= 0 || mask > proj->almod.ats.size()) { Remind("输入标识无效"); return false; }
			if (!testMapUseAri(getMap()->mapmask, proj->almod.ats[mask - 1].maps)) {                          // 类型不匹配
				Remind("算法与地图类型不匹配：map_" +std::to_string(getMap()->mapmask)+" " + proj->mapmod.kinds[getMap()->mapmask - 1].kindname +
					" ari_" + std::to_string(mask) + " " + proj->almod.ats[mask - 1].name);		// 记一条
				return false;                                                                   // 失败
			}
			if (!switch_ari(mask, proj->almod.ats[mask - 1].IsScript)) return false;            // 调工程工厂
			proj->almod.atmask = mask;                                                          // 同步 UI 记录
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
			return true;                                                                        // 成功
			});
		//获得路径点数组
		tab.set_function("path_builtin", [](sol::this_state ts, std::string cameraflag) {                // 取路径点
			sol::state_view sv(ts);                                                             // 包一层
			sol::table out = sv.create_table();                                                 // 结果表
			PathResult<glm::ivec2> pr2;                                                          // 数组型算法的结果
			if (FetchPres(pr2)) {
				LastPath().clear();                                                                 // 清缓存的路径
				for (size_t i = 0; i < pr2.points.size(); ++i) {                                     // 逐点
					out[i + 1] = MakePoint_2(sv, (float)pr2.points[i].x, (float)pr2.points[i].y);       // 转成 {x=,y=}
					LastPath().push_back(getiVec3byCS({ pr2.points[i].x,pr2.points[i].y }, cameras.getCoorSys(cameraflag)));// 同时缓存
				}
				return out;																			// 返回
			}
			return out;                                                     // 图/导航网格取不到，返回空表
			});
		tab.set_function("explored_builtin", [](sol::this_state ts) {                                   // 探索过的格子列表
			sol::state_view sv(ts);                                                             // 包一层
			sol::table out = sv.create_table();                                                 // 结果表
			IARI* ari = getAri();                                                               // 算法
			if (!ari) return out;                                                               // 没有
			std::any ea = ari->GetExploredNodesAny();                                           // 取列表
			if (auto e1 = std::any_cast<std::vector<glm::ivec2>>(&ea)) {                        // 数组型
				for (size_t i = 0; i < e1->size(); ++i)
					out[i + 1] = MakePoint_2(sv, (float)(*e1)[i].x, (float)(*e1)[i].y);          // 转点
			}
			else if (auto e1 = std::any_cast<std::vector<glm::ivec3>>(&ea)) {
				for (size_t i = 0; i < e1->size(); ++i)
					out[i + 1] = MakePoint_3(sv, (float)(*e1)[i].x, (float)(*e1)[i].y, (float)(*e1)[i].z);
			}
			else if (auto e1 = std::any_cast<std::vector<int>>(&ea)) {
				for (size_t i = 0; i < e1->size(); ++i)
					out[i + 1] = (*e1)[i];
			}
			else {
				if (logs)logs->AddRemind("探索节点类型不为 ivec2/ivec3");
			}
			return out;                                                                         // 返回
			});
		//获取统计信息
		tab.set_function("stats_builtin", [](sol::this_state ts) {                                      // 统计信息
			sol::state_view sv(ts);                                                             // 包一层
			sol::table t = sv.create_table();                                                   // 结果表
			PathResult<glm::ivec2> pr;                                                          // 结果
			if (!FetchPres(pr)) { t["ok"] = false; return t; }                                  // 取不到
			double ms = 0.0;                                                                    // 耗时
			pr.GetTime(ms);                                                                     // 工程里自带计时
			t["ok"] = true;                                                                     // 有结果
			t["found"] = pr.finded;                                                             // 是否找到
			t["success"] = pr.success;                                                          // 是否成功
			t["nodes"] = (int)pr.points.size();                                                 // 路径点数
			t["time_ms"] = ms;                                                                  // 耗时

			int explored = 0;                                                                   // 探索节点数
			if (IARI* ari = getAri()) {                                                         // 有算法
				std::any ea = ari->GetExploredNodesAny();                                       // 探索列表
				if (auto e1 = std::any_cast<std::vector<glm::ivec2>>(&ea)) explored = (int)e1->size();  // 数组型
				else if (auto e2 = std::any_cast<std::vector<glm::ivec3>>(&ea)) explored = (int)e2->size();     // 图/导航网格
				else if (auto e3 = std::any_cast<std::vector<int>>(&ea)) explored = (int)e3->size();     // 图/导航网格
			}
			t["explored"] = explored;                                                           // 填进去

			sol::table algs = sv.create_table();                                                // 算法自报指标
			if (IARI* ari = getAri()) {                                                         // 有算法
				auto list = ari->GetAlgs();                                                     // VectoAlg 列表
				for (int i = 0; i < (int)list.size(); ++i) {                                    // 逐条
					sol::table a = sv.create_table();                                           // 一条
					a["name"] = list[i].name;                                                   // 指标名
					a["value"] = list[i].value;                                                 // 指标值
					algs[i + 1] = a;                                                            // 塞数组
				}
			}
			t["alg"] = algs;                                                                    // 挂上
			return t;                                                                           // 返回
			});
		//这里记得加脚本算法的运行实现
		//运行多个算法多次统计并获取信息
		tab.set_function("bench_builtin", [](sol::this_state ts, sol::table masks, sol::optional<int> rounds) {  // 批量对比
			sol::state_view sv(ts);                                                             // 包一层
			sol::table out = sv.create_table();                                                 // 结果表
			int n = rounds ? (std::max)(1, *rounds) : 1;                                        // 每种算法跑几次
			int idx = 1;                                                                        // 输出下标
			for (size_t i = 1; i <= masks.size(); ++i) {                                        // 逐个算法名
				int mask = masks[i];															// 解析 mask
				if (!mask) continue;                                                            // 无效跳过
				ProjectContext* proj = getProj();                                                  // 工程
				if (!proj || !getMap()) continue;                                               // 缺东西
				if (!testMapUseAri(getMap()->mapmask, proj->almod.ats[mask - 1].maps)) continue;// 类型不匹配跳过
				if (!switch_ari(mask, proj->almod.ats[mask - 1].IsScript)) continue;                                                // 切换失败跳过
				proj->almod.atmask = mask;                                                      // 同步记录

				double best = 1e18, sum = 0.0;                                                  // 最好/累计耗时
				int nodes = 0, okCount = 0;                                                     // 节点数 / 成功次数
				bool found = false;                                                             // 是否找到
				for (int r = 0; r < n; ++r) {                                                   // 重复跑
					if (!RunSyncOnce()) continue;                                               // 这次没跑成
					PathResult<glm::ivec2> pr;                                                  // 结果
					if (!FetchPres(pr)) continue;                                               // 取不到
					double ms = 0.0;                                                            // 耗时
					pr.GetTime(ms);                                                             // 取
					best = (std::min)(best, ms);                                                // 更新最好
					sum += ms;                                                                  // 累计
					nodes = (int)pr.points.size();                                              // 节点数
					found = pr.finded;                                                          // 结果
					++okCount;                                                                  // 成功一次
				}
				sol::table t = sv.create_table();                                               // 一行结果
				t["mask"] = mask;                                                               // mask
				t["name"] = proj->almod.ats[mask - 1].name;                                     // 名字
				t["runs"] = okCount;                                                            // 成功次数
				t["best_ms"] = okCount ? best : 0.0;                                            // 最好耗时
				t["avg_ms"] = okCount ? sum / okCount : 0.0;                                    // 平均耗时
				t["nodes"] = nodes;                                                             // 路径点数
				t["found"] = found;                                                             // 是否找到
				out[idx++] = t;                                                                 // 塞数组
			}
			return out;                                                                         // 返回
			});

		//脚本算法相关
		tab.set_function("stats_script", [](sol::table t) {
			if (!t.valid() || t.get_type() != sol::type::table) return;
			std::vector<VectoAlg>algmsg = {};
			for (auto& kv : t) {
				sol::object v = kv.second;
				if (v.get_type() == sol::type::table) {
					VectoAlg vta = {};
					sol::table inner = v.as<sol::table>();
					sol::object oname = inner.get<sol::object>("name");
					sol::object ovalue = inner.get<sol::object>("ovalue");
					sol::object osameline = inner.get<sol::object>("sameline");
					sol::object osavedigit = inner.get<sol::object>("savedigit");
					if (oname.valid() && ovalue.valid() && osameline.valid() && osavedigit.valid() &&
						oname.is<std::string>() && ovalue.is<double>() && osameline.is<bool>() && osavedigit.is<int>()) {
						vta = { oname.as<std::string>(), ovalue.as<double>(),osameline.as<bool>(), osavedigit.as<int>() };
					}
					else {
						sol::object iname = inner.get<sol::object>(1);
						sol::object ivalue = inner.get<sol::object>(2);
						sol::object isameline = inner.get<sol::object>(3);
						sol::object isavedigit = inner.get<sol::object>(4);
						if (iname.valid() && ivalue.valid() && isameline.valid() && isavedigit.valid() &&
							iname.is<std::string>() && ivalue.is<double>() && isameline.is<bool>() && isavedigit.is<int>()) {
							vta = { iname.as<std::string>(), ivalue.as<double>(),isameline.as<bool>(), isavedigit.as<int>() };
						}
					}
					algmsg.emplace_back(vta);
				}
			}
			getProj()->runmsg.setAlgmsg(algmsg);
			});
		tab.set_function("path_script", [](sol::table t) {
			if (!t.valid() || t.get_type() != sol::type::table) return;
			LastPath().clear();
			for (auto& kv : t) {
				sol::object v = kv.second;
				if (v.get_type() == sol::type::table) {
					sol::table inner = v.as<sol::table>();
					sol::object x = inner.get<sol::object>("x");
					sol::object y = inner.get<sol::object>("y");
					sol::object z = inner.get<sol::object>("z");
					if (x.valid() && y.valid() && z.valid() &&
						x.is<int>() && y.is<int>() && z.is<int>()) {
						LastPath().push_back({ x.as<int>(), y.as<int>(), z.as<int>() });
					}
					else {
						sol::object ix = inner.get<sol::object>(1);
						sol::object iy = inner.get<sol::object>(2);
						sol::object iz = inner.get<sol::object>(3);
						if (ix.valid() && iy.valid() && iz.valid() &&
							ix.is<int>() && iy.is<int>() && iz.is<int>()) {
							LastPath().push_back({ ix.as<int>(), iy.as<int>(), iz.as<int>() });
						}
					}
				}
			}
			});
		tab.set_function("explored_script", [](sol::table t) {                                   // 探索过的格子列表
			if (!t.valid() || t.get_type() != sol::type::table) return;
			LastExplored().clear();
			for (auto& kv : t) {
				sol::object v = kv.second;
				if (v.get_type() == sol::type::table) {
					sol::table inner = v.as<sol::table>();
					sol::object x = inner.get<sol::object>("x");
					sol::object y = inner.get<sol::object>("y");
					sol::object z = inner.get<sol::object>("z");
					if (x.valid() && y.valid() && z.valid() &&
						x.is<int>() && y.is<int>() && z.is<int>()) {
						LastExplored().push_back({ x.as<int>(), y.as<int>(), z.as<int>() });
					}
					else {
						sol::object ix = inner.get<sol::object>(1);
						sol::object iy = inner.get<sol::object>(2);
						sol::object iz = inner.get<sol::object>(3);
						if (ix.valid() && iy.valid() && iz.valid() &&
							ix.is<int>() && iy.is<int>() && iz.is<int>()) {
							LastExplored().push_back({ ix.as<int>(), iy.as<int>(), iz.as<int>() });
						}
					}
				}
			}
			});

		tab.set_function("writeIntoList", [](sol::this_state ts, sol::optional<std::string> name, sol::optional<std::string> explain, sol::optional<std::vector<int>> kindflag, sol::optional<std::string> scriptPath) {
			if (!name.has_value()) { if (logs)logs->AddRemind("空算法名！"); return; }
			if (!kindflag.has_value()) { if (logs)logs->AddRemind("空算法类型！"); return; }
			if (!scriptPath.has_value()) { if (logs)logs->AddRemind("空算法脚本文件地址！"); return; }
			getProj()->almod.writeIn(name.value(), explain.value(), kindflag.value(), scriptPath.value());
			getProj()->saveProj(UTG(sfmsg.Projpath + sfmsg.nowproj + '/'));
			});
		tab.set_function("delAlgbyList", [](sol::this_state ts, sol::optional<std::string> name) {
			if (!name.has_value()) { if (logs)logs->AddRemind("空算法名！"); return; }
			int mask = getProj()->almod.delAAlg(name.value());
			if (mask) {
				getProj()->saveProj(UTG(sfmsg.Projpath + sfmsg.nowproj + '/'));
				getProj()->alth_reset();
				if (getMU()) {
					getMU()->flashAriMasks(mask);
					getProj()->alth_switch(getMU()->GetAri() ? getMU()->GetAri() : nullptr);
				}
				THLOCK();
				getProj()->runmsg.clear();
			}
			});

	}
	inline void Init_Map(sol::state& lua, sol::table& tab) {
		tab.set_function("createAMap", [](sol::optional<int> mask, sol::optional<std::string> name) {
			if (!getProj()) { Remind("当前项目为空"); return false; }
			int mapmask = mask ? *mask : (Remind("输入的地图标识不符"),0);
			if (mapmask == 0)return false;
			if (mask > getProj()->mapmod.kinds.size()) { Remind("输入的地图标识不符"); return false; }
			std::string mapname = name ? *name : (Remind("输入的地图名称无效，已自动命名"), std::string());
			static int createcnt = 1;
			if (mapname.empty())mapname = "sc" + std::to_string(createcnt);
			bool IsSc = false;
			if (create_map(mapmask, createcnt, getProj()->mapmod.kinds[mapmask - 1].IsScript, mapname)) { createcnt++; return true; }
			else return false;
			});
		tab.set_function("deleteAMap", [](sol::optional<std::string> name) {
			ProjectContext* proj = getProj();
			if (!proj) return false;
			std::string mapname = name ? *name : std::string();
			if (mapname.empty()) { Remind("空地图名"); return false; }
			std::vector<std::string>names = sfmsg.mapuser.GetMapsList();
			int mask = -1;
			for (int i = 0; i < names.size(); ++i) { if (names[i] == mapname) { mask = i; break; } }
			if (mask != -1) { sfmsg.mapuser.DelMap(mask); return true; }
			else return false;
			});
		tab.set_function("switch", [](sol::optional<std::string> name) {
			ProjectContext* proj = getProj();
			if (!proj) return false;
			std::string mapname = name ? *name : std::string();
			if (mapname.empty()) { Remind("空地图名"); return false; }
			std::vector<std::string>names = sfmsg.mapuser.GetMapsList();
			int mask = -1;
			for (int i = 0; i < names.size(); ++i) { if (names[i] == mapname) { mask = i; break; } }
			if (mask != -1) { sfmsg.mapuser.draw = mask; return true; }
			else return false;
			});

		tab.set_function("list", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			ProjectContext* proj = getProj();
			if (!proj) return out;
			for (int i = 0; i < (int)proj->mapmod.kinds.size(); ++i) {
				sol::table t = sv.create_table();
				t["mask"] = proj->mapmod.kinds[i].mask;
				t["name"] = proj->mapmod.kinds[i].kindname;
				out[i + 1] = t;
			}
			return out;
			});
		tab.set_function("current", [] { return getMap() ? getMap()->mapmask : 0; });
		tab.set_function("currentName", [] {
			ProjectContext* proj = getProj();
			IMAP* map = getMap();
			if (!proj || !map) return std::string();
			int m = map->mapmask;
			if (m >= 1 && m <= (int)proj->mapmod.kinds.size()) return proj->mapmod.kinds[m - 1].kindname;
			return std::string();
			});
		tab.set_function("clist", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			ProjectContext* proj = getProj();
			if (!proj) return out;
			std::vector<std::string>names = sfmsg.mapuser.GetMapsList();
			for (int i = 0; i < (int)names.size(); ++i) { out[i + 1] = names[i]; }
			return out;
			});

		tab.set_function("name", [] { return getMap() ? getMap()->name : std::string(); });    // 地图名
		tab.set_function("setName", [](const std::string& n) { if (getMap()) getMap()->name = n; });  // 改名
		tab.set_function("kind", [] { return getMap() ? getMap()->mapmask : int(); }); // "2d4s" 之类
		tab.set_function("exists", [] { return getMap() != nullptr; });                        // 有没有地图

		tab.set_function("size", [](sol::this_state ts) {                                      // {w=,h=}
			sol::state_view sv(ts);                                                            // 包一层
			sol::table t = sv.create_table();                                                  // 结果表
			MAP_2D_ARR1D* m = getArrMap();                                                     // 数组地图
			if (m) { t["w"] = m->w; t["h"] = m->h; }                                            // 有地图就填
			else { t["w"] = 0; t["h"] = 0; }                                                    // 没有填 0
			return t;                                                                          // 返回
			});
		tab.set_function("w", [] { MAP_2D_ARR1D* m = getArrMap(); return m ? m->w : 0; });      // 只要宽
		tab.set_function("h", [] { MAP_2D_ARR1D* m = getArrMap(); return m ? m->h : 0; });      // 只要高

		tab.set_function("setSize", [](sol::this_state ts, int w, int h) {                      // 重设尺寸（会清空内容）
			lua_State* L = ts;                                                                // ★同上
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m) {
				Remind("当前地图不是数组型地图");
				luaL_error(L, "当前地图不是数组型地图");
			}// 别的类型不支持
			if (w <= 0 || h <= 0 || w > 512 || h > 512) {                                        // 防呆
				Remind("地图尺寸非法: " + std::to_string(w) + " x " + std::to_string(h) + "（1..512）");
				luaL_error(L, "地图尺寸非法: %d x %d（1..512）", w, h);                          // 抛错
			}
			{
				MAPWLOCK();                                                                     // 按 EditMap 的约定加写锁
				m->SetMapSize({ w, h });                                                        // 重建网格
				m->ComputeMinPrice();                                                           // 重算最小代价
			}
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI 重建顶点
			return true;                                                                        // 成功
			});

		tab.set_function("inMap", [](int x, int y) {                                            // 坐标是否在地图内
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			return m && m->InMap({ x, y });                                                     // 命中才 true
			});

		tab.set_function("setObstacle", [](int x, int y, bool on) {                             // 设/清障碍
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y }) || m->IsBegin({ x,y }) || m->IsEnd({ x,y })) return false;                                        // 越界失败
			{
				MAPWLOCK();                                                                     // 写锁
				m->GetGridptr({ x, y }).hinder = on;                                            // hinder 就是障碍位
			}
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
			return true;                                                                        // 成功
			});
		tab.set_function("isObstacle", [](int x, int y) {                                       // 是否障碍
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y })) return false;                                        // 越界当没有
			return m->GetGrid({ x, y }).hinder;                                                 // 读 hinder
			});
		tab.set_function("clearObstacles", [](sol::optional<int> cost) {                        // 清所有障碍（可选顺带刷代价）
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m) return 0;                                                                   // 没有就 0
			float c = cost ? *cost : float();
			if (c < 1) { Remind("代价小于1"); return 0; }
			int n = 0;                                                                          // 清了几个
			{
				MAPWLOCK();                                                                     // 写锁
				for (auto& g : m->mapgrids) {                                                   // 遍历所有格
					if (g.hinder) { g.hinder = false; ++n; }                                    // 清障碍并计数
					if (cost) g.fprice = c;                                          // 顺带统一代价
				}
				m->ComputeMinPrice();                                                           // 重算最小代价
			}
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
			return n;                                                                           // 返回清理个数
			});

		tab.set_function("setCost", [](int x, int y, double v) {                                // 设单格通行代价
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y }) || v < 1) return false;                                        // 越界失败
			{
				MAPWLOCK();                                                                     // 写锁
				m->GetGridptr({ x, y }).fprice = (float)v;                                      // 写代价
				if(getMU())getMU()->canvas_changed = true;
				m->ComputeMinPrice();                                                           // 重算最小代价
			}
			return true;                                                                        // 成功
			});
		tab.set_function("cost", [](int x, int y) {                                             // 读单格代价
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y })) return -1.0;                                         // 越界返回 -1
			return (double)m->GetGrid({ x, y }).fprice;                                          // 读 fprice
			});

		tab.set_function("isWalk", [](int x, int y) {                                           // 该格能不能走
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y })) return false;                                        // 越界当不能走
			return m->IsWalk({ x, y });                                                          // 走工程实现
			});

		tab.set_function("setStart", [](int x, int y) {                                         // 设起点
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y })) return false;                                        // 越界失败
			{
				MAPWLOCK();                                                                     // 写锁
				for (auto& g : m->mapgrids) { g.begin = false; }                                // ★先清掉旧的起点（工程实现只清自己那格）
				m->GetGridptr({ x, y }).hinder = false;                                         // 起点不能压着障碍
				m->SetBegin({ x, y }, true);                                                    // 再设新的
			}
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
			return true;                                                                        // 成功
			});
		tab.set_function("setGoal", [](int x, int y) {                                          // 设终点（逻辑同上）
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m || !m->InMap({ x, y })) return false;                                        // 越界失败
			{
				MAPWLOCK();                                                                     // 写锁
				for (auto& g : m->mapgrids) { g.end = false; }                                  // 先清旧的终点
				m->GetGridptr({ x, y }).hinder = false;                                         // 终点也不能是障碍
				m->SetEnd({ x, y }, true);                                                      // 再设新的
			}
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
			return true;                                                                        // 成功
			});
		tab.set_function("start", [](sol::this_state ts) {                                      // 读起点
			sol::state_view sv(ts);                                                             // 包一层
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			glm::ivec2 p = m ? m->GetStart() : glm::ivec2(-1, -1);                              // 没有就 -1,-1
			return MakePoint_2(sv, (float)p.x, (float)p.y);                                       // 返回 {x=,y=}
			});
		tab.set_function("goal", [](sol::this_state ts) {                                       // 读终点（同上）
			sol::state_view sv(ts);                                                             // 包一层
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			glm::ivec2 p = m ? m->GetEnd() : glm::ivec2(-1, -1);                                // 没有就 -1,-1
			return MakePoint_2(sv, (float)p.x, (float)p.y);                                       // 返回 {x=,y=}
			});

		tab.set_function("gridToWorld", [](sol::this_state ts, int x, int y) {                  // 格子 → 世界坐标
			sol::state_view sv(ts);                                                             // 包一层
			glm::vec2 w;                                                                        // 输出
			if (!GridToWorld(x, y, w)) return MakePoint_2(sv, -1, -1);                            // 失败给 -1,-1
			return MakePoint_2(sv, w.x, w.y);                                                     // 成功给世界坐标
			});

		tab.set_function("info", [](sol::this_state ts) {                                       // 地图概览
			sol::state_view sv(ts);                                                             // 包一层
			sol::table t = sv.create_table();                                                   // 结果表
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m) { t["exists"] = false; return t; }                                          // 没有地图
			int obst = 0;                                                                       // 障碍数
			double sum = 0.0;                                                                   // 代价总和
			for (auto& g : m->mapgrids) { if (g.hinder) ++obst; sum += g.fprice; }              // 一遍扫完
			t["exists"] = true;                                                                 // 有地图
			t["name"] = m->name;                                                                // 名字
			t["kind"] = m->mapmask;			                                                    // 类型
			t["w"] = m->w;                                                                      // 宽
			t["h"] = m->h;                                                                      // 高
			t["obstacles"] = obst;                                                              // 障碍数
			t["avgCost"] = m->mapgrids.empty() ? 0.0 : sum / (double)m->mapgrids.size();        // 平均代价
			glm::ivec2 s = m->GetStart(), e = m->GetEnd();                                      // 起终点
			t["start"] = MakePoint_2(sv, (float)s.x, (float)s.y);                                 // 起点
			t["goal"] = MakePoint_2(sv, (float)e.x, (float)e.y);                                  // 终点
			return t;                                                                           // 返回
			});

		tab.set_function("presetRandom", [](int w, int h, sol::optional<double> rate, sol::optional<double> min, sol::optional<int> round) {         // 随机预设地图
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			if (!m) return false;                                                               // 不支持
			int roun = round ? *round : 4;
			double r = rate ? *rate : 0.3;                                                      // 默认障碍率 30%
			float minc = min ? *min : 1;
			if (w <= 0 || w > 512 || h <= 0 || h > 512 || roun <= 0 || r < 0 || r>1 || minc < 0) { Remind("参数不合法：presetRandom"); return false; }
			{
				MAPWLOCK();                                                                     // 写锁
				m->SetMapSize({ w, h });                                                        // 重建
				for (int i = 0; i < (int)m->mapgrids.size(); ++i) {                             // 逐格填
					m->mapgrids[i].rbp = { i % w, i / w };                                      // 记网格坐标
					m->mapgrids[i].fprice = (float)(1 + (float)(detail::Rng()() % (int)roun + minc));             // 代价 1..4
					m->mapgrids[i].hinder = std::uniform_real_distribution<double>(0, 1)(detail::Rng()) < r;  // 按概率放障碍
					m->mapgrids[i].begin = m->mapgrids[i].end = false;                          // 清起终点标记
				}
				if (m->InMap({ 0, 0 })) m->GetGridptr({ 0, 0 }).hinder = false;                 // 起点别是障碍
				if (m->InMap({ w - 1, h - 1 })) m->GetGridptr({ w - 1, h - 1 }).hinder = false; // 终点别是障碍
				m->SetBegin({ 0, 0 }, true);                                                    // 起点 (0,0)
				m->SetEnd({ w - 1, h - 1 }, true);                                              // 终点右下角
				m->ComputeMinPrice();                                                           // 重算最小代价
			}
			sfmsg.mapuser.canvas_changed = true;                                                // 通知 UI
			return true;                                                                        // 成功
			});

		tab.set_function("save", [](const std::string& path) {                                  // 保存地图
			IMAP* m = getMap();                                                                 // 当前地图
			if (!m) return false;                                                               // 没有地图
			return m->Save(UTG(path));                                                          // 会写成 path+地图名+".sav"
			});

		//脚本地图

		tab.set_function("writeIntoList", [](sol::this_state ts, sol::optional<std::string> name, sol::optional<std::string> explain, sol::optional<std::string> scriptPath) {
			if (!name.has_value()) { if (logs)logs->AddRemind("空地图名！"); return; }
			if (!scriptPath.has_value()) { if (logs)logs->AddRemind("空地图脚本文件地址！"); return; }
			getProj()->mapmod.writeIn(name.value(), explain.value(), scriptPath.value());
			getProj()->saveProj(UTG(sfmsg.Projpath + sfmsg.nowproj + '/'));
			});
		tab.set_function("delMapbyList", [](sol::this_state ts, sol::optional<std::string> name) {
			if (!name.has_value()) { if (logs)logs->AddRemind("空地图名！"); return; }
			int mask = getProj()->mapmod.delAMap(name.value());
			if (mask) {
				getProj()->saveProj(UTG(sfmsg.Projpath + sfmsg.nowproj + '/'));
				getProj()->alth_reset();
				if (getMU()) {
					getMU()->flashMapMasks(mask);
					getProj()->alth_switch(getMU()->GetAri() ? getMU()->GetAri() : nullptr);
				}
				THLOCK();
				getProj()->runmsg.clear();
			}
			});

	}
	inline void Init_Render(sol::state& lua, sol::table& tab) {
		//向C++传点
		tab.set_function("setShaderFlag", [](sol::optional<std::string> n, sol::optional<std::string> v, sol::optional<std::string> f, sol::optional<std::string> g,bool ispath) {
			if (!n.has_value()) { Remind("着色器标识传输错误"); return false; }
			if (!v.has_value() || !f.has_value() || !g.has_value()) { Remind("顶点、片段或几何着色器字符传输错误"); return false; }
			std::string name = *n;
			std::string vert = *v;
			std::string frag = *f;
			std::string geom = *g;
			if (name.empty()) { Remind("着色器标识为空"); return false; }
			if (vert.empty() || frag.empty()) { Remind("顶点或片段着色器字符为空"); return false; }
			shaders.pushOpeToQueue(4, 2, name, {}, {}, 0, 0, nullptr, 0, vert, frag, geom, ispath);
			getShaderFlag().push_back(name);
			return true;
			});
		tab.set_function("setABEFlag", [](sol::optional<std::string> f) {
			std::string flag = f ? *f : std::string();
			if (flag.empty()) { Remind("空配置名称"); return false; }
			shaders.pushOpeToQueue(1, 2, flag);
			getABEFlag() = flag;
			return true;
			});
		tab.set_function("setDrawcfg", [](sol::optional<std::string> name, sol::optional<int> posf, sol::optional<int> shaderf) {
			std::string flag = name ? *name : std::string();
			if (flag.empty()) { Remind("空配置名称"); return false; }
			int posflag = posf ? *posf : int();
			if (posflag != 1 && posflag != 2 && posflag != 5) { Remind("点类型不匹配"); return false; }
			int shaderflag = shaderf ? *shaderf : int();
			if (shaderflag != 1 && shaderflag != 2 && shaderflag != 3 && shaderflag != 4) { Remind("绘制图形类型不匹配"); return false; }
			std::vector<DrawFlag>& dfs = getDrawFlag();
			for (int i = 0; i < dfs.size(); ++i) { if (dfs[i].flag == flag) { Remind("重名渲染配置"); return false; } }
			DrawFlag df = {};
			df.flag = flag;
			df.typeflag = *PosTypeFlagFromInt(posflag);
			df.shaderflag = *ShaderKindFlagFromInt(shaderflag);
			df.whereget = 3;//三是lua线程
			dfs.emplace_back(df);
			if (df.shaderflag==ShaderKindFlag::Triangle) {
				shaders.pushOpeToQueue(2, 2, getABEFlag(), df.flag, {
					{0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
					{1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
					900, sizeof(Vertex));
				posvecs.pushVerts(df.flag, df.typeflag, 2);
			}
			else if(df.shaderflag == ShaderKindFlag::Line) {
				shaders.pushOpeToQueue(2, 2, getABEFlag(), df.flag, {
					{0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
					{1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
					800, sizeof(Vertex));
				posvecs.pushVerts(df.flag, df.typeflag, 2);
			}
			else if (df.shaderflag == ShaderKindFlag::Point) {
				shaders.pushOpeToQueue(2, 2, getABEFlag(), df.flag, {
					{0, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), 0},
					{1, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), offsetof(Vert_Point,conter)},
					{2, 4, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), offsetof(Vert_Point,color)} },
					50, sizeof(Vert_Point));
				posvecs.pushVerts(df.flag, df.typeflag, 2);
			}
			else if (df.shaderflag == ShaderKindFlag::Text) {
				shaders.pushOpeToQueue(2, 2, getABEFlag(), df.flag, {
					{0, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), 0},
					{1, 2, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), offsetof(Vert_Text,uv)},
					{2, 4, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), offsetof(Vert_Text,color)} },
					900, sizeof(Vert_Text));
				posvecs.pushVerts(df.flag, df.typeflag, 2);
			}
			return true;
			});
		tab.set_function("setDrawcfgBycustom", [](sol::object obj) {
			if (!obj.is<sol::table>()) { Remind("配置参数错误：不是表"); return false; }
			sol::table t = obj.as<sol::table>();

			int ptf = 0;
			int skf = 0;
			int vertexElems = 0;

			std::string drawflag = {};
			std::string shaderflag = {};
			std::vector<GL_ABE::VaoSetter>vs = {};
			int possize = 0;
			int typesize = 0;
			//现阶段先不考虑ebo的使用了

			for (auto& kv : t) {
				if (kv.first.is<std::string>()) {
					std::string key = kv.first.as<std::string>();
					if (key == "cfgflag")drawflag = kv.second.as<std::string>();
					if (key == "shaderflag")shaderflag = kv.second.as<std::string>();
					if (key == "postype")ptf = kv.second.as<int>();
					if (key == "shaderkind")skf = kv.second.as<int>();
					if (key == "vertexSize")vertexElems = kv.second.as<int>();
					if (key == "vs") {
						sol::table value = kv.second.as<sol::table>();
						for (auto& kvt : value) {
							GL_ABE::VaoSetter gvs = {};
							if (kvt.second.get_type() == sol::type::table) {
								sol::table val = kvt.second.as<sol::table>();

								gvs.location = val[1].get<int>();
								gvs.size = val[2].get<int>();

								std::string typeflag = val[3].get<std::string>();
								if (typeflag == "int")gvs.mod = GL_INT;
								else if (typeflag == "float")gvs.mod = GL_FLOAT;
								else { Remind("VAO 数据类型设置失败"); return false; }

								gvs.normal = val[4].get<bool>();
								gvs.stride = val[5].get<int>();
								gvs.offset = val[6].get<GLsizeiptr>();
							}
							else { Remind("VaoSetter 读取表配置失败"); return false; }
							vs.emplace_back(gvs);
						}
					}
					if (key == "possize")possize = kv.second.as<int>();
					if (key == "typesize")typesize = kv.second.as<int>();
				}
				else if (kv.first.is<int>()) {
					int key = kv.first.as<int>();
					if (key == 1)drawflag = kv.second.as<std::string>();
					if (key == 2)shaderflag = kv.second.as<std::string>();
					if (key == 3)ptf = kv.second.as<int>();
					if (key == 4)skf = kv.second.as<int>();
					if (key == 5)vertexElems = kv.second.as<int>();
					if (key == 6) {
						sol::table value = kv.second.as<sol::table>();
						for (auto& kvt : value) {
							GL_ABE::VaoSetter gvs = {};
							if (kvt.second.get_type() == sol::type::table) {
								sol::table val = kvt.second.as<sol::table>();

								gvs.location = val[1].get<int>();
								gvs.size = val[2].get<int>();

								std::string typeflag = val[3].get<std::string>();
								if (typeflag == "int")gvs.mod = GL_INT;
								else if (typeflag == "float")gvs.mod = GL_FLOAT;
								else { Remind("VAO 数据类型设置失败"); return false; }

								gvs.normal = val[4].get<bool>();
								gvs.stride = val[5].get<int>();
								gvs.offset = val[6].get<GLsizeiptr>();
							}
							else { Remind("VaoSetter 读取表配置失败"); return false; }
							vs.emplace_back(gvs);
						}
					}
					if (key == 7)possize = kv.second.as<int>();
					if (key == 8)typesize = kv.second.as<int>();
				}
			}

			if (drawflag.empty()) { Remind("配置名为空"); return false; }
			std::vector<customDrawFlag>& cdfs = getDrawFlag_custom();
			for (int i = 0; i < cdfs.size(); ++i) { if (cdfs[i].flag == drawflag) { Remind("重名渲染配置"); return false; } }
			if (shaderflag.empty()) { Remind("着色器标识名为空"); return false; }
			if (ptf != 3 && ptf != 4) { Remind("点类型不匹配"); return false; }
			if (skf != 1 && skf != 2 && skf != 3) { 
				if (skf != 4) Remind("绘制图形类型不匹配");
				else  Remind("暂不支持配置自定义文字绘制");
				return false;
			}
			if (vertexElems <= 0) { Remind("单点结构大小异常：不是正数"); return false; }

			shaders.pushOpeToQueue(2, 2, getABEFlag(), drawflag, vs, possize, typesize);

			customDrawFlag cdf = {};
			cdf.flag = drawflag;
			cdf.shaderflag = shaderflag;
			cdf.stypeflag = *ShaderKindFlagFromInt(skf);
			cdf.ptypeflag = *PosTypeFlagFromInt(ptf);
			cdf.vertexElems = vertexElems;
			getDrawFlag_custom().emplace_back(std::move(cdf));

			posvecs.pushVerts(drawflag, *PosTypeFlagFromInt(ptf), 2);
			return true;
			});
		tab.set_function("setDrawcfg_uniform", [](sol::optional<std::string> name, sol::optional<std::string> uname, sol::optional<std::string> type,sol::object value) {
			if (!value.is<sol::table>()) { Remind("配置参数错误：不是表"); return false; }
			std::string flag = name ? *name : std::string();
			if (flag.empty()) { Remind("空配置名"); return false; }
			std::string uflag = uname ? *uname : std::string();
			if (uflag.empty()) { Remind("空uniform名"); return false; }
			std::string ftype = type ? *type : std::string();
			if (ftype.empty()) { Remind("空数据类型标识"); return false; }
			sol::table t = value.as<sol::table>();
			std::vector<customDrawFlag>& cdf = getDrawFlag_custom();
			int place = -1;
			for (int i = 0; i < cdf.size(); ++i) {
				if (cdf[i].flag == flag) {
					place = i;
					break;
				}
			}
			if (place == -1) { Remind("未找到对应标识的配置"); return false; }
			if (ftype == "bool") {
				if (t[1].is<bool>()) {
					bool val = t[1].get<bool>();
					cdf[place].push<bool>(uflag, ftype, val);
				}
				else { Remind("参数类型错误：不是bool"); return false; }
			}
			else if (ftype == "int") {
				if (t[1].is<int>()) {
					int val = t[1].get<int>();
					cdf[place].push<int>(uflag, ftype, val);
				}
				else { Remind("参数类型错误：不是int"); return false; }

			}
			else if (ftype == "float") {
				if (t[1].is<float>()) {
					float val = t[1].get<float>();
					cdf[place].push<float>(uflag, ftype, val);
				}
				else { Remind("参数类型错误：不是float"); return false; }

			}
			else if (ftype == "ivec2") {
				glm::ivec2 iv2 = { t[1].get<int>(),t[2].get<int>() };
				cdf[place].push<glm::ivec2>(uflag, ftype, iv2);
			}
			else if (ftype == "vec2") {
				glm::vec2 v2 = { t[1].get<float>(),t[2].get<float>() };
				cdf[place].push<glm::vec2>(uflag, ftype, v2);
			}
			else if (ftype == "ivec3") {
				glm::ivec3 iv3 = { t[1].get<int>(),t[2].get<int>(),t[3].get<int>() };
				cdf[place].push<glm::ivec3>(uflag, ftype, iv3);
			}
			else if (ftype == "vec3") {
				glm::vec3 v3 = { t[1].get<float>(),t[2].get<float>(),t[3].get<float>() };
				cdf[place].push<glm::vec3>(uflag, ftype, v3);
			}
			else if (ftype == "ivec4") {
				glm::ivec4 iv4 = { t[1].get<int>(),t[2].get<int>(),t[3].get<int>(),t[4].get<int>() };
				cdf[place].push<glm::ivec4>(uflag, ftype, iv4);
			}
			else if (ftype == "vec4") {
				glm::vec4 v4 = { t[1].get<float>(),t[2].get<float>(),t[3].get<float>(),t[4].get<float>() };
				cdf[place].push<glm::vec4>(uflag, ftype, v4);
			}
			else if (ftype == "mat3") {
				glm::mat3 m3 = { t[1].get<float>(),t[2].get<float>(),t[3].get<float>(),
								t[4].get<float>(),t[5].get<float>(),t[6].get<float>(),
								t[7].get<float>(),t[8].get<float>(),t[9].get<float>(), };
				cdf[place].push<glm::mat3>(uflag, ftype, m3);
			}
			else if (ftype == "mat4") {
				glm::mat4 m4 = { t[1].get<float>(),t[2].get<float>(),t[3].get<float>(),t[4].get<float>(),
								t[5].get<float>(),t[6].get<float>(),t[7].get<float>(),t[8].get<float>(),
								t[9].get<float>(),t[10].get<float>(),t[11].get<float>(),t[12].get<float>(),
								t[13].get<float>(),t[14].get<float>(),t[15].get<float>(),t[16].get<float>(), };
				cdf[place].push<glm::mat4>(uflag, ftype, m4);
			}
			return true;
			});
		tab.set_function("createCamera", [](sol::optional<std::string> name, sol::optional<int> camflag) {
			std::string camname = name ? *name : std::string();
			if (camname.empty()) { Remind("相机名为空"); return (std::string)"nil"; }
			std::vector<CameraMsg>& cams = getCameracfg();
			for (int i = 0; i < cams.size(); ++i) { if (cams[i].name == camname) { Remind("重复相机名"); return (std::string)"nil"; } }
			if (!camflag.has_value()) { Remind("缺少相机类型"); return (std::string)"nil"; }
			auto cf = CameraFlagFromInt(*camflag);
			if (!cf.has_value()) { Remind("错误的相机类型标识"); return (std::string)"nil"; }
			CameraFlags flag = *cf;
			if (cameras.CreateACamera(flag, camname, 2)) {
				CameraMsg cm = {};
				cm.name = camname;
				cm.cf = flag;
				cams.emplace_back(cm);
				return camname;
			}
			else return (std::string)"nil";
			});
		tab.set_function("switchCamera", [](sol::optional<std::string> name) {
			std::string camname = name ? *name : std::string();
			if (camname.empty()) { Remind("相机名为空"); return false; }
			std::vector<CameraMsg>& cams = getCameracfg();
			bool hav = false;
			for (int i = 0; i < cams.size(); ++i) { if (cams[i].name == camname) { hav = true; break; } }
			if (!hav && camname == "cam")hav = true;
			if (hav) {
				getCameraFlag() = camname;
				cameras.CameraOn(camname);
				if (cameras.getFlag(camname) == CameraFlags::D2_XZ) {
					cameras.flashCamera(camname, glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
					cameras.flashSize(camname, sfmsg.settings.WORLDrange, wins.DRAW.w, wins.DRAW.h);
					cameras.flashZoomRange(camname, sfmsg.settings.CAMzoom_range);
					cameras.flashMotionRange(camname, sfmsg.settings.CAMmotion_range);
				}
				else if (cameras.getFlag(camname) == CameraFlags::D3_FPS) {
					cameras.flashCamera(camname, glm::vec3(0.0f, 3.0f, 3.0f));
				}
				return true;
			}
			else return false;
			});

		tab.set_function("getShaderFlag", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			std::vector<std::string>& shs = getShaderFlag();
			for (int i = 0; i < shs.size(); ++i) { out[i + 1] = shs[i]; }
			return out;
			});
		tab.set_function("getABEFlag", []() {return getABEFlag(); });
		tab.set_function("getDrawcfg", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			std::vector<DrawFlag>& dfs = getDrawFlag();
			for (int i = 0; i < dfs.size(); ++i) {
				sol::table o = sv.create_table();
				o["flag"] = dfs[i].flag;
				o["postype"] = PosTypeFlagToInt(dfs[i].typeflag);
				o["shadertype"] = ShaderKindFlagToInt(dfs[i].shaderflag);
				out[i + 1] = o;
			}
			return out;
			});
		tab.set_function("getCameracfg", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			std::vector<CameraMsg>& cms = getCameracfg();
			for (int i = 0; i < cms.size(); ++i) {
				sol::table o = sv.create_table();
				o["flag"] = cms[i].name;
				o["cameratype"] = CameraFlagToInt(cms[i].cf);
				out[i + 1] = o;
			}
			return out;
			});
		tab.set_function("nowCamera", []() {return getCameraFlag(); });
		tab.set_function("getModdle", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			glm::vec3 moddle = sfmsg.mapuser.getModdle();
			out["x"] = moddle.x;
			out["y"] = moddle.y;
			out["zoom"] = moddle.z;
			return out;
			});
		tab.set_function("getSide", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			glm::vec4 moddle = sfmsg.mapuser.GetDrawside();
			out[1] = moddle.x;
			out[2] = moddle.y;
			out[3] = moddle.z;
			out[4] = moddle.w;
			return out;
			});
		tab.set_function("getView", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			glm::mat4 view = cameras.getView(getCameraFlag());
			int idx = 1;
			for (int lie = 0; lie < 4; ++lie) {
				for (int hang = 0; hang < 4; ++hang) {
					out[idx] = view[lie][hang];
					++idx;
				}
			}
			return out;
			});
		tab.set_function("getProj", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			glm::mat4 proj = cameras.getProj(getCameraFlag());
			int idx = 1;
			for (int lie = 0; lie < 4; ++lie) {
				for (int hang = 0; hang < 4; ++hang) {
					out[idx] = proj[lie][hang];
					++idx;
				}
			}
			return out;
			});

		tab.set_function("pushVerts", [](sol::table poss, sol::table col, sol::optional<std::string> name, sol::optional<int> posf) {
			if (!poss.valid() || !col.valid() || poss.get_type() != sol::type::table || col.get_type() != sol::type::table) return false;
			std::string flag = name ? *name : std::string();
			if (flag.empty()) { Remind("空配置名称"); return false; }
			int posflag = posf ? *posf : int();
			if (posflag != 1 && posflag != 2 && posflag != 3 && posflag != 4 && posflag != 5) { Remind("点类型不匹配"); return false; }
			PosTypeFlag ptf = *PosTypeFlagFromInt(posflag);
			glm::vec4 color = {};
			{
				sol::object r = col.get<sol::object>("r");
				sol::object g = col.get<sol::object>("g");
				sol::object b = col.get<sol::object>("b");
				sol::object a = col.get<sol::object>("a");
				if (r.valid() && g.valid() && b.valid() && a.valid() && r.is<float>() && g.is<float>() && b.is<float>() && a.is<float>()) {
					color = { r.as<float>(), g.as<float>(),b.as<float>(), a.as<float>() };
				}
				else {
					sol::object ir = col.get<sol::object>(1);
					sol::object ig = col.get<sol::object>(2);
					sol::object ib = col.get<sol::object>(3);
					sol::object ia = col.get<sol::object>(4);
					if (ir.valid() && ig.valid() && ib.valid() && ia.valid() && ir.is<float>() && ig.is<float>() && ib.is<float>() && ia.is<float>()) {
						color = { ir.as<float>(), ig.as<float>(), ib.as<float>(), ia.as<float>() };
					}
				}
			}
			if (ptf == PosTypeFlag::Pos || ptf == PosTypeFlag::Point) {
				std::vector<glm::vec3>vertposs = {};
				for (auto& kv : poss) {
					sol::object v = kv.second;
					if (v.get_type() == sol::type::table) {
						glm::vec3 pos = {};
						sol::table inner = v.as<sol::table>();
						sol::object x = inner.get<sol::object>("x");
						sol::object y = inner.get<sol::object>("y");
						sol::object z = inner.get<sol::object>("z");
						if (x.valid() && y.valid() && z.valid() && x.is<float>() && y.is<float>() && z.is<float>()) {
							pos = { x.as<float>(), y.as<float>(),z.as<float>() };
						}
						else {
							sol::object ix = inner.get<sol::object>(1);
							sol::object iy = inner.get<sol::object>(2);
							sol::object iz = inner.get<sol::object>(3);
							if (ix.valid() && iy.valid() && iz.valid() && ix.is<float>() && iy.is<float>() && iz.is<float>()) {
								pos = { ix.as<float>(), iy.as<float>(),iz.as<float>() };
							}
						}
						vertposs.emplace_back(pos);
					}
				}
				if (ptf == PosTypeFlag::Pos) {
					std::vector<Vertex>vertices = {};
					for (int i = 0; i < vertposs.size(); ++i) vertices.push_back({ vertposs[i],color });
					posvecs.setVerts(flag, ptf, vertices);
				}
				else if (ptf == PosTypeFlag::Point) {
					if (vertposs.size() < 2) { Remind("参数数量有误"); return false; }
					std::vector<Vert_Point>vertices = {};
					for (int i = 0; i + 1 < vertposs.size(); i += 2) vertices.push_back({ vertposs[i],vertposs[i + 1],color });
					posvecs.setVerts(flag, ptf, vertices);
				}
			}
			else {
				if (ptf == PosTypeFlag::OnlyInt) {
					std::vector<int>vertices = {};
					for (auto& kv : poss) { vertices.push_back(kv.second.as<int>()); }
					posvecs.setVerts(flag, ptf, vertices);
				}
				else if (ptf == PosTypeFlag::OnlyFloat) {
					std::vector<float>vertices = {};
					for (auto& kv : poss) { vertices.push_back(kv.second.as<float>()); }
					posvecs.setVerts(flag, ptf, vertices);
				}
				else if (ptf == PosTypeFlag::Char) {
					std::vector<Vert_Text>vertices = {};
					for (auto& kv : poss) {
						sol::object val = kv.second;
						if (val.get_type() == sol::type::table) {
							std::vector<char>vc = {};
							SDL_FRect round = {};
							float scale = 0;
							for (auto& kvt : poss) {
								if (kvt.first.is<std::string>()) {
									if (kvt.first.as<std::string>() == "text") {
										std::string text = kvt.second.as<std::string>();
										for (char c : text)vc.emplace_back(c);
									}
									else if (kvt.first.as<std::string>() == "round") {
										sol::object v = kvt.second;
										if (v.get_type() == sol::type::table) {
											sol::table inner = v.as<sol::table>();
											sol::object x = inner.get<sol::object>("x");
											sol::object y = inner.get<sol::object>("y");
											sol::object w = inner.get<sol::object>("w");
											sol::object h = inner.get<sol::object>("h");
											if (x.valid() && y.valid() && w.valid() && h.valid() && x.is<float>() && y.is<float>() && w.is<float>() && h.is<float>()) {
												round.x = x.as<float>();
												round.y = y.as<float>();
												round.w = w.as<float>();
												round.h = h.as<float>();
											}
											else {
												sol::object ix = inner.get<sol::object>(1);
												sol::object iy = inner.get<sol::object>(2);
												sol::object iw = inner.get<sol::object>(3);
												sol::object ih = inner.get<sol::object>(4);
												if (ix.valid() && iy.valid() && iw.valid() && ih.valid() && ix.is<float>() && iy.is<float>() && iw.is<float>() && ih.is<float>()) {
													round.x = ix.as<float>();
													round.y = iy.as<float>();
													round.w = iw.as<float>();
													round.h = ih.as<float>();
												}
											}
										}
									}
									else if (kvt.first.as<std::string>() == "scale") scale = kvt.second.as<float>();
								}
							}
							std::vector<Vert_Text> vt = CharRenderer.getVerts(vc, round, color, 0.02f * sfmsg.mapuser.nsc.base * (scale > 0 ? scale : 1));
							for (auto& v : vt)vertices.emplace_back(v);
						}
					}
					posvecs.setVerts(flag, ptf, vertices);
				}
			}
			return true;
			});

		tab.set_function("delShader", [](sol::optional<std::string> n) {
			std::string flag = n ? *n : std::string();
			if (flag.empty()) { Remind("着色器标识为空"); return false; }
			std::vector<std::string>& shs = getShaderFlag();
			if (shs.empty()) { Remind("脚本着色器列表为空"); return false; }
			for (int i = 0; i < shs.size(); ++i) {
				if (flag == shs[i]) {
					shaders.pushOpeToQueue(5, 2, shs[i]);
					shs.erase(shs.begin() + i);
					break;
				}
			}
			return true;
			});
		tab.set_function("delABE", []() {
			shaders.pushOpeToQueue(3, 2, getABEFlag());
			getABEFlag() = {};
			return true;
			});
		tab.set_function("delCamera", [](sol::optional<std::string> name) {
			std::string camname = name ? *name : std::string();
			if (camname.empty()) { Remind("相机名为空"); return false; }
			std::vector<CameraMsg>& cams = getCameracfg();
			for (int i = 0; i < cams.size(); ++i) {
				if (cams[i].name == camname) { 
					cameras.deleteACamera(camname);
					cams.erase(cams.begin() + i);
					if (camname == getCameraFlag()) {
						getCameraFlag() = "cam";
						cameras.CameraOn(getCameraFlag());
					}
					break;
				}
			}
			return true;
			});

		//管理一些渲染开关与参数
		tab.set_function("showGrid", [](bool on) {                                              // 背景网格开关（工程真有这个）
			sfmsg.settings.DRAWbacknets = on;                                                   // isDrawBackNet() 读它
			sfmsg.mapuser.canvas_changed = true;                                                // 通知重画
			return on;                                                                          // 回显
			});
		tab.set_function("isShowGrid", [] { return sfmsg.settings.DRAWbacknets; });             // 查当前状态

		tab.set_function("showObstacleValue", [](bool on) {                                          // 障碍绘制开关
			sfmsg.settings.DRAWobsvalue = on;
			sfmsg.mapuser.canvas_changed = true;
			//Remind("showObstacle: 引擎按 DrawFlag 全量绘制，没有独立开关（只记录状态）");     // 说清楚
			return on;                                                                          // 回显
			});
		tab.set_function("isShowObstacleValue", [] { return sfmsg.settings.DRAWobsvalue; });

		tab.set_function("getColorsList", [](sol::this_state ts) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			int cnt = 0;
			for (auto& item : sfmsg.settings.drawItems) {
				sol::table c = sv.create_table();
				c["name"] = item.name;
				c["flag"] = ++cnt;
				out[cnt] = c;
			}
			for (auto& item : sfmsg.settings.themeItems) {
				sol::table c = sv.create_table();
				c["name"] = item.name;
				c["flag"] = ++cnt;
				out[cnt] = c;
			}
			return out;
			});
		tab.set_function("setColor", [](const int flag, double r, double g, double b, sol::optional<double> a) {// 按名字改绘制颜色
			int cnt = 1;
			for (auto& item : sfmsg.settings.drawItems) {                                       // 遍历颜色项
				if ((int)item.idx == cnt) {                                                        // 名字对上
					item.color = { (float)r, (float)g, (float)b, (float)(a ? *a : 1.0) };       // 写入颜色
					sfmsg.mapuser.canvas_changed = true;                                        // 通知重画
					return true;                                                                // 成功
				}
				cnt++;
			}
			for (auto& item : sfmsg.settings.themeItems) {
				if ((int)item.idx == cnt) {
					item.color = { (float)r, (float)g, (float)b, (float)(a ? *a : 1.0) };
					sfmsg.mapuser.canvas_changed = true;
					return true;
				}
				cnt++;
			}
			Remind("setColor: 找不到颜色项 " + std::to_string(flag));                                         // 没找到
			return false;                                                                       // 失败
			});
		tab.set_function("color", [](sol::this_state ts, const int flag) {						// 读某个颜色
			sol::state_view sv(ts);                                                             // 包一层
			sol::table t = sv.create_table();													// 结果表
			int cnt = 1;
			for (auto& item : sfmsg.settings.drawItems) {
				if ((int)item.idx == cnt) {
					t["r"] = item.color.x; t["g"] = item.color.y;
					t["b"] = item.color.z; t["a"] = item.color.w;
					return t;
				}
				cnt++;
			}
			for (auto& item : sfmsg.settings.themeItems) {                                      // 遍历
				if ((int)item.idx == cnt) {                                                    // 命中
					t["r"] = item.color.x; t["g"] = item.color.y;                               // RGB
					t["b"] = item.color.z; t["a"] = item.color.w;                               // BA
					return t;                                                                   // 返回
				}
				cnt++;
			}
			return t;                                                                           // 没找到给空表
			});

		tab.set_function("redraw", [] { sfmsg.mapuser.canvas_changed = true; });                // 手动触发重画
	}
	inline void Init_Unit(sol::state& lua, sol::table& tab) {
		tab.set_function("create", [](sol::object opt) {                                        // 创建实体
			Entity e;                                                                           // 新实体
			e.id = NextEntityId()++;                                                            // 分配 id
			if (opt.valid() && opt.get_type() == sol::type::table) {                            // 给了参数表
				sol::table t = opt.as<sol::table>();                                            // 转表
				sol::object ox = t.get<sol::object>("x");                                       // ★用表 get 取值：t["x"] 是代理，没有 as<>()
				sol::object oy = t.get<sol::object>("y");                                       // 同上，取 y
				if (ox.valid() && ox.is<double>() && oy.valid() && oy.is<double>())             // x、y 都是数字才认
					e.pos = { (float)ox.as<double>(), (float)oy.as<double>() };                 // 写位置
				sol::object os = t.get<sol::object>("speed");                                   // 取 speed
				if (os.valid() && os.is<double>()) e.speed = (float)os.as<double>();            // 有就覆盖默认速度
				sol::object op = t.get<sol::object>("pos");                                     // 取 pos（{x=,y=} 表）
				if (op.valid() && op.get_type() == sol::type::table) {                          // 是表才解析
					glm::vec2 p;                                                                // 临时点
					if (ReadPoint_2(op, p)) e.pos = p;                                            // 解析成功就覆盖
				}
			}
			Entities().push_back(e);                                                            // 入表
			return e.id;                                                                        // 返回 id
			});

		tab.set_function("destroy", [](int id) {                                                // 销毁
			auto& v = Entities();                                                               // 实体表
			for (size_t i = 0; i < v.size(); ++i)                                               // 找到就删
				if (v[i].id == id) { v.erase(v.begin() + i); return true; }                     // 删除
			return false;                                                                       // 没找到
			});
		tab.set_function("clear", [] { Entities().clear(); return 0; });                        // 清空所有
		tab.set_function("count", [] { return (int)Entities().size(); });                       // 实体数

		tab.set_function("setPos", [](int id, double x, double y) {                             // 直接摆位置
			Entity* e = FindEntity(id);                                                         // 找实体
			if (!e) return false;                                                               // 没有
			e->pos = { (float)x, (float)y };                                                    // 写位置
			e->moving = false;                                                                  // 打断当前移动
			return true;                                                                        // 成功
			});
		tab.set_function("getPos", [](sol::this_state ts, int id) {                             // 读位置
			sol::state_view sv(ts);                                                             // 包一层
			Entity* e = FindEntity(id);                                                         // 找实体
			return e ? MakePoint_2(sv, e->pos.x, e->pos.y) : MakePoint_2(sv, -1, -1);               // 返回
			});
		tab.set_function("setSpeed", [](int id, double v) {                                     // 设速度
			Entity* e = FindEntity(id);                                                         // 找实体
			if (!e) return false;                                                               // 没有
			e->speed = (float)(std::max)(0.0, v);                                               // 不允许负速度
			return true;                                                                        // 成功
			});
		tab.set_function("isMoving", [](int id) { Entity* e = FindEntity(id); return e && e->moving; });   // 在走吗
		tab.set_function("isArrived", [](int id) { Entity* e = FindEntity(id); return e && e->arrived; }); // 到了吗

		tab.set_function("follow", [](sol::this_state ts, std::string cameraflag, sol::variadic_args va) {              // 沿路径走
			lua_State* L = ts;                                                                // ★同上
			if (va.size() < 1) luaL_error(L, "unit.follow 需要实体 id");                        // 参数检查
			int id = va[0].as<int>();                                                           // 实体 id
			Entity* e = FindEntity(id);                                                         // 找实体
			if (!e) return false;                                                               // 没有
			MAP_2D_ARR1D* m = getArrMap();                                                      // 数组地图
			std::vector<glm::ivec3> grid;                                                       // 格子坐标路径
			if (va.size() >= 2 && va[1].get_type() == sol::type::table) {                        // 显式给了路径
				sol::table t = va[1].as<sol::table>();                                          // 转表
				for (size_t i = 1; i <= t.size(); ++i) {                                        // 逐点
					glm::vec2 p;                                                                // 临时点
					if (ReadPoint_2(t[i], p)) grid.push_back(getiVec3byCS({ (int)p.x, (int)p.y },cameras.getCoorSys(cameraflag)));              // 收进来
				}
			}
			else {
				grid = LastPath();                                                              // 用最近一次的路径
			}
			if (grid.empty()) { Remind("unit.follow: 还没有路径，先 sim.alg.run()"); return false; }  // 没路径
			if (!m) { Remind("unit.follow: 只支持数组型地图"); return false; }                // 图/导航网格不支持
			e->pts.clear();                                                                     // 清旧折线
			for (auto& g : grid) e->pts.push_back(m->MapToWorld(getiVec2byCS({g.x,g.y,g.z}, cameras.getCoorSys(cameraflag))));// 格子 → 世界
			e->seg = 0;                                                                         // 从第一段开始
			e->arrived = false;                                                                 // 清到达标记
			e->moving = e->pts.size() >= 2;                                                     // 两点以上才走
			if (!e->pts.empty()) e->pos = e->pts[0];                                            // 从头开始
			if (grid.size() <= 1) {
				e->arrived = true;
				e->moving = false;
			}
			return e->moving;                                                                   // 返回是否开始移动
			});

		tab.set_function("all", [](sol::this_state ts) {                                        // 列出所有实体
			sol::state_view sv(ts);                                                             // 包一层
			sol::table out = sv.create_table();                                                 // 结果表
			int i = 1;                                                                          // 下标
			for (auto& e : Entities()) {                                                        // 逐实体
				sol::table t = sv.create_table();                                               // 一条
				t["id"] = e.id;                                                                 // id
				t["x"] = e.pos.x;                                                               // x
				t["y"] = e.pos.y;                                                               // y
				t["speed"] = e.speed;                                                           // 速度
				t["moving"] = e.moving;                                                         // 在走
				t["arrived"] = e.arrived;                                                       // 到达
				out[i++] = t;                                                                   // 塞数组
			}
			return out;                                                                         // 返回
			});

	}
	inline void Init_PathSim(sol::state& lua, sol::table& tab) {
		tab.set_function("version", []() {logs->AddLog("Lua_" + getLuaVersion() + " Sol_" + getSolVersion()); });

		tab.set_function("getFuncs", [](sol::this_state ts) {
			sol::state_view sv = ts.lua_state();
			sol::table funcs = sv.create_table();
			const auto& list = getFuncmsgs();

			size_t width = 0;
			for (const auto& f : list) width = (std::max)(width, f.name.size());
			width += 2;                                        // 函数名和说明之间至少留 2 个空格

			for (size_t i = 0; i < list.size(); ++i) {
				std::string line = list[i].name;
				line.append(width - line.size(), ' ');         // 补空格，让说明列从同一列开始
				line += list[i].func;                          // 函数 + 空格 + 说明，合成单个字符串
				funcs[i + 1] = line;
			}
			return funcs;
			});
		
		tab.set_function("assertTrue", [](sol::this_state ts, bool cond, sol::optional<std::string> msg) {
			lua_State* l = ts;
			if (!cond) {
				std::string what = msg ? *msg : "条件为假";
				Remind(what);
				luaL_error(l, what.c_str());
			}
			});
		tab.set_function("assertEq", [](sol::this_state ts, sol::object a, sol::object b, sol::optional<std::string> msg) {
			lua_State* l = ts;
			std::string stra = a.is<std::string>() ? a.as<std::string>() : (a.is<double>() ? std::to_string(a.as<double>()) : (a.is<bool>() ? std::to_string(a.as<bool>()) : std::string("?")));
			std::string strb = b.is<std::string>() ? b.as<std::string>() : (b.is<double>() ? std::to_string(b.as<double>()) : (b.is<bool>() ? std::to_string(b.as<bool>()) : std::string("?")));
			if (stra != strb) {
				std::string what = stra + "~=" + strb + "(" + (msg ? msg->c_str() : "assertEq") + ")";
				Remind(what);
				luaL_error(l, what.c_str());
			}
			});
		
		tab.set_function("warn", [](const std::string& msg) { Remind(msg); });
		tab.set_function("clearPrint", []() {if (getProj())getProj()->logs.ClearLog(); });
		tab.set_function("print", [&](sol::variadic_args va) {
			std::string msg;
			for (auto v : va) {
				if (!msg.empty()) msg += "\t";
				// 调用Lua内置tostring，安全把任意类型转字符串
				std::string s = lua["tostring"](v);
				msg += s;
			}
			Log(msg);
			});

		tab.set_function("wait", [](const double time) { sleep(time); });
		
		tab.set_function("time", []() { return nowMs(); });
		tab.set_function("time_str", []() { return TimePointToString_NY(std::chrono::system_clock::now()); });
		
		tab.set_function("seed", [](unsigned s) {detail::RngSeed() = s; detail::Rng().seed(s); });
		tab.set_function("randf", []() {return std::uniform_real_distribution<double>(0.0, 1.0)(detail::Rng()); });
		tab.set_function("randi", [](int min, int max) {
			if (max < min)std::swap(min, max);
			return std::uniform_int_distribution<int>(min, max)(detail::Rng());
			});

		tab.set_function("copy", [](sol::this_state ts, sol::table t) {return deepCopy(sol::state_view(ts),t); });
		tab.set_function("each", [](sol::this_state ts, sol::table t, sol::protected_function fn) {
			lua_State* l = ts;
			for (auto& kv : t) {
				sol::protected_function_result r = fn(kv.first, kv.second);
				if (!r.valid()) {
					sol::error e = r;
					std::string msg = e.what();
					Remind("ERROR:" + msg);
				}
			}
			});
		tab.set_function("merge", [](sol::this_state ts, sol::object a, sol::object b) {
			if (!a.valid() || !b.valid() || a.get_type() != sol::type::table || b.get_type() != sol::type::table) {
				sol::state_view sv(ts);
				sol::table out = sv.create_table();				
				Remind("传入的表参数有误：merge");
				return out;
			}
			sol::table out = deepCopy(sol::state_view(ts), a);
			for (auto& kv : b.as<sol::table>()) out[kv.first] = kv.second;
			return out;
			});
		tab.set_function("len", [](sol::table t) {
			int size = 0;
			for (auto& kv : t)size++;
			return size;
			});
		tab.set_function("keys", [](sol::this_state ts, sol::table t) {
			sol::state_view sv(ts);
			sol::table out = sv.create_table();
			int i = 1;
			for (auto& kv : t) { out[i++] = kv.first; }
			return out;
			});


		tab.set_function("onUpdate", [](sol::this_state ts, sol::protected_function fn) {       // 设帧回调
			sol::state_view sv(ts);                                                            // 包一层
			sol::object simObj = sv.globals().get<sol::object>("sim");                          // ★取 sim（别用 sv["sim"]，隐式转会崩）
			if (!simObj.valid() || simObj.get_type() != sol::type::table) return;               // 没有 sim 表就退出
			simObj.as<sol::table>().set("_onUpdate", fn);                                        // 存进 sim 表（不存 C++，避免状态生命周期问题）
			});
		tab.set_function("onArrive", [](sol::this_state ts, sol::protected_function fn) {       // 设到达回调
			sol::state_view sv(ts);                                                            // 包一层
			sol::object simObj = sv.globals().get<sol::object>("sim");                          // ★同上
			if (!simObj.valid() || simObj.get_type() != sol::type::table) return;               // 没有 sim 表就退出
			simObj.as<sol::table>().set("_onArrive", fn);                                        // 存进 sim 表
			});
		tab.set_function("update", [](sol::this_state ts, double dt) {                          // 手动推一帧
			lua_State* L = ts;                                                                // ★同上
			return StepWorld(L, dt);                                                           // 返回本帧到达数
			});
		tab.set_function("spin", [](sol::this_state ts, double seconds, sol::optional<double> fps) {  // 自动循环推进 N 秒（按真实时间）
			lua_State* L = ts;                                                                // ★同上
			double frame = 1.0 / (fps ? (std::max)(1.0, *fps) : 60.0);                         // 目标帧间隔
			auto t0 = std::chrono::steady_clock::now();                                        // 起点
			double last = 0.0;                                                                 // 上一帧的经过时间
			for (;;) {
				if (luath_Stop()) return;                                                   // 被停止就退出
				double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();  // 已过时间
				if (elapsed >= seconds) break;                                                 // 到点结束
				double dt = elapsed - last;                                                    // ★用真实间隔当 dt
				last = elapsed;                                                                // 记住
				if (dt > 0.1) dt = 0.1;                                                        // 卡顿保护：单步最多 0.1s
				StepWorld(L, dt);                                                              // 推一帧
				std::this_thread::sleep_for(std::chrono::milliseconds((int)(frame * 1000.0))); // 按帧率睡
			}
			});

		tab.set_function("state", [](sol::this_state ts) {                                      // 读底层状态
			sol::state_view sv(ts);                                                            // 包一层
			sol::table t = sv.create_table();                                                  // 结果表
			ProjectContext* proj = getProj();                                                     // 工程
			if (proj) {
				t["findmod"] = (int)proj->runmsg.findmod.load();                               // 寻路状态
				t["found"] = (bool)proj->runmsg.getend.load();                                 // 是否找到
				t["time_ms"] = (double)proj->runmsg.sectime.load();                            // 算法耗时
				t["mem_mb"] = GetProcessMemoryMB();                                            // 进程内存
				t["map"] = getMap() ? getMap()->mapmask : int();               // 地图类型
				t["algo"] = getAri() ? getAri()->arimask : 0;                                  // 算法 mask
			}
			t["entities"] = (int)Entities().size();                                            // 实体数
			return t;                                                                          // 返回
			});

	}
	//2026/12/11 21：17  剩下这些就留到周一回来，周二下午再做了
	inline void Init_Set(sol::state& lua, sol::table& tab) {
		// ---- 引擎设置（映射到 sfmsg.settings，白名单，只改数值不触发 SDL/GL 调用）----
		tab.set_function("engine", [](sol::this_state ts, sol::variadic_args va) -> sol::object {  // 读/写一项引擎设置
			sol::state_view sv(ts);                                                              // 包一层
			lua_State* L = sv.lua_state();                                                       // 裸 L
			if (va.size() < 1) return sol::make_object(L, sol::nil);                             // 没给 key
			std::string k = va[0].as<std::string>();                                             // 设置名
			Settings& st = sfmsg.settings;                                                       // 工程设置
			if (va.size() >= 2) {                                                                // 给了值 = 写
				sol::object v = va[1];                                                           // 新值
				if (k == "fps" && v.is<double>()) st.DRAWfps = (int)v.as<double>();                         // 目标帧率
				else if (k == "vsync" && v.is<bool>()) st.DRAWsyn = v.as<bool>();                // 垂直同步（要 UI 应用才生效）
				else if (k == "aa" && v.is<bool>()) st.DRAWanti_aliasing = v.as<bool>();         // 抗锯齿
				else if (k == "lineWidth" && v.is<double>()) st.DRAWline_size = (float)v.as<double>();  // 线宽
				else if (k == "backGrid" && v.is<bool>()) st.DRAWbacknets = v.as<bool>();        // 背景网格
				else if (k == "obsvalue" && v.is<bool>()) st.DRAWobsvalue = v.as<bool>();    // 世界尺寸
				else if (k == "worldRange" && v.is<double>()) st.WORLDrange = (float)v.as<double>();    // 世界尺寸
				else if (k == "uiZoom" && v.is<double>()) st.UIzoom = (float)v.as<double>();     // UI 缩放
				else if (k == "uiMod" && v.is<int>()) st.UImod = v.as<int>();                    // UI 配色模式 0/1/2
				else if (k == "logMax" && v.is<int>()) st.LOGmaxsize = v.as<int>();              // 日志上限条数
				else if (k == "logSave" && v.is<bool>()) st.LOGvolsave = v.as<bool>();           // 退出时存日志
				else if (k == "camZoomMin" && v.is<double>()) st.CAMzoom_range.x = (float)v.as<double>();  // 相机最小缩放
				else if (k == "camZoomMax" && v.is<double>()) st.CAMzoom_range.y = (float)v.as<double>();  // 相机最大缩放
				else return sol::make_object(L, sol::nil);                                       // 不认识的 key
				sfmsg.mapuser.canvas_changed = true;                                             // 让 UI 重画
				return v;                                                                        // 回显新值
			}
			if (k == "fps") return sol::make_object(L, st.DRAWfps);                              // 读帧率
			if (k == "vsync") return sol::make_object(L, st.DRAWsyn);                            // 读垂直同步
			if (k == "aa") return sol::make_object(L, st.DRAWanti_aliasing);                     // 读抗锯齿
			if (k == "lineWidth") return sol::make_object(L, (double)st.DRAWline_size);          // 读线宽
			if (k == "backGrid") return sol::make_object(L, st.DRAWbacknets);                    // 读背景网格
			if (k == "obsvalue") return sol::make_object(L, st.DRAWobsvalue);                    // 读背景网格
			if (k == "worldRange") return sol::make_object(L, (double)st.WORLDrange);            // 读世界尺寸
			if (k == "uiZoom") return sol::make_object(L, (double)st.UIzoom);                    // 读 UI 缩放
			if (k == "uiMod") return sol::make_object(L, st.UImod);                              // 读配色模式
			if (k == "logMax") return sol::make_object(L, st.LOGmaxsize);                        // 读日志上限
			if (k == "logSave") return sol::make_object(L, st.LOGvolsave);                       // 读日志保存开关
			if (k == "camZoomMin") return sol::make_object(L, (double)st.CAMzoom_range.x);       // 读最小缩放
			if (k == "camZoomMax") return sol::make_object(L, (double)st.CAMzoom_range.y);       // 读最大缩放
			return sol::make_object(L, sol::nil);                                                // 不认识的 key
			});

		tab.set_function("engineAll", [](sol::this_state ts) {                                   // 引擎设置快照
			sol::state_view sv(ts);                                                              // 包一层
			sol::table t = sv.create_table();                                                    // 结果表
			Settings& st = sfmsg.settings;                                                       // 工程设置
			t["fps"] = st.DRAWfps;                                                               // 帧率
			t["vsync"] = st.DRAWsyn;                                                             // 垂直同步
			t["aa"] = st.DRAWanti_aliasing;                                                      // 抗锯齿
			t["lineWidth"] = (double)st.DRAWline_size;                                           // 线宽
			t["backGrid"] = st.DRAWbacknets;                                                     // 背景网格
			t["obsvalue"] = st.DRAWobsvalue;                                                     // 代价值
			t["worldRange"] = (double)st.WORLDrange;                                             // 世界尺寸
			t["uiZoom"] = (double)st.UIzoom;                                                     // UI 缩放
			t["uiMod"] = st.UImod;                                                               // 配色模式
			t["logMax"] = st.LOGmaxsize;                                                         // 日志上限
			t["logSave"] = st.LOGvolsave;                                                        // 日志保存
			t["camZoomMin"] = (double)st.CAMzoom_range.x;                                        // 最小缩放
			t["camZoomMax"] = (double)st.CAMzoom_range.y;                                        // 最大缩放
			sol::table cam = sv.create_table();                                                  // 相机移动范围
			cam["x1"] = (double)st.CAMmotion_range.x; cam["y1"] = (double)st.CAMmotion_range.y;   // 左下
			cam["x2"] = (double)st.CAMmotion_range.z; cam["y2"] = (double)st.CAMmotion_range.w;   // 右上
			t["camRange"] = cam;                                                                 // 挂上
			sol::table mm = sv.create_table();                                                   // 地图移动范围
			mm["x1"] = (double)st.MAPmotion_range.x; mm["y1"] = (double)st.MAPmotion_range.y;     // 左下
			mm["x2"] = (double)st.MAPmotion_range.z; mm["y2"] = (double)st.MAPmotion_range.w;     // 右上
			t["mapRange"] = mm;                                                                  // 挂上
			return t;                                                                            // 返回
			});

		tab.set_function("engineSave", [] { sfmsg.saveSettings(); return true; });               // 写回 config/settings.json
		tab.set_function("engineLoad", [] { sfmsg.loadSettings(); return true; });               // 从 settings.json 读
		tab.set_function("engineReset", [] {                                                     // 恢复默认配色/绘制色
			sfmsg.settings.flash_uicolor();                                                      // 恢复控件配色
			sfmsg.settings.flash_drawcolor();                                                    // 恢复绘制配色
			sfmsg.mapuser.canvas_changed = true;                                                 // 通知重画
			});

		// ---- 脚本配置中心（存在 sim._cfg 这张 Lua 表里，不占 C++ 存储）----
		auto cfgOf = [](sol::state_view sv) -> sol::table {                                      // 取/建配置表
			sol::object simObj = sv.globals().get<sol::object>("sim");                           // ★取 sim（别写 sv["sim"]，隐式转会走 get<table&> 报错）
			if (!simObj.valid() || simObj.get_type() != sol::type::table)                        // 没有 sim 表（不该发生）
				return sv.create_table();                                                        // 退回一张空表
			sol::table sim = simObj.as<sol::table>();                                            // 转成表
			sol::object o = sim.get<sol::object>("_cfg");                                        // 现有配置表
			if (!o.valid() || o.get_type() != sol::type::table) {                                // 没有就建
				sim.set("_cfg", sv.create_table());                                              // 新建并写回
				o = sim.get<sol::object>("_cfg");                                                // 重新取
			}
			return o.as<sol::table>();                                                           // 返回
			};

		tab.set_function("get", [cfgOf](sol::this_state ts, const std::string& key, sol::object def) {  // 读配置（带默认值）
			sol::state_view sv(ts);                                                              // 包一层
			sol::table cfg = cfgOf(sv);                                                          // 配置表
			sol::object v = cfg.get<sol::object>(key);                                           // ★用 get：cfg[key] 是代理
			if (v.valid() && v.get_type() != sol::type::nil) return v;                           // 有值就用它（nil 也算没有）
			return def;                                                                          // 否则用默认值
			});
		tab.set_function("put", [cfgOf](sol::this_state ts, const std::string& key, sol::object v) {    // 写配置
			sol::state_view sv(ts);                                                              // 包一层
			cfgOf(sv).set(key, v);                                                               // ★用 set：别写 cfg[key] = v
			return v;                                                                            // 回显
			});
		tab.set_function("default", [cfgOf](sol::this_state ts, const std::string& key, sol::object v) { // 只在缺省时写默认值
			sol::state_view sv(ts);                                                              // 包一层
			sol::table cfg = cfgOf(sv);                                                          // 配置表
			sol::object old = cfg.get<sol::object>(key);                                         // 现有值（用 get）
			if (!old.valid() || old.get_type() == sol::type::nil) cfg.set(key, v);               // 缺省（含 nil）才写
			return cfg.get<sol::object>(key);                                                    // 回显最终值（返回 sol::object）
			});
		tab.set_function("apply", [cfgOf](sol::this_state ts, sol::table src) {                  // 批量写入
			sol::state_view sv(ts);                                                              // 包一层
			sol::table cfg = cfgOf(sv);                                                          // 配置表
			int n = 0;                                                                           // 写了几项
			for (auto& kv : src) { cfg.set(kv.first, kv.second); ++n; }                          // 逐键覆盖（用 set）
			return n;                                                                            // 返回条数
			});
		tab.set_function("all", [cfgOf](sol::this_state ts) {                                    // 全部配置（副本）
			sol::state_view sv(ts);                                                              // 包一层
			return deepCopy(sv, cfgOf(sv));                                                      // 深拷贝，避免脚本改到内部表
			});
		tab.set_function("clear", [cfgOf](sol::this_state ts) {                                  // 清空配置
			sol::state_view sv(ts);                                                              // 包一层
			cfgOf(sv).clear();                                                                   // 清表
			});

		tab.set_function("save", [cfgOf](sol::this_state ts, const std::string& path) {          // 配置存成 json
			sol::state_view sv(ts);                                                              // 包一层
			nlohmann::json j = TableToJson(cfgOf(sv));                                           // 表转 json
			std::ofstream ofs(UTG(path));                                                        // 打开文件
			if (!ofs.is_open()) return false;                                                    // 打不开
			ofs << j.dump(2);                                                                    // 缩进 2 存
			return true;                                                                         // 成功
			});
		tab.set_function("load", [cfgOf](sol::this_state ts, const std::string& path) {          // 从 json 读配置
			sol::state_view sv(ts);                                                              // 包一层
			std::ifstream ifs(UTG(path));                                                        // 打开文件
			if (!ifs.is_open()) return false;                                                    // 打不开
			nlohmann::json j;                                                                    // 目标
			try { ifs >> j; }                                                                    // 解析（容错）
			catch (...) { Remind("sim.set.load: json 解析失败 " + path); return false; }        // 解析失败
			if (!j.is_object()) return false;                                                    // 顶层必须是对象
			sol::table cfg = cfgOf(sv);                                                          // 配置表
			for (auto it = j.begin(); it != j.end(); ++it)                                       // 逐键
				cfg[it.key()] = JsonToLua(sv, it.value());                                       // 写入
			return true;                                                                         // 成功
			});

	}

	inline void Register(sol::state& lua, sol::table& sim) {
		Init_PathSim(lua, sim);
		sol::table alg = sim["alg"].get_or_create<sol::table>();
		Init_Alg(lua, alg);
		sol::table map = sim["map"].get_or_create<sol::table>();
		Init_Map(lua, map);
		sol::table render = sim["render"].get_or_create<sol::table>();
		Init_Render(lua, render);
		sol::table unit = sim["unit"].get_or_create<sol::table>();
		Init_Unit(lua, unit);
		sol::table set = sim["set"].get_or_create<sol::table>();
		Init_Set(lua, set);
	}

	inline float getLinesizeFromCam() {
		Camera_2D* cam = cameras.getCamera<Camera_2D>(getCameraFlag());
		if (cam)return cam->zoom;
		else return 1;
	}

	inline void Render() {
		if (getABEFlag().empty() || getCameraFlag().empty()) return;
		if (!getDrawFlag().empty()) {
			for (DrawFlag& df : getDrawFlag()) {
				switch (df.shaderflag) {
				case ShaderKindFlag::Triangle: {
					Shader* shader = shaders.getShader("triangle");
					GL_ABE* abe = shaders.getABE(getABEFlag());
					std::unique_lock<std::mutex> lock_th(shaders.getMutex());
					if (shader && abe) {
						shader->use();
						shader->setM4fv("view", cameras.getView(getCameraFlag()));
						shader->setM4fv("projection", cameras.getProj(getCameraFlag()));
						shader->setFvec4("side", sfmsg.mapuser.GetDrawside());
						for (int i = 0; i < abe->draws.size(); ++i) {
							if (abe->draws[i].mask == df.flag) {
								abe->draws[i].vao.use();
								auto vertices = posvecs.getVerts<Vertex>(df.flag);
								if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size());
								abe->draws[i].vao.unuse();
							}
						}
					}
					break;
				}
				case ShaderKindFlag::Point: {
					Shader* shader = shaders.getShader("point");
					GL_ABE* abe = shaders.getABE(getABEFlag());
					std::unique_lock<std::mutex> lock_th(shaders.getMutex());
					if (shader && abe) {
						shader->use();
						shader->setM4fv("view", cameras.getView(getCameraFlag()));
						shader->setM4fv("projection", cameras.getProj(getCameraFlag()));
						shader->setFvec4("side", sfmsg.mapuser.GetDrawside());
						shader->setFloat("radius", 0.25 * sfmsg.mapuser.nsc.base);
						for (int i = 0; i < abe->draws.size(); ++i) {
							if (abe->draws[i].mask == df.flag) {
								abe->draws[i].vao.use();
								auto vertices = posvecs.getVerts<Vert_Point>(df.flag);
								if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size());
								abe->draws[i].vao.unuse();
							}
						}
					}
					break;
				}
				case ShaderKindFlag::Line: {
					Shader* shader = shaders.getShader("line");
					GL_ABE* abe = shaders.getABE(getABEFlag());
					std::unique_lock<std::mutex> lock_th(shaders.getMutex());
					if (shader && abe) {
						shader->use();
						shader->setM4fv("view", cameras.getView(getCameraFlag()));
						shader->setM4fv("projection", cameras.getProj(getCameraFlag()));
						shader->setFvec4("side", sfmsg.mapuser.GetDrawside());
						shader->setFloat("lineWidth", getDrawLineSize() * sfmsg.mapuser.nsc.zoom / getLinesizeFromCam());
						GLint vp[4];
						glGetIntegerv(GL_VIEWPORT, vp);
						shader->setFvec2("screenSize", { vp[2],vp[3] });
						for (int i = 0; i < abe->draws.size(); ++i) {
							if (abe->draws[i].mask == df.flag) {
								abe->draws[i].vao.use();
								auto vertices = posvecs.getVerts<Vertex>(df.flag);
								if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_LINES, 0, vertices.size());
								abe->draws[i].vao.unuse();
							}
						}
					}
					break;
				}
				case ShaderKindFlag::Text: {
					Shader* shader = shaders.getShader("char");
					GL_ABE* abe = shaders.getABE(getABEFlag());
					std::unique_lock<std::mutex> lock_th(shaders.getMutex());
					if (shader && abe) {
						shader->use();
						shader->setM4fv("view", cameras.getView("cam"));
						shader->setM4fv("projection", cameras.getProj("cam"));
						shader->setFvec4("side", sfmsg.mapuser.GetDrawside());
						glActiveTexture(GL_TEXTURE0);
						glBindTexture(GL_TEXTURE_2D, CharRenderer.getFontAtlas());
						shader->setInt("fontAtlas", 0);
						for (int i = 0; i < abe->draws.size(); ++i) {
							if (abe->draws[i].mask == df.flag) {
								abe->draws[i].vao.use();
								auto vertices = posvecs.getVerts<Vert_Text>(df.flag);
								if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size());
								abe->draws[i].vao.unuse();
							}
						}
					}
					break;
				}
				}
			}
		}
		if (!getDrawFlag_custom().empty()) {
			for (customDrawFlag& cdf : getDrawFlag_custom()) {
				Shader* shader = shaders.getShader(cdf.shaderflag);
				GL_ABE* abe = shaders.getABE(getABEFlag());
				std::unique_lock<std::mutex> lock_th(shaders.getMutex());
				if (shader && abe) {
					shader->use();
					for (int i = 0; i < cdf.ufs.size(); ++i) {
						if (cdf.ufs[i]->typeFlag == "bool") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<bool>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "int") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<int>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "float") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<float>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "ivec2") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::ivec2>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "vec2") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::vec2>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "ivec3") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::ivec3>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "vec3") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::vec3>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "ivec4") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::ivec4>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "vec4") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::vec4>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "mat3") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::mat3>(cdf.ufs[i]->uniformFlag));
						}
						else if (cdf.ufs[i]->typeFlag == "mat4") {
							shader->setUniform(cdf.ufs[i]->uniformFlag, cdf.get<glm::mat4>(cdf.ufs[i]->uniformFlag));
						}

					}
					for (int i = 0; i < abe->draws.size(); ++i) {
						if (abe->draws[i].mask == cdf.flag) {
							abe->draws[i].vao.use();
							if (cdf.ptypeflag == PosTypeFlag::OnlyInt) {
								auto vertices = posvecs.getVerts<int>(cdf.flag);
								if (!vertices.empty()) {
									if (cdf.stypeflag == ShaderKindFlag::Triangle)abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size() / cdf.vertexElems);
									else if (cdf.stypeflag == ShaderKindFlag::Line)abe->draws[i].vbo.draw_more(vertices, GL_LINES, 0, vertices.size() / cdf.vertexElems);
									else if (cdf.stypeflag == ShaderKindFlag::Point)abe->draws[i].vbo.draw_more(vertices, GL_POINTS, 0, vertices.size() / cdf.vertexElems);
								}
							}
							else if (cdf.ptypeflag == PosTypeFlag::OnlyFloat) {
								auto vertices = posvecs.getVerts<float>(cdf.flag);
								if (!vertices.empty())
									if (cdf.stypeflag == ShaderKindFlag::Triangle)abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size() / cdf.vertexElems);
									else if (cdf.stypeflag == ShaderKindFlag::Line)abe->draws[i].vbo.draw_more(vertices, GL_LINES, 0, vertices.size() / cdf.vertexElems);
									else if (cdf.stypeflag == ShaderKindFlag::Point)abe->draws[i].vbo.draw_more(vertices, GL_POINTS, 0, vertices.size() / cdf.vertexElems);
							}
							abe->draws[i].vao.unuse();
						}
					}
				}
			}

		}
	}

	inline void clearLuaState(sol::state& lua) {
		detail::RngSeed() = 12345u;
		detail::Rng();
		sol::table simT = lua["sim"];
		simT["_onUpdate"] = sol::nil;
		simT["_onArrive"] = sol::nil;

		Entities().clear();
		NextEntityId() = 1;

		LastPath().clear();
		LastExplored().clear();

		getShaderFlag().clear();
		getABEFlag().clear();
		getDrawFlag().clear();
		getDrawFlag_custom().clear();
		getCameraFlag() = "cam";
		getCameracfg().clear();

	}
	inline void clearSPCState() {
		posvecs.clear(1);
		shaders.clear(1);
		cameras.clear(1);
	}

	inline std::mutex api_mutex;
	inline std::queue<int>& getLuaapiOpeQueue() { static std::queue<int> apiOpeQueue = {}; return apiOpeQueue; }
	inline void pushOpeToQueue(int ope) {
		std::unique_lock<std::mutex> lock_th(api_mutex);
		getLuaapiOpeQueue().push(ope);
	}
	inline void OpeQueue() {
		std::unique_lock<std::mutex> lock_th(api_mutex);
		std::queue<int>& q = getLuaapiOpeQueue();
		while (!q.empty()) {
			int mask = q.front();
			q.pop();
			if (mask == 1)clearSPCState();
		}
	}

}
