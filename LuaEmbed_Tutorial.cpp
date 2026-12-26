// =============================================================================
//  Lua 嵌入 C++ 教程（PathSim 项目用）—— 从"单机 Lua"到"嵌入 Lua"
//
//  这份文件既能读也能编译：
//    · 注释是教程正文；
//    · 代码是可运行的示例（main 里两段：裸 C API 一段，sol 一段）。
//
//  为什么是 .cpp 不是 .c：
//    sol2 是 C++ 模板库（用了 class/模板/异常），.c 文件编译不过。
//    想跑裸 C API 那一段，理论上可以用 .c，但既然要参 sol，就统一 .cpp。
//
//  怎么单独编译它（不放进 PathSim 工程也行）：
//    cl /std:c++17 /EHsc /utf-8 /I"F:\vs 项目集\PathSim" /I"F:\vs 项目集\PathSim\lua" ^
//       /I"F:\vs 项目集\PathSim\glm" LuaEmbed_Tutorial.cpp lua\*.obj /Fe:tutorial.exe
//    （lua\*.obj = 你工程里那批 CompileAsC 编出来的目标文件）
// =============================================================================

// =============================================================================
//  第 0 章  先建立正确的心智模型
// =============================================================================
//  单机 Lua：你的程序就是 Lua 脚本，os/io/print 都是现成的。
//
//  嵌入 Lua：**主程序是 C++**，Lua 只是被 C++ 创建出来的一个"计算器"。
//     · C++ 那边：可以同时存在很多个 lua_State（每个都是一台独立虚拟机）；
//     · Lua 那边：看不到 C++ 的类、内存、线程，只能看到 C++ 主动"送进来"的函数和表；
//     · 两边的唯一通道：**栈**（C++ 压参数 → Lua 读 → 结果压回栈 → C++ 弹出来）。
//     · 传"对象"只有一个办法：把 C++ 指针塞进 userdata 或 lightuserdata，让 Lua 帮你拿着。
//
//  一句话：你写的是"一个能跑脚本的 C++ 程序"，不是"一个用 C++ 写的 Lua 库"。
// =============================================================================

#include "sol/sol.hpp"          // C++ 包装层（内部会 include lua.h/lauxlib.h/lualib.h）

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

// =============================================================================
//  第 1 章  lua_State：一台虚拟机
// =============================================================================
//  lua_State* L 就是"一台 Lua 虚拟机 + 它自己的全局表 + 它自己的栈"。
//    · 两套全局变量不会互相污染（你可以一个脚本一套）；
//    · 同一个 L 不是线程安全的：**只能有一个线程在用它**（你的 LUAAPP 就是这么做的）；
//    · 用完必须 lua_close(L)（sol::state 的析构会帮你做）。
//
//  栈的索引规则（贯穿全文，先背下来）：
//      正索引  1 = 最底下的元素，2 = 再上一个 …
//      负索引 -1 = 栈顶，-2 = 栈顶下面一个 …
//      栈顶位置 = lua_gettop(L)
//  压栈之后所有负索引都会变，所以"先把索引锁成绝对值"是常用手法：lua_absindex(L, idx)。

// =============================================================================
//  第 2 章  裸 C API：写一个能被 Lua 调用的 C++ 函数
// =============================================================================
//  所有能被 Lua 调用的 C 函数，签名固定：
//      int f(lua_State* L);
//  契约（就 3 条）：
//      1) 参数已经在栈里，第 1 个参数在索引 1，第 2 个在 2 ……
//      2) 你返回之前把结果"压栈"，压了几个就 return 几；
//      3) 出错不要 return，用 luaL_error（内部 longjmp，直接跳过你的 C++ 栈帧）。
//
//  下面这个函数：Lua 里写 add(2, 3) 能拿到 5。

static int l_add(lua_State* L) {                                  // Lua 调用的入口
	lua_Integer a = luaL_checkinteger(L, 1);                      // 取第 1 个参数（不是整数就报错）
	lua_Integer b = luaL_checkinteger(L, 2);                      // 取第 2 个参数
	lua_pushinteger(L, a + b);                                    // 结果压栈
	return 1;                                                     // 返回 1 个值
}

//  第 2 章的重点：为什么必须用栈？
//    Lua 是 C 写的，Lua 的值有 8 种类型、还带 GC，C++ 没法用普通参数传。
//    栈就是一个"类型安全的共享缓冲区"：谁都能读写，索引规则统一，GC 也知道栈上的值不能回收。

// =============================================================================
//  第 3 章  upvalue：C 函数怎么"记住"C++ 的数据
// =============================================================================
//  上面的 l_add 是无状态的。真实场景（你的 sim.map、sim.alg）必须让函数拿到 C++ 对象。
//  办法：注册时把指针作为 upvalue 塞进闭包，函数里用 lua_upvalueindex(1) 取回。
//
//  下面的 l_counter 演示：每个闭包有自己的计数，互不干扰。

static int l_counter(lua_State* L) {                              // 一个"计数器"函数
	int* p = static_cast<int*>(lua_touserdata(L, lua_upvalueindex(1)));  // 取第 1 个 upvalue（C++ 指针）
	if (p) ++(*p);                                                 // 累加
	lua_pushinteger(L, p ? *p : -1);                               // 结果压栈
	return 1;                                                      // 返回 1 个值
}

//  在 C++ 侧这样注册一个"属于自己的计数器"：
//      int* box = new int(0);                 // 你的数据（真实项目里是 ProjectContext*）
//      lua_pushlightuserdata(L, box);         // 先压指针
//      lua_pushcclosure(L, l_counter, 1);     // 再建闭包：上面 1 个值变成 upvalue
//      lua_setglobal(L, "counter");           // 存成全局
//  注意：lightuserdata 不进 GC，new 出来的东西得你自己 delete（或用 userdata + __gc）。

// =============================================================================
//  第 4 章  表（table）：Lua 里的"一切"
// =============================================================================
//  在 Lua 里：全局变量表、模块、命名空间、对象、数组、字典 —— 全是 table。
//  所以"C++ 功能注册给脚本"这件事，本质就是"往表里塞函数"。
//
//  三种常见结构：
//    1) 一张平表：      sim.map.get(x,y)      → 表 sim 里 表 map 里 函数 get
//    2) 数组：          path[1], path[2]       → 连续整数键
//    3) 对象（元表）：  vec.x, vec:len()       → 表 + __index 元表
//
//  建子表的裸 C API 写法（顺序别错）：
//      lua_newtable(L);                          // 父表
//      luaL_getsubtable(L, -1, "map");           // 取/建 sim.map，结果在栈顶
//      lua_pushcfunction(L, l_add);              // 往子表里塞函数
//      lua_setfield(L, -2, "add");               // map.add = 那个函数
//      lua_pop(L, 1);                            // 弹掉 map
//      lua_setglobal(L, "sim");                  // sim 设成全局
//
//  ★ 为什么用 luaL_getsubtable 而不是"getfield + 判空 + createtable"：
//    它一步完成"有就取、没有就建并塞回去"，少 4 行、少一次出错机会。

// =============================================================================
//  第 5 章  宿主怎么跑脚本（以及为什么不能用 lua_call）
// =============================================================================
//  运行一段 Lua 的完整流程只有两步：**编译** 和 **调用**。
//
//      luaL_loadstring(L, code);                  // 编译：成功时函数在栈顶，失败时错误信息在栈顶
//      lua_pcall(L, 0, 0, 0);                     // 调用：0 个参数、0 个返回值、无消息处理器
//
//  ★ 为什么不用 lua_call：lua_call 出错时没有人接住，会直接 longjmp 到最外层 / abort，
//    你的 C++ 程序当场死。lua_pcall 会把错误留在栈顶、返回错误码，让你能记日志。
//
//  标准的"保护调用"骨架（背下来，见面就用）：
//      int top = lua_gettop(L);                   // 记录现场
//      if (luaL_loadfile(L, "a.lua") != LUA_OK) { /* 错误在栈顶 */ lua_settop(L, top); return; }
//      if (lua_pcall(L, 0, 0, 0) != LUA_OK)     { /* 错误在栈顶 */ lua_settop(L, top); return; }
//      lua_settop(L, top);                        // 还原现场
//
//  返回值个数：pcall 的第 3 个参数写 LUA_MULTRET = "脚本返回多少我全要"。

// =============================================================================
//  第 6 章  沙盒（environment）：让脚本只能看见你允许的东西
// =============================================================================
//  默认脚本能摸到 _G（全局表），等于能拿到所有你注册的东西。
//  想隔离，就给脚本换一个 _ENV：
//
//      lua_newtable(L);                                    // 沙盒表
//      lua_newtable(L);                                    // 它的元表
//      lua_getglobal(L, "_G");                             // __index = 全局表（只读继承）
//      lua_setfield(L, -2, "__index");
//      lua_setmetatable(L, -2);
//      lua_setupvalue(L, -2, 1);                           // 把栈顶的沙盒塞给函数的第 1 个 upvalue（_ENV）
//
//  沙盒表里再放你自己的 pcall/load，就能防脚本"把中断错误吃掉"（你的 LUAAPP_ref 里干过）。
//
//  注意 Lua 5.2+ 才有 _ENV 机制；5.4 里每个函数都有一个叫 _ENV 的 upvalue。

// =============================================================================
//  第 7 章  中断一个跑飞了的脚本（钩子）
// =============================================================================
//  脚本死循环时 C++ 是叫不停的 —— Lua 在执行 Lua 代码，你的代码根本没机会运行。
//  唯一办法：让 Lua 虚拟机自己定期回调你：
//
//      lua_sethook(L, my_hook, LUA_MASKCOUNT, 2000);   // 每 2000 条指令回调一次 my_hook
//
//      static void my_hook(lua_State* L, lua_Debug*) {
//          if (cancelled) { lua_sethook(L, nullptr, 0, 0); lua_pushstring(L, "stopped"); lua_error(L); }
//      }
//
//  ★ 三个关键点：
//    1) 钩子没有 upvalue，拿不到 this —— 只能通过 registry 里存的 lightuserdata 取标志；
//    2) count 别写 1（每条指令都回调，慢几十倍），1000~10000 合适；
//    3) 钩子只在"执行 Lua 指令"时触发；如果脚本卡在你导出的 C++ 函数里的死循环，钩子进不来。

// =============================================================================
//  第 8 章  sol 是什么：把栈包装成 C++ 类型
// =============================================================================
//  sol 不改变 Lua 的任何机制，它只是让你**不用手写 gettop/push/pop**：
//
//    Lua 概念              sol 类型                说明
//    ----------------      -------------------     ------------------------------------------
//    虚拟机                sol::state              创建/销毁一个 lua_State（析构自动 lua_close）
//    只读视图              sol::state_view         从任意 lua_State* 包一层，不拥有
//    任意值                sol::object             一个 Lua 值的引用（valid()/get_type()/as<T>()）
//    表                    sol::table              索引/赋值/遍历/set_function
//    函数                  sol::protected_function 出错不抛（结果里带错误），推荐用它
//    加载结果              sol::load_result        只编译不执行；move-only，不能拷贝
//    环境                  sol::environment        一张表 + 指向父表的 __index
//    变参                  sol::variadic_args      Lua 的 ...
//    错误                  sol::error              带 .what() 的异常类型
//
//  ★ sol 的对象都是"引用语义"：sol::table 拷贝一份很便宜（内部是一个 registry 引用），
//    但它们指向的是同一个 Lua 表 —— 你改一个，另一个也变。

// =============================================================================
//  第 9 章  sol 实战：把 sim 这个名字注册进脚本
// =============================================================================
//  演示三件事：子表、函数、以及"函数回调 Lua"。

struct SimState {                                                 // 假装是模拟器状态
	double speed = 2.0;                                            // 速度
	int    ticks = 0;                                             // 帧计数
};

static void register_sim(sol::state& lua, SimState* st) {         // 注册入口
	sol::table sim = lua["sim"].get_or_create<sol::table>();      // ★取/建顶层表 sim
	sim.set("version", "1.0");                                    // 普通字段
	sim.set("speed", st->speed);                                  // 数据镜像

	sol::table map = sim["map"].get_or_create<sol::table>();      // ★取/建子表 sim.map
	map.set_function("get", [](int x, int y) {                    // 挂函数
		return y * 100 + x;                                       // 假装查表
	});
	map.set_function("size", [] {                                 // 多返回值（pair 会被拆成两个）
		return std::make_pair(64, 48);
	});

	sim.set_function("tick", [st](sol::this_state ts, int n) {    // ★带 this_state（拿 lua_State*）
		st->ticks += n;                                           // 改 C++ 状态
		lua_State* L = ts;                                        // this_state 可转 lua_State*
		if (n < 0) luaL_error(L, "tick 次数不能是负数: %d", n);   // 出错用 luaL_error
		return st->ticks;                                         // 返回新计数
	});

	sim.set_function("run_callback", [](sol::protected_function fn) {  // C++ 调 Lua 回调
		sol::protected_function_result r = fn(42);                // ★接结果（出错不抛）
		if (!r.valid()) {                                         // 回调炸了
			sol::error e = r;                                     // 取错误
			std::printf("  [C++] 回调出错: %s\n", e.what());
			return -1;
		}
		return r.get<int>();                                     // 取返回值
	});
}

// =============================================================================
//  第 10 章  一定会踩的坑（都是实测过的）
// =============================================================================
//  坑 1  t["k"] 是代理，没有 .as<T>()
//        t["k"].as<int>()    [X] 编译不过
//        t.get<int>("k")     [OK]
//
//  坑 2  代理隐式转成 sol::table / sol::object 会访问违例（实测 0xC0000005）
//        sol::table x = sv["sim"];        [X]
//        sol::table x = sv["sim"].get<sol::table>();   [OK]
//
//  坑 3  绑定函数第一参数不能写 lua_State*
//        [](lua_State* L, int x){}         [X] 运行时崩
//        [](sol::this_state ts, int x){}   [OK]
//
//  坑 4  protected_function 出错**不抛异常**
//        try { f(); } catch(...){}         [X] catch 永远不进
//        auto r = f(); if (!r.valid()) {}  [OK]
//
//  坑 5  同一个 lua_State 只能一个线程用；跨线程访问一律加锁或改成命令队列。
//
//  坑 6  sol 对象（table/function/reference）离开所属 state 就是野指针；state 销毁前要清干净。

// =============================================================================
//  第 11 章  可运行示例
// =============================================================================

// ---- 11.1 裸 C API 一遍（看清底层到底发生了什么）----
static void demo_raw_c_api() {
	std::printf("== 11.1 裸 C API ==\n");
	lua_State* L = luaL_newstate();                               // 建虚拟机
	luaL_openlibs(L);                                             // 开标准库

	lua_register(L, "add", l_add);                                // 注册 add 函数

	int* box = new int(0);                                        // upvalue 数据
	lua_pushlightuserdata(L, box);                                // 压指针
	lua_pushcclosure(L, l_counter, 1);                            // 建带 1 个 upvalue 的闭包
	lua_setglobal(L, "counter");                                  // 存成全局 counter

	const char* code = "print(add(2,3)); print(counter()); print(counter())";  // 脚本
	if (luaL_loadstring(L, code) != LUA_OK) {                     // 编译
		std::printf("  编译失败: %s\n", lua_tostring(L, -1));
		delete box;
		lua_close(L);
		return;
	}
	if (lua_pcall(L, 0, 0, 0) != LUA_OK)                          // 执行（保护调用）
		std::printf("  运行失败: %s\n", lua_tostring(L, -1));

	delete box;                                                   // lightuserdata 不进 GC，自己删
	lua_close(L);                                                 // 关虚拟机
}

// ---- 11.2 sol 版（同样的东西，代码短一半，还带类型检查）----
static void demo_sol() {
	std::printf("== 11.2 sol 版 ==\n");
	sol::state lua;                                               // 建虚拟机（析构自动 close）
	lua.open_libraries(sol::lib::base, sol::lib::math);            // 开库

	SimState st;                                                  // C++ 状态
	register_sim(lua, &st);                                       // 注册 sim.*

	const char* code = R"LUA(
		print("version = " .. sim.version)
		print("map.get(3,4) = " .. sim.map.get(3, 4))
		local w, h = sim.map.size()
		print("size = " .. w .. " x " .. h)
		print("tick(5) = " .. sim.tick(5))
		-- 让 C++ 回调 Lua：传一个函数进去，C++ 那边会调用它
		local r = sim.run_callback(function(v) return v * 2 end)
		print("callback 返回 = " .. r)
	)LUA";

	sol::protected_function_result res = lua.script(code, sol::script_pass_on_error);  // 不抛，接结果
	if (!res.valid()) {                                           // 脚本出错
		sol::error e = res;
		std::printf("  脚本出错: %s\n", e.what());
		return;
	}
	std::printf("  C++ 侧状态: ticks=%d\n", st.ticks);            // 验证脚本真的改到了 C++
}

// ---- 11.3 错误处理演示（故意写错）----
static void demo_error() {
	std::printf("== 11.3 错误处理 ==\n");
	sol::state lua;
	lua.open_libraries(sol::lib::base);

	sol::table sim = lua["sim"].get_or_create<sol::table>();      // 注册一个会报错的函数
	sim.set_function("boom", [](sol::this_state ts) {
		luaL_error(ts, "这是 C++ 抛回来的错误");
	});

	sol::protected_function_result r = lua.script("sim.boom()", sol::script_pass_on_error);
	if (!r.valid()) {                                             // ★错误在返回值里，不在异常里
		sol::error e = r;
		std::printf("  正确捕获: %s\n", e.what());                // 会带 文件:行号
	}
	else {
		std::printf("  （没报错，说明预期不对）\n");
	}
}

//int main() {
//	demo_raw_c_api();                                             // 底层那套
//	demo_sol();                                                   // sol 那套
//	demo_error();                                                 // 错误处理
//	std::printf("\n全部示例执行完毕。\n");
//	return 0;
//}

// =============================================================================
//  第 12 章  自查清单（学完对照着看，能答上来就算入门）
// =============================================================================
//  1) Lua 的 C 函数签名是什么？参数在哪？返回什么？
//  2) 正索引和负索引有什么区别？为什么要 lua_absindex？
//  3) 为什么宿主必须用 lua_pcall 而不是 lua_call？
//  4) 怎么让 C 函数拿到 C++ 对象？upvalue 和 userdata 各有什么代价？
//  5) 子表是怎么建出来的？luaL_getsubtable 比手写三步好在哪？
//  6) 沙盒是怎么做的？_ENV 是什么？
//  7) 怎么中断一个死循环脚本？为什么 C++ 函数里的死循环停不下来？
//  8) sol::object / sol::table / sol::function 的区别？为什么它们"便宜但危险"？
//  9) 为什么代理不能 as，却可以隐式转 double？
//  10) 为什么绑定的第一个参数要用 sol::this_state 而不是 lua_State*？
//
//  能答上 8 条以上，你就能独立往 PathSim 里加绑定、也能看懂我给的 LuaSimApi.h 了。
// =============================================================================

// ############################################################################
//  #
//  #   附录 C / D：速查表（原 Lua_Sol_CheatSheet.h 的全部内容）
//  #   C = Lua 5.4 C API；D = sol2。查东西直接在本文件里 Ctrl+F。
//  #   ★ 下面整块被 #if 0 关掉了（它本身是代码片段，不是注释），只当手册看。
//  #
//  ############################################################################

#if 0
// =============================================================================
// A-0. 你可能看到的老教程 vs 5.4 的差异（先避开这些坑）
// =============================================================================
// lua_open()              -> luaL_newstate()          // 5.1 的名字，已删
// luaL_register()         -> luaL_setfuncs()          // 5.2 已删
// lua_objlen()            -> lua_rawlen()             // 5.2 改名
// lua_newuserdata()       -> lua_newuserdatauv(L,size,0)
// luaL_typerror()         -> luaL_typeerror()         // 5.4 新增
// lua_getctx()            -> 5.3 就删了（不是 5.4），改用 lua_pcallk 的 ctx 参数
// lua_resume(L,nargs)     -> lua_resume(L, from, nargs, &nresults)  // 5.4 改签名
// 数字分两种：LUA_TNUMBER 里还有“整数/浮点”之分，用 lua_isinteger() 区分
// 也就是说：网上搜到的 5.1/5.2 例子大多要改名字才能用。

// =============================================================================
// A-1. 状态机（lua_State）
// =============================================================================
lua_State* L = luaL_newstate();            // 创建状态机（默认分配器）；失败返回 NULL
luaL_openlibs(L);                          // 打开全部 10 个：base/package/coroutine/table/io/os/string/math/utf8/debug
lua_close(L);                              // 关闭状态机，释放它管理的一切（含所有 userdata 的 __gc）

lua_State* T = lua_newthread(L);           // 在 L 里创建一个协程（新线程），压栈并返回
lua_resume(L, from, nargs, &nresults);     // 启动/恢复协程；from = 谁恢复它（主线程传 NULL）
lua_yield(L, nresults);                    // 让出协程，nresults = 交回给 resume 的值个数
lua_yieldk(L, nr, ctx, k);                 // 可续执行的 yield（k 是恢复后继续跑的 C 函数）
lua_isyieldable(L);                        // 当前能否 yield
lua_status(L);                             // LUA_OK / LUA_YIELD / 错误码
lua_resetthread(L);                        // 重置协程（5.4 新增；5.4.7 里已标 Deprecated，改用 lua_closethread）
lua_closethread(L, from);                  // 5.4.3+ 关闭协程并跑它的 __close

int top = lua_gettop(L);                   // 当前栈里有几个值
lua_settop(L, top);                        // 把栈截/补到 top 个（负数 = 从栈顶数），最常用的“还原现场”
lua_checkstack(L, n);                      // 确保还能压 n 个（压之前先查，防溢出）
lua_absindex(L, idx);                      // 把负索引换成绝对索引（压栈后索引会变，常用它先锁定）
lua_pushvalue(L, idx);                     // 把 idx 处的值复制一份压栈
lua_rotate(L, idx, n);                     // 旋转 [idx..top] 这么一段（实现“把某个元素挪到别处”）
lua_copy(L, from, to);                     // 把 from 的值复制到 to（不弹栈）
lua_xmove(from, to, n);                    // 在两个 lua_State 之间搬 n 个值（协程间传参）
lua_insert(L, idx);                        // 宏：把栈顶元素移到 idx
lua_remove(L, idx);                        // 宏：删掉 idx 处元素
lua_replace(L, idx);                       // 宏：用栈顶替换 idx 处元素
lua_pop(L, n);                             // 宏：弹 n 个

// =============================================================================
// A-2. 类型判断 / 取值（都不改变栈）
// =============================================================================
lua_type(L, idx);                          // 返回 LUA_TNIL/BOOLEAN/LIGHTUSERDATA/NUMBER/STRING/TABLE/FUNCTION/USERDATA/THREAD/NONE
lua_typename(L, t);                        // 类型码 -> "number" 之类的字符串
lua_isnil / lua_isboolean / lua_istable        / lua_isthread / lua_islightuserdata  // 这些是宏（lua_type == LUA_TXXX）
lua_isnumber / lua_isstring / lua_iscfunction  / lua_isinteger / lua_isuserdata      // ★这些在 5.4 是函数，不是宏

lua_tonumberx(L, idx, &isnum);             // 取数字（会触发 __index 转换？不会；只做字符串->数字转换）
lua_tointegerx(L, idx, &isnum);            // 取整数
lua_toboolean(L, idx);                     // 只有 nil/false 为 0，其余（含 0 和 ""）为 1
lua_tolstring(L, idx, &len);               // 取字符串+长度；数字会被就地转成字符串（★会改栈里的值）
lua_rawlen(L, idx);                        // 字符串长度 / 表长度 / userdata 字节数（不调 __len）
lua_tocfunction(L, idx);                   // 取 C 函数指针
lua_touserdata(L, idx);                    // userdata 内存块 或 lightuserdata 的指针
lua_tothread(L, idx);                      // 取协程
lua_topointer(L, idx);                     // 取任意对象地址（只用来做 key/打日志，不要解引用）
lua_tostring(L, idx);                      // 宏 = lua_tolstring(L, idx, NULL)

lua_arith(L, LUA_OPADD);                   // 弹出两个操作数，压入运算结果（LUA_OPADD/SUB/MUL/DIV/MOD/POW/UNM/IDIV，会走元方法）
lua_compare(L, i1, i2, LUA_OPEQ);          // 比较（走 __eq/__lt/__le）：LUA_OPEQ/OPLT/OPLE
lua_rawequal(L, i1, i2);                   // 原始比较（不走元方法）
lua_len(L, idx);                           // 压入长度（走 __len），结果可能是任意类型
lua_stringtonumber(L, "3.14");             // 字符串转数字并压栈；返回“吃掉”的字符数，0 = 失败

// =============================================================================
// A-3. 压栈（push）
// =============================================================================
lua_pushnil(L);
lua_pushboolean(L, 1);
lua_pushinteger(L, 42);                    // lua_Integer 是 64 位整数
lua_pushnumber(L, 3.14);                   // lua_Number 默认 double
lua_pushlstring(L, buf, len);              // 带二进制安全的字符串（中间可以有 \0）
lua_pushstring(L, "abc");                  // 遇到 \0 截断；失败抛错
lua_pushfstring(L, "%d/%s/%.2f", 1, "x", 2.0);  // ★只支持 %s %c %d %I %f %p %U %%，没有 %L、没有 %lld
lua_pushvfstring(L, fmt, va);              // 上面那个的 va_list 版
lua_pushlightuserdata(L, ptr);             // 压一个裸指针（不进 GC，常用来当“句柄/注册表 key”）
lua_pushthread(L);                         // 压入当前协程
lua_pushcfunction(L, my_cfunc);            // 宏 = lua_pushcclosure(L, f, 0)
lua_pushcclosure(L, my_cfunc, nup);        // 闭包：最上面 nup 个栈元素变成它的 upvalue

// =============================================================================
// A-4. 读全局 / 读表 / 建表 / 写回
// =============================================================================
lua_getglobal(L, "name");                  // ★5.4 是函数（5.3 及以前才是宏），压入 _G.name
lua_setglobal(L, "name");                  // ★5.4 是函数（5.3 及以前才是宏），弹出栈顶存成全局

lua_createtable(L, narr, nrec);            // 新建空表压栈（narr=数组部分预估, nrec=哈希部分预估，只是性能提示）
lua_newtable(L);                           // 宏 = lua_createtable(L, 0, 0)

lua_getfield(L, idx, "k");                 // 压入 t.k（会走 __index）
lua_setfield(L, idx, "k");                 // 弹出栈顶存成 t.k（会走 __newindex）★建子表/挂函数最常用
lua_gettable(L, idx);                      // 键在栈顶，弹出键、压入 t[key]
lua_settable(L, idx);                      // 弹出 key 和 value，t[key] = value
lua_geti(L, idx, n);                       // t[n]
lua_seti(L, idx, n);                       // t[n] = 栈顶
lua_rawget(L, idx) / lua_rawset(L, idx);   // 同上但不走元方法
lua_rawgeti(L, idx, n) / lua_rawseti(L, idx, n);
lua_rawgetp(L, idx, ptr) / lua_rawsetp(L, idx, ptr);  // 用指针当 key（LUA_REGISTRYINDEX 里的常用技巧）

lua_next(L, idx);                          // 遍历表：进循环前压 nil，之后“弹 key、压 nextkey+value”，返回 0 结束

// =============================================================================
// A-5. 子表 / 模块 / 函数注册（你要做的核心）
// =============================================================================
typedef struct luaL_Reg { const char* name; lua_CFunction func; } luaL_Reg;

luaL_Reg my_lib[] = {                      // 函数表，最后必须是 {NULL,NULL} 结尾
	{ "get",  l_get  },
	{ "set",  l_set  },
	{ NULL,   NULL   }
};

luaL_newlib(L, my_lib);                    // 宏：建一个模块表并注册 my_lib（= luaL_newlibtable + luaL_setfuncs(…,0)）
luaL_setfuncs(L, my_lib, nup);             // 把 my_lib 注册到“栈顶下面那张表”里；nup = 给每个函数带几个 upvalue
                                           //   栈布局要求：[表][upvalue1..upvaluen]  调用后 upvalue 被弹出
luaL_getsubtable(L, idx, "map");           // ★取 idx 处的子表 t.map 压栈；不存在就新建一个空表塞进去
luaL_requiref(L, "PathSim", luaopen_x, 1); // 注册模块：塞进 package.loaded["PathSim"]，glb=1 时同时设为全局
lua_register(L, "name", my_cfunc);         // 宏 = pushcfunction + setglobal，注册单个全局 C 函数
lua_upvalueindex(n);                       // 伪索引：访问第 n 个 upvalue（★这是 C 函数拿到 C++ 对象的唯一路子）

// 子表嵌套的典型写法（栈上必须已经有一张父表，比如 luaL_newlib 建出来的模块表）：
luaL_newlib(L, pathsim_lib);               // 栈: [PathSim]
luaL_getsubtable(L, -1, "map");            // 栈: [PathSim, map]
lua_pushlightuserdata(L, &g_ctx);          // 栈: [PathSim, map, ctx]   ← 准备 1 个 upvalue
luaL_setfuncs(L, map_lib, 1);              // 栈: [PathSim, map]        ← 函数都带 ctx 这个 upvalue
lua_pop(L, 1);                             // 栈: [PathSim]
lua_setglobal(L, "PathSim");               // 弹栈并设成全局

// =============================================================================
// A-6. 调用 Lua 函数
// =============================================================================
lua_call(L, nargs, nresults);              // 不保护调用：出错直接崩/长跳转出来，别在宿主里用
lua_pcall(L, nargs, nresults, msgh);       // ★保护调用：返回值 0=LUA_OK，否则 LUA_ERRRUN/ERRSYNTAX/ERRMEM/ERRERR，错误信息在栈顶
                                           //   nresults = LUA_MULTRET 表示“有多少返回多少”
                                           //   msgh = 0 表示不要消息处理器；做回溯就传一个 C 函数索引
lua_load(L, reader, data, "=chunk", "t");  // 从任意数据源编译代码（编译好的函数压栈）
luaL_loadfilex(L, path, "t");              // 编译文件；mode "t"=只收文本, "b"=只收二进制, NULL/"bt"=都收
luaL_loadstring(L, "return 1+1");          // 编译字符串
lua_dump(L, writer, ud, strip);            // 把函数 dump 成字节码
lua_toclose(L, idx);                       // 5.4：把该位置的变量标记为“弹栈时调 __close”

// 标准保护调用骨架（自己写宿主时反复用）：
int top = lua_gettop(L);
lua_getglobal(L, "f");
lua_pushinteger(L, 10);
if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
	const char* err = lua_tostring(L, -1);   // 错误信息：如果出错，栈顶就是它
	// 记日志 ...
	lua_settop(L, top);                     // ★无论如何还原栈
	return;
}
// 成功：结果在栈顶
lua_settop(L, top);

// =============================================================================
// A-7. 错误处理 / 参数检查（lauxlib，最常用的一批）
// =============================================================================
luaL_error(L, "坐标越界: (%I, %I)", x, y); // ★在 C 函数里抛 Lua 错误（longjmp），不会返回
lua_error(L);                              // 把栈顶值当错误对象抛出去
lua_atpanic(L, my_panic);                  // 设置“没人接住的错误”的兜底回调
luaL_traceback(L, L1, "msg", 1);           // 压入调用栈回溯文本（配 pcall 的 msgh 用）
luaL_argerror(L, 1, "必须是正数");         // 标准格式的参数错误（自动带 “bad argument #1 to 'f'”）
luaL_typeerror(L, 1, "table");             // 5.4 新增，类型不对时的标准报错
luaL_where(L, 1);                          // 压入“文件名:行号:”前缀

luaL_checkany(L, 1);                       // 至少要有这个参数
luaL_checktype(L, 1, LUA_TTABLE);          // 类型必须对，否则报错
luaL_checkstack(L, n, "msg");              // 还能压 n 个吗
luaL_checklstring(L, 1, &len);             // ★取字符串，顺带校验
luaL_optlstring(L, 2, "默认", &len);       // 参数可缺省，缺省给默认值
luaL_checknumber(L, 1) / luaL_optnumber(L, 2, 0.0);
luaL_checkinteger(L, 1) / luaL_optinteger(L, 2, 0);
luaL_opt(L, luaL_checkinteger, 2, 0);      // 宏：luaL_opt(L,f,n,d) = (f)(L,n,d)
luaL_len(L, 1);                            // 取长度（lua_Integer，走 __len）
luaL_tolstring(L, 1, &len);                // ★任意类型转字符串（会调 __tostring），结果压栈
luaL_fileresult(L, stat, fname);           // 把 C 的 errno 结果转成 Lua 的 (nil,msg,errno)
luaL_execresult(L, stat);                  // 同上的 system() 版

// =============================================================================
// A-8. 注册表 / 引用（把 Lua 对象长期存在 C++ 里）
// =============================================================================
LUA_REGISTRYINDEX                          // 全局注册表（所有 C 代码共享，脚本看不到）
LUA_RIDX_GLOBALS / LUA_RIDX_MAINTHREAD     // 注册表里的固定槽位：全局表 / 主线程
luaL_ref(L, LUA_REGISTRYINDEX);            // 把栈顶对象存起来，返回一个整数“引用号”（然后弹栈）
luaL_unref(L, LUA_REGISTRYINDEX, ref);     // 释放引用
lua_rawgeti(L, LUA_REGISTRYINDEX, ref);    // 按引用号取回来压栈

// =============================================================================
// A-9. 元表 / userdata（做 C++ 类给脚本用）
// =============================================================================
lua_newuserdatauv(L, sizeof(MyObj), 0);    // 分配内存并压栈，返回可写的 void*（5.4 替代 lua_newuserdata）
lua_getiuservalue(L, idx, 1);              // 取 userdata 附带的第 n 个“用户值”
lua_setiuservalue(L, idx, 1);              // 存 userdata 附带的第 n 个“用户值”
luaL_newmetatable(L, "PathSim.Vec2");      // 建/取注册表里的元表并压栈（同名只会建一次）
luaL_setmetatable(L, "PathSim.Vec2");      // 给栈顶对象设该元表
luaL_checkudata(L, 1, "PathSim.Vec2");     // ★校验并返回 void*（不是这个类型就报错）
luaL_testudata(L, 1, "PathSim.Vec2");      // 同上但返回 NULL 而不报错
lua_getmetatable(L, idx) / lua_setmetatable(L, idx);
luaL_getmetafield(L, idx, "__index");      // 取元方法
luaL_callmeta(L, idx, "__tostring");       // 直接调用元方法

// 标准 OOP 骨架：
luaL_newmetatable(L, "PathSim.Vec2");      // 栈: [mt]
lua_pushvalue(L, -1);                      // 栈: [mt, mt]
lua_setfield(L, -2, "__index");            // mt.__index = mt  → 方法从元表里查
luaL_setfuncs(L, vec2_lib, 0);             // 把 new/__tostring/__add/自定义方法全塞进 mt
lua_pop(L, 1);

// =============================================================================
// A-10. 缓冲区（拼字符串别用 strcat，用这个）
// =============================================================================
luaL_Buffer b;
luaL_buffinit(L, &b);                      // 初始化
luaL_addstring(&b, "abc");                 // 追加字符串
luaL_addlstring(&b, buf, len);             // 追加带长度
luaL_addvalue(&b);                         // 把栈顶字符串追加进去并弹栈
luaL_prepbuffsize(&b, n);                  // 预分配
luaL_pushresult(&b);                       // 结果压栈

// =============================================================================
// A-11. GC / 钩子 / 调试
// =============================================================================
lua_gc(L, LUA_GCCOLLECT);                  // 立刻全量回收
lua_gc(L, LUA_GCCOUNT);                    // 当前占用的 K 字节
lua_gc(L, LUA_GCSTEP, 0);                  // 走一步增量 GC
lua_gc(L, LUA_GCSTOP / LUA_GCRESTART / LUA_GCISRUNNING);
lua_gc(L, LUA_GCGEN, 0, 0);                // 切到分代模式（5.4）

lua_sethook(L, my_hook, LUA_MASKCOUNT, 2000);  // ★你“手动终止脚本”用的就是它：
                                               //   LUA_MASKCOUNT = 每 count 条指令回调一次
                                               //   LUA_MASKCALL/MASKRET/MASKLINE 是其它触发方式
lua_gethook(L) / lua_gethookmask(L) / lua_gethookcount(L);
lua_getstack(L, level, &ar);               // 取调用栈某层
lua_getinfo(L, "nSl", &ar);                // 取函数名/源文件/行号
lua_getlocal(L, &ar, n) / lua_setlocal(L, &ar, n);
lua_getupvalue(L, funcindex, n);           // 取第 n 个 upvalue 并压栈，返回名字
lua_setupvalue(L, funcindex, n);           // 设置第 n 个 upvalue
lua_upvalueid(L, f, n);                    // upvalue 的唯一 id（判共享）
lua_upvaluejoin(L, f1, n1, f2, n2);        // 让两个闭包共享 upvalue

// =============================================================================
// A-12. 其它杂项
// =============================================================================
lua_version(L);                            // ★返回 lua_Number（=504），不是指针
lua_getallocf(L, &ud) / lua_setallocf(L, f, ud);   // 换内存分配器
lua_setwarnf(L, warnf, &ud);               // 设置警告回调
lua_warning(L, "注意", 0);                 // 触发一条警告

// =============================================================================
// A-13. 常用常量
// =============================================================================
// 类型：LUA_TNIL / LUA_TBOOLEAN / LUA_TLIGHTUSERDATA / LUA_TNUMBER / LUA_TSTRING
//       LUA_TTABLE / LUA_TFUNCTION / LUA_TUSERDATA / LUA_TTHREAD / LUA_TNONE
// 状态：LUA_OK / LUA_YIELD / LUA_ERRRUN / LUA_ERRSYNTAX / LUA_ERRMEM / LUA_ERRERR
// 运算：LUA_OPADD / LUA_OPSUB / LUA_OPMUL / LUA_OPDIV / LUA_OPMOD / LUA_OPPOW / LUA_OPUNM / LUA_OPIDIV
// 比较：LUA_OPEQ / LUA_OPLT / LUA_OPLE
// 其它：LUA_MULTRET（返回个数不限）/ LUA_REGISTRYINDEX / LUA_RIDX_GLOBALS / LUA_RIDX_MAINTHREAD
//       LUA_MASKCALL / LUA_MASKRET / LUA_MASKLINE / LUA_MASKCOUNT

// ############################################################################
//  #   第二部分：sol2（C++ 包装层，sol:: 前缀）
//  ############################################################################
// =============================================================================
// B-0. 实测踩过的 4 个坑（先看这个，都是我在你工程里真跑出来的）
// =============================================================================
// 坑 1：t["k"] 拿到的是 table_proxy，**没有 .as<T>()**
//   t["k"].valid()        [OK] 可以
//   t["k"] = 1            [OK] 可以（走 operator=）
//   double d = t["k"];    [OK] 可以（proxy 只对 primitive 有隐式转换）
//   t["k"].as<double>()   [X] 编译错误：类 table_proxy 没有成员 as
//   想要对象：sol::object o = t.get<sol::object>("k");

// 坑 2：把代理隐式转成 sol::table / sol::object 会崩（我实测 0xC0000005）
//   sol::table sim = sv["sim"];        [X] 走 proxy_base::operator T&() → get<T&>() → 访问违例
//   sol::object o = sim["_cfg"];       [X] 同上
//   sol::table sim = sv["sim"].get<sol::table>();   [OK] 显式 get
//   sol::object o = sim.get<sol::object>("_cfg");   [OK]
//   记住：**代理只用来“过一下”，要留就用 .get<T>() 出一份真对象**

// 坑 3：绑定函数的第一参数不能写 lua_State*
//   ps.set_function("f", [](lua_State* L, int x) {...});   [X] 运行时崩（follow/spin 都栽在这）
//   ps.set_function("f", [](sol::this_state ts, int x) { lua_State* L = ts; ... });  [OK]
//   依据：sol.hpp:8110 is_transparent_argument 只认 this_state / this_main_state /
//         this_environment / variadic_args，lua_State* 不在里面

// 坑 4：protected_function 出错**不抛异常**
//   try { f(); } catch (const sol::error& e) { ... }     [X] catch 永远不进
//   sol::protected_function_result r = f();
//   if (!r.valid()) { sol::error e = r; ... }            [OK] 错误在返回值里
//   依据：sol.hpp:8742 default_exception_handler 只 lua_pushlstring 后 return 1，不 throw

// =============================================================================
// B-1. 状态机与标准库
// =============================================================================
sol::state lua;                                     // 状态机（等价 luaL_newstate + 析构时 lua_close）
lua.open_libraries(sol::lib::base, sol::lib::math); // 开库，参数是 sol::lib 枚举（见下）
sol::state_view sv = lua;                           // 只读视图，可从一个已有 lua_State* 构造
sol::state_view sv2(lua.lua_state());               // 从裸 lua_State* 构造
lua_State* L = lua.lua_state();                     // 取裸状态（要调 C API 时用）
sol::table g = lua.globals();                       // 全局表 _G
sol::table t1 = lua.create_table();                 // 新建空表
sol::table t2 = lua.create_table(10, 0);            // 新建表（数组预估 10，哈希预估 0）
sol::table t3 = lua.create_table_with("a", 1, "b", 2);  // 新建并填键值（成对写）

// sol::lib 枚举的全部取值（sol.hpp:7809，按顺序）：
// base / package / coroutine / string / os / math / table / debug / bit32 / io / ffi / jit / utf8 / count
//   ffi、jit 只在 LuaJIT 下有意义；对应 Lua 的 luaL_openlibs 那 10 个库

// 常见写法
lua["x"] = 42;                                      // 写全局 x = 42（proxy 赋值）
sol::object o = lua["x"];                           // [X] 坑 2：别这么转
sol::object o2 = lua.get<sol::object>("x");         // [OK] 取全局
int x = lua["x"];                                   // [OK] primitive 隐式转换没问题

// =============================================================================
// B-2. 跑脚本 / 编译
// =============================================================================
lua.script("return 1 + 1");                         // 执行代码串（出错抛 sol::error）
lua.script_file("a.lua");                           // 执行文件（出错抛 sol::error）
lua.safe_script("...", sol::script_pass_on_error);  // 不抛，返回 protected_function_result
lua.safe_script_file("a.lua", sol::script_pass_on_error);  // 同上，文件版
lua.do_string("return 1", env, "chunkname");        // 在指定环境里执行（返回 pfr）
lua.do_file("a.lua", env);                          // 在指定环境里执行文件
lua.require_file("mod", "./mod.lua");               // 走 require 语义（一般用不到）

sol::load_result lr = lua.load("return 1");         // 只编译不执行（sol.hpp:27776）
sol::load_result lr2 = lua.load_file("a.lua");      // 编译文件（27792）
lr.valid();                                         // 编译成功？
lr.get<sol::error>().what();                        // 编译失败时的错误文本（带 文件:行号）
sol::protected_function f = lr.get<sol::protected_function>();  // 转成函数
sol::set_environment(env, f);                       // 把 f 的 _ENV 换成 sandbox（sol.hpp:26721）
sol::environment e2 = sol::get_environment(f);      // 反向取环境（26726）
// 注意：load_result 是 move-only（拷贝被 delete），别写 auto a = lr; 只能 std::move

// =============================================================================
// B-3. 对象模型（都是“引用”语义，便宜可拷贝；指向 Lua 里的对象）
// =============================================================================
sol::object o;                                      // 任意 Lua 值
o.valid();                                          // 有没有值（nil 也算 valid）
o.get_type();                                       // sol::type::nil/boolean/number/string/table/function/...
o.is<double>();  o.is<std::string>();  o.is<sol::table>();   // 类型判断
o.as<double>();                                     // 取值（类型不对会抛 Lua 错误）
sol::table     t = o.as<sol::table>();              // 转表
sol::function  fn = o.as<sol::function>();          // 转函数（= protected_function，见下）
sol::nil;  sol::lua_nil;                            // 空值常量（sol.hpp:7314/7323）
sol::environment env(lua, sol::create, lua.globals());  // 沙盒环境：空表 + __index 指向 globals
                                                        //   sol::create 就是 sol::new_table{}（7807）
sol::variadic_args va;                              // 变参包（Lua 的 ...）
va.size();  va[0];  va.get<int>(0);                 // 个数 / 第 i 个（注意 va[0] 是 stack_proxy，有 as<>）

// =============================================================================
// B-4. 表读写（table 上最常用的一批）
// =============================================================================
sol::table t = lua.create_table();
t.set("k", 1);                                      // 写（推荐，清晰）
t["k"] = 1;                                         // 写（proxy 赋值，等价）
t.get<sol::object>("k");                            // [OK] 读任意类型
t.get<int>("k");                                    // [OK] 读 int（类型不对抛错）
t.get_or("k", 0);                                   // 不存在时给默认值
sol::table sub = t.get_or_create<sol::table>("sub");// ★取/建子表（不存在就建）
t.contains("k");                                    // 有没有这个键
t.size();                                           // 元素个数（#t）
t.for_each([](sol::object k, sol::object v) { });   // 遍历（sol.hpp:25971，键值都是真 object）
for (auto& kv : t) { kv.first; kv.second; }         // 范围 for（同 for_each）
t.set_function("f", [](int a) { return a * 2; });   // ★挂函数（最常用）
t.set_function("g", sol::overload([](int a){}, [](std::string s){}));  // 重载
t.clear();                                          // 清空

// =============================================================================
// B-5. 调用 / 错误处理
// =============================================================================
sol::protected_function f = lua["f"];               // 取函数（sol::function 默认就是它）
sol::protected_function_result r = f(1, 2);         // 调用（见坑 4：不抛异常）
r.valid();                                          // 成功？
r.status();                                         // sol::call_status::ok/runtime/...
r.get<int>();                                       // 取第 1 个返回值（类型不对抛错）
sol::error e = r;                                   // 失败时取错误
const char* msg = e.what();                         // 错误文本（含 traceback）
f(1, 2).get<int>();                                 // 链式取值

sol::error("msg");                                  // 自己造一个错误对象
throw std::runtime_error("x");                      // 在 sol 绑定的 lambda 里可以 throw
                                                    //   会被 sol 的 trampoline 兜住转成 Lua 错误
                                                    //   但裸 lua_CFunction 里**绝对不行**（C 栈）

// =============================================================================
// B-6. 类型注册（C++ 类给脚本用）
// =============================================================================
struct Vec2 { double x = 0, y = 0; };
lua.new_usertype<Vec2>("Vec2",                      // 注册类型（类名 -> 脚本里 new 的对象）
	sol::constructors<Vec2(), Vec2(double, double)>(),  // 构造函数重载集
	"x", &Vec2::x,                                  // 成员变量（可读写）
	"y", sol::readonly(&Vec2::y),                   // 只读成员（sol::readonly，18004 行）
	"len", sol::property(                          // 属性：读/写各一个函数（17917 行）
		[](const Vec2& v) { return std::sqrt(v.x * v.x + v.y * v.y); },
		[](Vec2& v, double l) { v.x = l; v.y = 0; }),
	sol::meta_function::addition,                   // 元方法：__add
		[](const Vec2& a, const Vec2& b) { return Vec2{ a.x + b.x, a.y + b.y }; },
	sol::meta_function::to_string,                  // 元方法：__tostring
		[](const Vec2& v) { return "Vec2(" + std::to_string(v.x) + ")"; },
	sol::meta_function::equal_to,                   // 元方法：__eq
		[](const Vec2& a, const Vec2& b) { return a.x == b.x && a.y == b.y; });

// sol::meta_function 的 37 个取值（sol.hpp:7983，用 meta_function::xxx 写）：
//   construct index new_index mode call metatable to_string length unary_minus
//   addition subtraction multiplication division modulus power_of concatenation
//   equal_to less_than less_than_or_equal_to garbage_collect floor_division
//   bitwise_left_shift bitwise_right_shift bitwise_not bitwise_and bitwise_or bitwise_xor
//   pairs ipairs next type type_info call_construct storage gc_names
//   static_index static_new_index
//   对应 Lua：__index __newindex __call __tostring __len __unm __add __sub __mul __div
//             __mod __pow __concat __eq __lt __le __gc __idiv __shl __shr __bnot
//             __band __bor __bxor __pairs __ipairs __next __name ...

lua.new_enum("Color", "Red", 1, "Green", 2);        // 枚举（成对写，sol.hpp:25938）
sol::usertype<Vec2> ut = lua["Vec2"];               // 已是注册好的类型表（11359 行起）

// =============================================================================
// B-7. 类型转换工具
// =============================================================================
sol::optional<int> oi = lua["maybe"];               // 可能不存在的值（不存在 -> nullopt）
oi.value_or(0);                                     // 取默认
sol::as_table(vec);                                 // std::vector -> Lua 数组表
sol::nested(vec2d);                                 // 嵌套容器 -> 嵌套表
sol::as_args(tuple);                                // 把 tuple/容器展开成多个参数
sol::as_returns(vec);                               // 返回多个值
sol::make_object(L, 42);                            // C++ -> sol::object（只收 lua_State*，16916 行）
sol::stack::push(L, 42);                            // 直接压栈，返回压了几个（11746 行）
sol::stack::get<int>(L, -1);                        // 从栈上取值（12062 行）
sol::type_of(L, -1);                                // 栈上值的类型（8075 行）
sol::type_name(L, sol::type::table);                // 类型名 -> "table"（8079 行）

// =============================================================================
// B-8. 参数注入（绑定函数能“白拿”的参数，只能这几个）
// =============================================================================
// 依据 sol.hpp:8110 is_transparent_argument：
//   this_state / this_main_state / this_environment / variadic_args
// 位置随意，sol 自动剔除这两个参数，**不计入 Lua 实参**
[](sol::this_state ts) { lua_State* L = ts; }              // 当前 L
[](sol::this_main_state tm) { lua_State* L = tm; }         // 主线程 L（协程下和 this_state 不同）
[](sol::this_environment te) { /* te 里能拿到当前环境 */ }  // 当前 _ENV（可能为空）
[](sol::variadic_args va) { }                              // 变参包

// =============================================================================
// B-9. 三种“代理”对比（这是 sol 最容易踩的地方）
// =============================================================================
// t["k"]          -> table_proxy  ：有 valid() / = / get<T>() / get_or_create<T>() / set()
//                                   [X] 没有 as<T>()，[X] 隐式转 table/object 会崩（坑 1、2）
// va[i] / t[i]    -> stack_proxy  ：有 as<T>() / is<T>() / get<T>() / get_type() / push()
//                                   [OK] 这个可以 as
// sol::object     -> 真对象        ：有 as<T>() / is<T>() / get_type()
//                                   ★ 需要长期持有 / 跨函数传递，一律先落到 sol::object
// 结论：**代理只用来过一下，落地用 .get<sol::object>()**

// =============================================================================
// B-10. 常见配置宏（改这些要重编所有包含 sol.hpp 的 TU）
// =============================================================================
// SOL_ALL_SAFETIES_ON          打开所有安全检查（慢，但错误提示清楚；调绑定期建议开）
// SOL_SAFE_FUNCTION_OBJECTS    sol::function 是否等于 protected_function（默认开，1197 行）
// SOL_EXCEPTIONS               允许 sol 把 C++ 异常转成 Lua 错误（默认开）
// SOL_PROPAGATE_EXCEPTIONS     反过来：让 C++ 异常穿过 Lua 传播回去（默认关，别开）
// SOL_PRINT_ERRORS             出错时往 stderr 打一行（调试用）
// SOL_VERSION                  版本号宏 —— 你这份头文件里是错的（3.2.3 vs 实际 3.3.0），别信

#endif
