#include "include.h"
#include "LuaAPI.h"// 放在 include.h 之后

void LUAAPP::Init(sol::state& lua) {
	lua.open_libraries(sol::lib::base, sol::lib::math);//lua初始化
	//创建一个模拟器表
	sol::table ps = lua["sim"].get_or_create<sol::table>();
	luaapi::Register(lua, ps);
}

void LUAAPP::registerLoadToEnv(sol::state& lua, sol::environment& env) {                    // 注册 load_subfile(path)
	sol::environment env_copy = env;                                                       // ★按值拷一份：environment 是轻量句柄，按引用捕获会悬空
	env["load_subfile"] = [&lua, env_copy](const std::string& path) {                       // 子脚本加载器
		sol::load_result sub_script = lua.load_file(path);                                  // 编译子脚本（只编译不执行）
		if (!sub_script.valid()) {                                                          // 编译失败：语法错/文件不存在
			std::string err_msg = sub_script.get<sol::error>().what();                      // 取真实错误（带 文件:行号）
			if (logs)logs->AddRemind("子脚本加载失败：" + err_msg);                   // 记到「运行日志」
			return;                                                                         // ★必须 return（原来没有，会拿无效结果继续跑）
		}
		sol::protected_function chunk = sub_script.get<sol::protected_function>();          // load_result → 受保护函数
		sol::set_environment(env_copy, chunk);                                             // 把它的 _ENV 换成沙盒环境
		sol::protected_function_result res = chunk();                                       // ★执行子脚本，错误在返回值里
		if (!res.valid()) {                                                                 // 子脚本运行出错
			sol::error e = res;                                                             // 取错误对象
			if (logs)logs->AddRemind("子脚本运行错误：" + std::string(e.what()));     // 记一条，主脚本继续
		}
		};
}

void LUAAPP::TestTh() {
	if (luath.joinable() == false) {
		luath = std::thread(&LUAAPP::alth_work_loop, this);
	}
}

void LUAAPP::luath_run() {
	LUATHLOCK();
	if (cur_path.empty())cur_path = sfmsg.actProj->editor.getTabpath();  // 路径在主线程取，worker 不再碰 editor
	th_luapause = th_luarerun = th_luastop = false;// 开新运行前清掉中断标志
	th_luarun = true;
}
void LUAAPP::luath_stop() {
	LUATHLOCK();
	th_luastop = true;// 钩子读它，正在跑的脚本下一批指令就退出来
}
void LUAAPP::luath_rerun() {
	LUATHLOCK();
	if (cur_path.empty())cur_path = sfmsg.actProj->editor.getTabpath();
	th_luastop = true;    // 若正在跑，先掀掉
	th_luapause = false;
	th_luarerun = true;   // 标记“这一轮结束后再跑一次”
	th_luarun = true;     // 空闲时直接开跑
}
void LUAAPP::luath_operate() {
	LUATHLOCK();
	th_operate = true;
}
bool LUAAPP::get_run() {
	LUATHLOCK();
	return th_luarun.load();
}
bool LUAAPP::get_error() {
	LUATHLOCK();
	return th_luaerror.load();
}
bool LUAAPP::th_testContinue() {
	LUATHLOCK();
	if (!th_luapause.load())return true;
	return false;
}

//设置脚本阻塞钩子
void LUAAPP::hook_cancel(lua_State* L, lua_Debug*) {
	lua_pushlightuserdata(L, &lua_cancel_key);
	lua_rawget(L, LUA_REGISTRYINDEX);
	auto* cancel_ptr = static_cast<std::atomic<bool>*>(lua_touserdata(L, -1));
	lua_pop(L, 1);
	if (cancel_ptr && cancel_ptr->load(std::memory_order_relaxed)) {
		lua_sethook(L, nullptr, 0, 0);// 先摘钩子，避免重复报错
		lua_pushstring(L, "脚本已手动停止");
		lua_error(L);
	}
}

void LUAAPP::alth_work_loop() {
	sol::state lua;
	Init(lua);
	float lastFrame = 0.0f;
	while (!th_exit.load()) {
		LUATHLOCK();
		if (th_luapause.load()) {
			LUATHUNLOCK();
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
			continue;
		}
		if (th_luarun.load()) {
			luaapi::clearLuaState(lua);
			std::string path = cur_path;// 锁内拷走路径
			LUATHUNLOCK();
			// 创建独立环境
			if (logs)logs->AddRemind("创建lua沙箱环境");
			sol::environment my_env(lua, sol::create, lua.globals());
			// 注册load_subfile函数到这个环境
			sfmsg.actProj->lua.registerLoadToEnv(lua, my_env);
			// 加载入口脚本
			if (logs)logs->AddRemind("加载入口脚本");
			sol::load_result main_chunk = lua.load_file(path);
			if (logs)logs->ClearLog();

			if (main_chunk.valid()) {
				if (logs)logs->AddRemind("lua运行准备就绪");
				sol::protected_function pf = main_chunk;                  // 用 protected_function
				sol::set_environment(my_env, pf);                         // 沙盒环境

				//注册钩子
				lua_State* L = lua.lua_state();                           // 裸 L
				lua_pushlightuserdata(L, &lua_cancel_key);                // registry 键
				LUATHLOCK();
				th_luastop = false;
				lua_pushlightuserdata(L, &th_luastop);                    // 取消标志
				LUATHUNLOCK();
				lua_rawset(L, LUA_REGISTRYINDEX);                         // 存进 registry
				lua_sethook(L, LUAAPP::hook_cancel, LUA_MASKCOUNT, 2000); // 每 2000 条指令查一次

				sol::protected_function_result res = pf();                // ★必须接返回值，错误在这里
				if (!res.valid()) {                                       // 出错了
					sol::error e = res;                                   // 取错误对象
					std::string err = e.what();                           // 错误文本（带 文件:行号）
					if (err.find("脚本已手动停止") != std::string::npos) {
						if (logs)logs->AddRemind("脚本已手动停止");                // 手点停止
					}
					else {
						if (logs)logs->AddRemind("脚本运行异常：" + err);          // ★真正的错误在这里
						LUATHLOCK();                                      // 置错误状态
						th_luaerror = true;                               // 交给下面那套逻辑
					}
				}
				else {
					if (logs)logs->AddRemind("lua脚本运行完成");                   // 这句现在才可信
				}
				lua_sethook(L, nullptr, 0, 0);                            // 清钩子
			}
			else { 
				std::string errMsg;
				try {
					sol::error loadErr = main_chunk;
					errMsg = loadErr.what();
				}
				catch (...) {
					errMsg = "无法转换 load_result 为 sol::error";
				}
				if (logs)logs->AddRemind("加载入口脚本失败：" + errMsg + "，路径：" + path);
				LUATHLOCK();
				th_luaerror = true;
				LUATHUNLOCK();
			}
			LUATHLOCK();
			if (th_luaerror) {
				LUATHUNLOCK();
				while (1) {
					LUATHLOCK();
					if (!th_operate.load()) {
						LUATHUNLOCK();
						std::this_thread::sleep_for(std::chrono::milliseconds(80));
						continue;
					}
					th_operate = false;
					th_luaerror = false;
					if (th_luarerun.exchange(false)) {
						th_luastop = false;// 重载：清中断，下一圈重新 load_file 再跑
						if (logs)logs->AddRemind("lua脚本重载");
					}
					else {
						th_luapause = true;
						th_luarun = false;
						th_luastop = false; 
						luaapi::clearLuaState(lua);
						luaapi::pushOpeToQueue(1);
						if (logs)logs->AddRemind("lua脚本已停止");
					}
					break;
				}
			}
			else {
				th_luapause = true;
				th_luarun = false;
				th_luastop = false;
				luaapi::clearLuaState(lua);
				luaapi::pushOpeToQueue(1);
			}
		}
	}
	luaapi::clearLuaState(lua);
}

void LUAAPP::Render() { 
	if (luaapi::getCameraFlag().empty()) return;
	if (cameras.getState(luaapi::getCameraFlag())) {
		cameras.flashCameraMats(luaapi::getCameraFlag());
		luaapi::Render();
	}
}

void LUAAPP::OpeQueue() { luaapi::OpeQueue(); }
