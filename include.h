#pragma once

#include <imconfig.h>   // ImGui全局配置开关，最先包含
#include <imgui.h>// ImGui核心UI所有API
#include <textedit/TextEditor.h>//ImGui文本编辑器组件
// ===== 防止Windows.h的min/max宏冲突 =====
#define NOMINMAX
#include "imfilebrowser.h"//ImGui文件浏览器组件
//#include <filedialog/ImGuiFileDialog.h>
//SDL+OpenGL后端头文件
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_opengl3.h>

#include <imstb_rectpack.h>
/*作用：字体图集纹理打包，加载自定义字体时内部自动调用
加载外部 TTF 字体建议带上，避免罕见编译警告。*/
#include <imstb_textedit.h>
/*作用：输入框文本编辑核心逻辑（InputText、多行输入框）
项目里有文字输入框就保留；纯展示文字面板可省略。*/
#include <imstb_truetype.h>
/*作用：解析 TTF 字体文件（AddFontFromFileTTF 底层依赖它）
如果你要用自定义中文字体，必须包含；只用默认英文内置字体可以不写。*/
//#include "Imgui/imgui_internal.h"
/*面是 ImGui内部私有 API，不是对外稳定接口；
B 站课程大概率是做高级自定义控件、改底层渲染才引入；
普通 UI 绘制（窗口、按钮、文字、输入框）完全不需要，包含后容易出现版本兼容、未定义行为，新手直接删掉。*/
#include <imgui_stdlib.h>

#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_OpenGL.h>
#include "gl_Tools/stb_image/stb_image.h"

#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <gtc/type_ptr.hpp>

#include "sdl_Tools/filecontroller.h"
#include "sdl_Tools/fpsgetter.h"

#include "gl_Tools/glclass.h"
#include "nlohmann/json.hpp"
#include <iomanip>   // std::setw 需要这个头文件
using json = nlohmann::json;

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}
#include "sol/sol.hpp"


#include <cstddef>
#if defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#elif defined(__linux__)
#include <fstream>
#include <string>
#endif

#include <shared_mutex>
inline std::shared_mutex map_mtx;
#define MAPRLOCK() std::shared_lock<std::shared_mutex> lock_mr(map_mtx);
#define MAPRUNLOCK() lock_mr.unlock();
#define MAPRISUNLOCKED() if (lock_mr.owns_lock()) { lock_mr.unlock(); }
#define MAPWLOCK() std::unique_lock<std::shared_mutex> lock_mw(map_mtx);
#define MAPWUNLOCK() lock_mw.unlock();
#define MAPWISUNLOCKED() if (lock_mw.owns_lock()) { lock_mw.unlock(); }
inline std::shared_mutex ari_mtx;
#define ARIRLOCK() std::shared_lock<std::shared_mutex> lock_ar(ari_mtx);
#define ARIRUNLOCK() lock_ar.unlock();
#define ARIRISUNLOCKED() if (lock_ar.owns_lock()) { lock_ar.unlock(); }
#define ARIWLOCK() std::unique_lock<std::shared_mutex> lock_aw(ari_mtx);
#define ARIWUNLOCK() lock_aw.unlock();
#define ARIWISUNLOCKED() if (lock_aw.owns_lock()) { lock_aw.unlock(); }
inline std::mutex th_mutex;
#define THLOCK() std::unique_lock<std::mutex> lock_th(th_mutex);
#define THUNLOCK() lock_th.unlock();
#define THISUNLOCKED() if (lock_th.owns_lock()) { lock_th.unlock(); }
inline std::mutex lua_mtx;
#define LUATHLOCK() std::unique_lock<std::mutex> lock_lua(lua_mtx);
#define LUATHUNLOCK() lock_lua.unlock();
#define LUATHISUNLOCKED() if (lock_lua.owns_lock()) { lock_lua.unlock(); }

#include "clipper2/clipper.h"//多边形拼接

inline const float feps = 1e-6;
inline const double deps = 1e-8;
#define FEPS feps
#define DEPS deps
inline bool IsSameFloat(float f1, float f2) {
	if (fabs(f1 - f2) < FEPS)return true;
	return false;
}
inline bool IsSameDouble(double d1, double d2) {
	if (fabs(d1 - d2) < DEPS)return true;
	return false;
}
inline bool IsSameVec2(glm::vec2 v1, glm::vec2 v2) {
	if (fabs(v1.x - v2.x) < FEPS && fabs(v1.y - v2.y) < FEPS)return true;
	return false;
}

#define outi(a) std::cout<<a<<"\n";
#define outt(a) std::cout<<UTG(a)<<"\n";

// 返回：当前进程【私有内存大小】，单位 Byte
inline size_t GetProcessPrivateMemoryBytes() {
#if defined(_WIN32)
	// Windows: PSAPI 获取私有使用内存
	PROCESS_MEMORY_COUNTERS_EX pmc{};
	if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)))
	{
		return static_cast<size_t>(pmc.PrivateUsage);
	}
	return 0;

#elif defined(__linux__)
	// Linux: 读取 /proc/self/statm 第4项 = 私有内存(页)，一页=4096字节
	std::ifstream file("/proc/self/statm");
	if (!file.is_open()) return 0;
	size_t total, resident, shared, priv;
	file >> total >> resident >> shared >> priv;
	return priv * 4096ULL;

#else
	// 其他平台返回0
	return 0;
#endif
}
inline double GetProcessMemoryMB() {
	size_t bytes = GetProcessPrivateMemoryBytes();
	return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

struct FuncWins {
	SDL_FRect DRAW = {};//渲染区
	SDL_FRect CHOICE = {};//功能选择区
	SDL_FRect MSGS = {};//信息统计显示区
	SDL_FRect EDITOR = {};//文本编辑区
	SDL_FRect FILEMANAGER = {};//文件管理器

	SDL_FRect NAMESETTER = {};//文件命名框
	SDL_FRect FILESAVER = {};//文件保存判断框

	SDL_FRect PROJCHOICE = {};//项目管理器窗口尺寸

	SDL_FRect SETTINGS = {};//设置面板

	FuncWins() {}
	FuncWins(int winw, int winh) {//仅做桌面（宽>高）版
		//渲染区占2/3，功能与信息统计区在渲染区下，文本编辑区在渲染区右
		DRAW = { 0,0,(float)winw / 3 * 2,(float)winh / 3 * 2 };
		CHOICE = { DRAW.x,DRAW.y + DRAW.h,DRAW.w / 2,winh - DRAW.h };
		MSGS = { DRAW.x + DRAW.w / 2,CHOICE.y,DRAW.w / 2,CHOICE.h };
		EDITOR = { DRAW.x + DRAW.w,DRAW.y,winw - DRAW.w,(float)winh };
		FILEMANAGER = { DRAW.x + DRAW.w / 2,DRAW.y,DRAW.w / 4 ,CHOICE.h };

		NAMESETTER = { (float)(winw - 280) / 2,(float)(winh - 160) / 2,280,170 };
		FILESAVER = { (float)(winw - 280) / 2,(float)(winh - 120) / 2,280,120 };

		if (PROJCHOICE.w == 0)PROJCHOICE = { 0,0,(float)winw,(float)winh };

		SETTINGS = { (float)(winw - winw / 4 * 3) / 2,(float)(winh - winh / 4 * 3) / 2,(float)winw / 4 * 3,(float)winh / 4 * 3 };
	}
	void FlashSize(int winw, int winh) {
		DRAW = { 0,0,(float)winw / 3 * 2,(float)winh / 3 * 2 };
		CHOICE = { DRAW.x,DRAW.y + DRAW.h,DRAW.w / 2,winh - DRAW.h };
		MSGS = { DRAW.x + DRAW.w / 2,CHOICE.y,DRAW.w / 2,CHOICE.h };
		EDITOR = { DRAW.x + DRAW.w,DRAW.y,winw - DRAW.w,(float)winh };
		FILEMANAGER = { DRAW.x + DRAW.w / 2,DRAW.y,DRAW.w / 4 ,CHOICE.h };

		NAMESETTER = { (float)(winw - 280) / 2,(float)(winh - 160) / 2,280,170 };
		FILESAVER = { (float)(winw - 280) / 2,(float)(winh - 120) / 2,280,120 };

		if (PROJCHOICE.w == 0)PROJCHOICE = { 0,0,(float)winw,(float)winh };

		SETTINGS = { (float)(winw - winw / 4 * 3) / 2,(float)(winh - winh / 4 * 3) / 2,(float)winw / 4 * 3,(float)winh / 4 * 3 };
	}
}; 
inline FuncWins wins;
struct FuncPens { 
	std::string name = {};
	int flag = 0;
	int uif = 0;
	struct Sav {
		bool bSav = false;
		int iSav = 0;
		float fSav = 0;
		glm::vec3 vSav_down = {};
		glm::vec3 vSav_motion = {};
		glm::vec3 vSav_up = {};
		void clear() {
			bSav = false;
			iSav = 0;
			fSav = 0;
			vSav_down = {};
			vSav_motion = {};
			vSav_up = {};
		}
	};
	Sav sav = {};
};

using TimePoint = std::chrono::system_clock::time_point;//std::chrono::system_clock：系统墙上时钟，对应现实世界时间（适合日志时间戳）
using SteadyTimePoint = std::chrono::steady_clock::time_point;//std::chrono::steady_clock：单调递增时钟，不会被系统时间修改（调时间、夏令时不会跳变），适合算时间间隔、计时器

#define M_PI 3.1415926535
// 从a转到b的带符号夹角，返回弧度 [-π, π]
inline double GetSignedAngle(const glm::dvec2& a, const glm::dvec2& b) {
	double dot = a.x * b.x + a.y * b.y;
	double cross = a.x * b.y - a.y * b.x;
	return atan2(cross, dot);
}
// 无符号最小夹角 [0, π]
inline bool GetUnsignedAngle(const glm::dvec2& a, const glm::dvec2& b, double& ang, bool up180 = false) {
	double dot = a.x * b.x + a.y * b.y;
	double lenA = glm::length(a);
	double lenB = glm::length(b);
	if (IsSameDouble(lenA * lenB, 0))return false;
	double k = dot / (lenA * lenB);
	// 高精度钳位，防止浮点误差跑出[-1,1]
	if (k > 1.0) k = 1.0;
	if (k < -1.0) k = -1.0;
	ang = acos(k);
	if (up180)ang = 2 * M_PI - ang;
	return true;
}
// 弧度转角度
inline double Rad2Deg(double rad) {
	return rad * 180.0 / M_PI;
}


//把时间点转成数字
// 时间点 → int64（毫秒）
inline int64_t TimePointToMs(const std::chrono::system_clock::time_point& tp) {
	auto dur = tp.time_since_epoch();
	return std::chrono::duration_cast<std::chrono::milliseconds>(dur).count();
}
// int64毫秒 → 恢复时间点
inline std::chrono::system_clock::time_point MsToTimePoint(int64_t ms) {
	return std::chrono::system_clock::time_point(std::chrono::milliseconds(ms));
}

inline std::string TimePointToString(const std::chrono::system_clock::time_point& tp) {
	std::time_t t = std::chrono::system_clock::to_time_t(tp);
	std::tm tm_val{};
#if defined(_WIN32) || defined(_WIN64)
	// Windows: localtime_s( 输出tm*, time_t* )
	localtime_s(&tm_val, &t);
#else
	// Linux/macOS: localtime_r( time_t*, 输出tm* )
	localtime_r(&t, &tm_val);
#endif
	char buf[32];
	strftime(buf, sizeof(buf), "%Y.%m.%d %H:%M:%S", &tm_val);
	return std::string(buf);
}
inline std::string TimePointToString_NY(const std::chrono::system_clock::time_point& tp) {
	std::time_t t = std::chrono::system_clock::to_time_t(tp);
	std::tm tm_val{};
#if defined(_WIN32) || defined(_WIN64)
	// Windows: localtime_s( 输出tm*, time_t* )
	localtime_s(&tm_val, &t);
#else
	// Linux/macOS: localtime_r( time_t*, 输出tm* )
	localtime_r(&t, &tm_val);
#endif
	char buf[32];
	strftime(buf, sizeof(buf), "%H:%M:%S", &tm_val);
	return std::string(buf);
}

//file_time_type -> "yyyy-MM-dd HH:mm:ss"
inline std::string FileTimeToString(std::filesystem::file_time_type ft) {
	try {
		// 获取从file_clock纪元开始的tick计数（Windows下1tick=100纳秒）
		auto count = ft.time_since_epoch().count();

		// Windows：文件时间起点1601-01-01，Unix起点1970-01-01
		// 1秒 = 10000000 个100ns tick
		// 两个纪元相差：11644473600 秒
		int64_t unix_second = count / 10000000LL - 11644473600LL;

		if (unix_second < 0) return "无效时间";

		std::time_t t = static_cast<std::time_t>(unix_second);
		std::tm tm_buf{};
		auto ret = localtime_s(&tm_buf, &t);
		if (ret != 0) return "无效时间";

		std::ostringstream oss;
		oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
		return oss.str();
	}
	catch (...) {
		return "无效时间";
	}
}

inline static void HelpMarker(const char* desc) {
	ImGui::TextDisabled("(?)");
	if (ImGui::BeginItemTooltip())
	{
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

inline bool equalPos(const glm::vec2& pos1, const glm::vec2& pos2) {
	if (fabs(pos1.x - pos2.x) < 0.001 && fabs(pos1.y - pos2.y) < 0.001)return true;
	else return false;
	// 欧式距离版本（两点之间距离小于阈值）计算两点直线距离
	//float dist = glm::distance(pos1, pos2);
	//return dist < 0.001f;
}
inline bool inPos(const glm::vec2& poslt, const glm::vec2& posrd, const glm::vec2& pos) {
	if (pos.x > poslt.x && pos.y > poslt.y && pos.x < posrd.x && pos.y < posrd.y)return true;
	else return false;
}
inline bool IsContact(float x1, float z1, float w1, float h1,
			   float x2, float z2, float w2, float h2) {
	float dx = fabs((x1 + w1 / 2) - (x2 + w2 / 2));
	float dz = fabs((z1 + h1 / 2) - (z2 + h2 / 2));
	return dx <= (w1 + w2) / 2 && dz <= (h1 + h2) / 2;
}
inline bool IsContact_meet(float x1, float z1, float w1, float h1,
	float x2, float z2, float w2, float h2) {
	float dx = fabs((x1 + w1 / 2) - (x2 + w2 / 2));
	float dz = fabs((z1 + h1 / 2) - (z2 + h2 / 2));
	return dx < (w1 + w2) / 2 && dz < (h1 + h2) / 2;
}

inline glm::vec2 getVec(const glm::vec2 p1, const glm::vec2 p2) {
	return { p1.x - p2.x,p1.y - p2.y };
}
inline glm::vec2 vecAdd(const glm::vec2 v1, const  glm::vec2 v2) {//向量加
	return v1 + v2;
}
inline glm::vec2 vecDel(const glm::vec2 v1, const glm::vec2 v2) {//向量减
	return v1 - v2;
}
inline float vecDot(const glm::vec2& v1, const glm::vec2& v2) {//向量点乘
	return v1.x * v2.x + v1.y * v2.y;
}
inline float vecLen(const glm::vec2& v) {//向量模
	return hypot(v.x, v.y);
}
inline float vecCross(const glm::vec2& v1, const glm::vec2& v2) {//判断向量2在向量1的左边（返回值>0）还是右边（返回值<0） 使用的是y指向屏幕里的x/z平面
	return v1.x * v2.y - v1.y * v2.x;
}
inline double cosAngle(glm::vec2 vec1, glm::vec2 vec2) {
	double Hypot = hypot(vec1.x, vec1.y) * hypot(vec2.x, vec2.y);
	if (IsSameDouble(Hypot, 0))return 0;
	return (vec1.x * vec2.x + vec1.y * vec2.y) / Hypot;
}
inline double sinAngle(glm::vec2 vec1, glm::vec2 vec2) {
	double cross = vecCross(vec1, vec2);
	double len1 = glm::length(vec1);
	double len2 = glm::length(vec2);
	if (IsSameDouble(len1, 0) || IsSameDouble(len2, 0))return 0.0;
	return cross / (len1 * len2);
}
inline double distPointToVec(glm::vec2 P, glm::vec2 A, glm::vec2 B) {
	glm::vec2 ab = B - A, ap = P - A;
	double len2 = (double)ab.x * ab.x + (double)ab.y * ab.y;
	if (len2 < 1e-12) return glm::length(P - A);           // 退化段
	double t = ((double)ap.x * ab.x + (double)ap.y * ab.y) / len2;
	t = std::max(0.0, std::min(1.0, t));                    // 夹到线段范围内
	glm::vec2 proj = A + (float)t * ab;
	return glm::length(P - proj);
}
inline bool testPointSideLine(glm::vec2 P, glm::vec2 A, glm::vec2 B) {
	glm::vec2 v1 = A - B;
	glm::vec2 v2 = P - B;
	glm::vec2 v3 = B - A;
	glm::vec2 v4 = P - A;
	double ang1 = 0;
	GetUnsignedAngle(v1, v2, ang1);
	double ang2 = 0;
	GetUnsignedAngle(v1, v2, ang2);
	if (ang1 > M_PI / 2 || ang2 > M_PI / 2)return false;
	return true;
}
inline bool InQuad(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, glm::vec2 p3, glm::vec2 pos) {
	//p0,p1,p2,p3分别是四边形的四个顶点按顺序排列（顺时针/逆时针），通过计算二维叉乘判断四个值是否同号
	glm::vec2 v1 = p1 - p0;
	glm::vec2 v2 = p2 - p1;
	glm::vec2 v3 = p3 - p2;
	glm::vec2 v4 = p0 - p3;

	glm::vec2 pv1 = pos - p0;
	glm::vec2 pv2 = pos - p1;
	glm::vec2 pv3 = pos - p2;
	glm::vec2 pv4 = pos - p3;

	float ans[4] = {};
	ans[0] = vecCross(v1, pv1);
	ans[1] = vecCross(v2, pv2);
	ans[2] = vecCross(v3, pv3);
	ans[3] = vecCross(v4, pv4);

	return (ans[0] >= 0 && ans[1] >= 0 && ans[2] >= 0 && ans[3] >= 0 || ans[0] <= 0 && ans[1] <= 0 && ans[2] <= 0 && ans[3] <= 0);
}
inline bool InPoly(std::vector<glm::vec2>poss, glm::vec2 pos) {//判断点是否在多边形内部，参数数组为闭环顶点集
	std::vector<glm::vec2>vecs = {};
	for (int i = 0; i < poss.size() - 1; ++i) vecs.push_back(poss[i + 1] - poss[i]);

	std::vector<glm::vec2>pvecs = {};
	for (int i = 0; i < poss.size() - 1; ++i) pvecs.push_back(pos - poss[i]);

	int left = 0, right = 0;
	for (int i = 0; i < pvecs.size(); ++i) {
		float cross = vecCross(vecs[i], pvecs[i]);
		if (cross >= 0)right++;
		else if (cross <= 0)left++;
	}

	return (left == pvecs.size() || right == pvecs.size());
}
inline bool GetVecsPos(const glm::vec2 a0, const glm::vec2 v0, const glm::vec2 a1, const glm::vec2 v1, glm::vec2& pos) {
	//输入：射线/直线的起点+方向向量 和 最终的交点坐标位置
	float den = vecCross(v0, v1);
	if (fabs(den) < FEPS)return false;
	float t = vecCross(a1 - a0, v1) / den;
	pos = a0 + t * v0;
	return true;
}
inline bool GetLinesPos(const glm::vec2 p0, const glm::vec2 p1, const glm::vec2 p2, const glm::vec2 p3, glm::vec2& pos) {
	glm::vec2 v1 = getVec(p1, p0);
	glm::vec2 v2 = getVec(p3, p2);
	float den = vecCross(v1, v2);
	if (fabs(den) < FEPS)return false;
	float t = vecCross(p2 - p0, v1) / den;
	float s = vecCross(p2 - p0, v2) / den;
	// t,s 在0~1之间才是线段内交点
	if (t >= 0.f - FEPS && t <= 1.f + FEPS && s >= 0.f - FEPS && s <= 1.f + FEPS) {
		pos = p0 + t * v1;
		return true;
	}
	return false;
}
//这个方法不知道还有没有用处
inline bool GetVecToLinePos(const glm::vec2 p0, const glm::vec2 vec1, const glm::vec2 p2, const glm::vec2 vec2, glm::vec2& pos) {
	float den = vecCross(vec1, vec2);
	if (fabs(den) < FEPS)return false;
	float t = vecCross(p2 - p0, vec1) / den;
	// t 在0~1之间才是线段内交点
	if (t >= 0.f - FEPS && t <= 1.f + FEPS) {
		pos = p0 + t * vec1;
		return true;
	}
	return false;
}
inline bool testLinesPos(const glm::vec2 p0, const glm::vec2 p1, const glm::vec2 p2, const glm::vec2 p3) {
	glm::vec2 v1 = getVec(p1, p0);
	glm::vec2 v2 = getVec(p3, p2);
	float den = vecCross(v1, v2);
	if (fabs(den) < FEPS)return false;
	float t = vecCross(p2 - p0, v1) / den;
	float s = vecCross(p2 - p0, v2) / den;
	// t,s 在0~1之间才是线段内交点
	if (t > FEPS && t < 1 - FEPS && s > 0.f - FEPS && s < 1.f + FEPS) return true;
	return false;
}


inline glm::vec2 getPolygonCenter(std::vector<glm::vec2>& poss) {
	if (poss.size() < 3)return { 0,0 };
	std::vector<glm::vec2> post = poss;
	post.emplace_back(poss[0]);
	float Ap = 0;//多边形带符号面积
	float Cx = 0;//重心x
	float Cy = 0;//重心y
	for (int i = 0; i < poss.size() - 1; ++i) {
		float cross = vecCross(poss[i], poss[i + 1]);
		Ap += cross;
		Cx += (poss[i].x + poss[i + 1].x) * cross;
		Cy += (poss[i].y + poss[i + 1].y) * cross;
	}
	Ap /= 2;
	if (IsSameFloat(Ap, 0))return { 0,0 };
	Cx /= Ap * 6;
	Cy /= Ap * 6;
	return { Cx,Cy };
}
inline const double SCALE = 1000.0;
// 转换函数
inline Clipper2Lib::Path64 glmPathToClipper(const std::vector<glm::vec2>& glmPath) {
	Clipper2Lib::Path64 out;
	out.reserve(glmPath.size());
	for (const auto& v : glmPath)
		out.emplace_back(Clipper2Lib::Point64(
			std::llround((double)v.x * SCALE),        // 原来是 static_cast，截断会漂 0.001
			std::llround((double)v.y * SCALE)));
	return out;
}
inline std::vector<glm::vec2> ClipperPathToglm(const Clipper2Lib::Path64& path64) {
	std::vector<glm::vec2> res;
	res.reserve(path64.size());
	for (auto& p : path64) {
		res.emplace_back(
			static_cast<float>(p.x / SCALE),
			static_cast<float>(p.y / SCALE)
		);
	}
	return res;
}


inline bool testMapUseAri(const int mapflag, const std::vector<int> ariflag) {
	for (int i = 0; i < ariflag.size(); ++i) {
		if (ariflag[i] == mapflag)return true;
	}
	return false;
}


struct LOGS {
	struct Monomer {
		std::string log = "";
		int64_t time = 0;
	};
	std::vector<Monomer>Remind = { };//提示信息/编译日志
	bool addnew_rem = false;
	bool nclicked_rem = false;//点击一次
	std::vector<Monomer>Log = {};//脚本运行输出
	bool addnew_log = false;
	bool nclicked_log = false;//点击一次

	std::mutex logs_mutex;

	// 添加日志
	void AddLog(const std::string& msg);
	void AddRemind(const std::string& msg);

	void ClearLog() {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		Log.clear();
		addnew_log = false;
	}
	void ClearRemind() {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		Remind.clear();
		addnew_rem = false;
	}

	std::string GetRemind(int mask, bool alltime = false) {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		if (Remind[mask].time == 0) return "    " + Remind[mask].log;
		else if (alltime) return TimePointToString(MsToTimePoint(Remind[mask].time)) + ":" + Remind[mask].log;
		else return TimePointToString_NY(MsToTimePoint(Remind[mask].time)) + ":" + Remind[mask].log;
	}
	std::string GetLog(int mask, bool alltime = false) {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		if (Log[mask].time == 0) return "    " + Log[mask].log;
		if (alltime) return TimePointToString(MsToTimePoint(Log[mask].time)) + ":" + Log[mask].log;
		else return TimePointToString_NY(MsToTimePoint(Log[mask].time)) + ":" + Log[mask].log;
	}

	int GetRemindSize() {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		return Remind.size();
	}
	int GetLogSize() {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		return Log.size();
	}

	void SaveRemind(std::string path) {
		std::unique_lock<std::mutex> lock_th(logs_mutex);
		if (Remind.empty())return;
		lock_th.unlock();
		std::ofstream ofs(path + "logs.log");
		if (ofs.is_open()) {
			for (int i = 0; i < Remind.size(); ++i) {
				if (i == 0)ofs << GetRemind(i, true) << "\n";
				else ofs << GetRemind(i) << "\n";
			}
			ofs.close();
			AddRemind("运行日志已导出至：" + path + "logs.log");
			std::string p = path;
			p.pop_back();
			std::filesystem::last_write_time(p, std::filesystem::file_time_type::clock::now());
		}
		else AddRemind("运行日志保存文件打开/创建失败：" + path + "logs.log");
	}
};
extern LOGS* logs;

struct MapMod {
	struct MapKind {
		std::string kindname = "";
		std::string explain = {};
		int mask = 0;
		bool IsScript = false;
		std::string scriptPath = {};
	};
	std::vector<MapKind>kinds = { 
		{"正方形网格","由正方形网格构成的地图，使用一维数组存储网格数据",1,false},
		{"等轴测网格","斜45度等轴测/菱形网格构成的地图，使用一维数组存储网格数据",2,false},
		{"六边形平顶网格","使用一维数组存储网格数据",3,false},
		{"六边形尖顶网格","使用一维数组存储网格数据",4,false},
		{"导航图","由节点和路径线组成的地图，使用邻接表存储路径信息",5,false},
		{"导航网格","不规则图形地图，使用邻接表存储面片信息",6,false}
};
	int kin = 1;

	struct CreateKind {
		std::string createname = "";
		int mask = 0;
	};
	std::vector<CreateKind>creater = { {"随机",1},{"自定义",2} };
	int cre = 1;

	std::vector<FuncPens>* pens;
	int pen = 0;

	void setpens(std::vector<FuncPens>&p) { pens = &p; }

	void writeIn(std::string name, std::string explain, std::string scriptPath) {
		for (int i = 0; i < kinds.size(); ++i) {
			if (kinds[i].kindname == name) {
				if (kinds[i].IsScript && kinds[i].scriptPath == scriptPath) {
					kinds[i].kindname = name;
					kinds[i].explain = explain;
					return;
				}
				else {
					if (logs)logs->AddRemind("不支持修改内置地图的信息");
				}
				return;
			}
		}
		MapKind mk = {};
		mk.kindname = name;
		mk.explain = explain;
		mk.scriptPath = scriptPath;
		mk.IsScript = true;
		int newmask = 0;
		for (int i = 0; i < kinds.size(); ++i) {
			if (newmask <= kinds[i].mask)newmask = kinds[i].mask + 1;
		}
		mk.mask = newmask;
		kinds.emplace_back(mk);
	}
	int delAMap(std::string name) {
		int deled = 0;
		int place = 0;
		for (int i = 0; i < kinds.size(); ++i) {
			if (kinds[i].kindname == name) {
				if (kinds[i].IsScript) {
					deled = kinds[i].mask;
					place = i;
					kinds.erase(kinds.begin() + i);
					break;
				}
				else {
					if (logs)logs->AddRemind("不支持删除内置地图的信息");
				}
			}
		}
		if (deled) { for (int i = place; i < kinds.size(); ++i) kinds[i].mask--; }
		return deled;
	}

	void set(json& j) {
		kinds.clear();
		for (int i = 0; i < j["kinds"].size(); ++i) {
			MapKind obj;
			obj.kindname = j["kinds"][i]["kindname"].get<std::string>();
			obj.explain = j["kinds"][i]["explain"].get<std::string>();
			obj.mask = j["kinds"][i]["mask"].get<int>();
			obj.IsScript = j["kinds"][i]["IsScript"].get<bool>();
			obj.scriptPath = j["kinds"][i]["scriptPath"].get<std::string>();
			kinds.push_back(obj);
		}
		creater.clear();
		for (int i = 0; i < j["creater"].size(); ++i) {
			CreateKind obj;
			obj.createname = j["creater"][i]["createname"].get<std::string>();
			obj.mask = j["creater"][i]["mask"].get<int>();
			creater.push_back(obj);
		}
	}
	void get(json& j) {
		json arr_kinds = json::array();
		for (auto& item : kinds) {
			arr_kinds.push_back({ {"kindname", item.kindname},{"explain", item.explain}, {"mask", item.mask},{"IsScript", item.IsScript}, {"scriptPath", item.scriptPath} });
		}
		j["kinds"] = arr_kinds;

		json arr_creater = json::array();
		for (auto& item : creater) {
			arr_creater.push_back({ {"createname", item.createname}, {"mask", item.mask} });
		}
		j["creater"] = arr_creater;

		j["cre"] = cre;
	}
};

struct AlgorithmMod {
	struct AtKind {
		std::string name = "";
		std::string explain = {};
		int mask = 0;
		std::vector<int>maps = {};
		bool IsScript = false;
		std::string scriptPath = {};
	};
	std::vector<AtKind>ats = {
		{"BFS_2D_Arr1D","广度优先搜索\n搜索步数最少的路径，不适用有代价网格\n适配正交四边形网格、六边形网格与等轴测地图，需地图结构为一维数组",1,{1,2,3,4},false},
		{"Dijkstra_2D_Arr1D","迪杰斯特拉\nBFS加权版，可以找到代价最小路径\n适配正交四边形网格、六边形网格与等轴测地图，需地图结构为一维数组",2,{1,2,3,4},false},
		{"A*_2D_Arr1D","A*\nDijkstra加启发，可以优先向目标方向搜索\n适配正交四边形、六边形网格和等轴测地图，需地图结构为一维数组",3,{1,2,3,4},false},
		{"A*_2D_Graph","A*\n适配导航图，需地图结构为邻接表",4,{5}},
		{"A*AndFunnel_2D_Navmesh","A*搜索代价最小的面片路径+漏斗算法获得实际最短节点路径\n先通过A*搜索最短面片距离，再通过漏斗算法获取最短路径\n适配导航网格，需地图结构为邻接表",5,{6},false},
		{"JPS_2D_Arr1D","JPS跳点搜索，A*后继节点生成部分的专项优化寻路算法\n适配正交四边形与等轴测地图，需网格等价，需地图结构为一维数组",6,{1,2},false},

		{"HPA*_2D_Arr1D","HPA*分层寻路\n把地图切成簇，簇内预计算入口代价、簇间跑高层A*，减少大图上的搜索量\n适配正交四边形、六边形网格与等轴测地图，需地图结构为一维数组",7,{1,2,3,4},false},
		{"LazyTheta*_2D_Arr1D","Lazy Theta*\n出堆时才做视线检测，允许父节点跨过相邻格直连，路径可走任意角度\n适配正交四边形、六边形网格与等轴测地图，需地图结构为一维数组",8,{1,2,3,4},false},
		{"D*Lite_2D_Arr1D","D* Lite\n从终点往起点算并保留 g/rhs，地图改动后只更新受影响部分，适合动态地图\n适配正交四边形、六边形网格与等轴测地图，需地图结构为一维数组",9,{1,2,3,4},false},
		{"FlowField_2D_Arr1D","流场寻路\n从终点积分出全图代价场再给每格算流向，一次计算可供多个单位共用目标\n适配正交四边形、六边形网格与等轴测地图，需地图结构为一维数组",10,{1,2,3,4},false}
	};
	int atmask = 0;

	void writeIn(std::string name, std::string explain, std::vector<int>maps, std::string scriptPath) {
		for (int i = 0; i < ats.size(); ++i) {
			if (ats[i].name == name) {
				if (ats[i].IsScript && ats[i].scriptPath == scriptPath) {
					ats[i].name = name;
					ats[i].explain = explain;
					ats[i].maps = maps;
					return;
				}
				else {
					if (logs)logs->AddRemind("不支持修改内置算法的信息");
				}
				return;
			}
		}
		AtKind ak = {};
		ak.name = name;
		ak.explain = explain;
		ak.maps = maps;
		ak.scriptPath = scriptPath;
		ak.IsScript = true;
		int newmask = 0;
		for (int i = 0; i < ats.size(); ++i) {
			if (newmask <= ats[i].mask)newmask = ats[i].mask + 1;
		}
		ak.mask = newmask;
		ats.emplace_back(ak);
	}	
	int delAAlg(std::string name) {
		int deled = false;
		int place = 0;
		for (int i = 0; i < ats.size(); ++i) {
			if (ats[i].name == name) {
				if (ats[i].IsScript) {
					deled = ats[i].mask;
					place = i;
					ats.erase(ats.begin() + i);
					break;
				}
				else {
					if (logs)logs->AddRemind("不支持删除内置算法的信息");
				}
			}
		}
		if (deled) { for (int i = place; i < ats.size(); ++i)ats[i].mask--; }
		return deled;
	}

	void set(json& j) {
		ats.clear();
		for (int i = 0; i < j["ats"].size(); ++i) {
			AtKind obj;
			obj.name = j["ats"][i]["name"].get<std::string>();
			obj.explain = j["ats"][i]["explain"].get<std::string>();
			obj.mask = j["ats"][i]["mask"].get<int>();
			for (int n = 0; n < j["ats"][i]["maps"].size(); ++n)obj.maps.push_back(j["ats"][i]["maps"][n]);
			obj.IsScript = j["ats"][i]["IsScript"].get<bool>();
			obj.scriptPath = j["ats"][i]["scriptPath"].get<std::string>();
			ats.push_back(obj);
		}
	}
	void get(json& j) {
		json arr_kinds = json::array();
		for (auto& item : ats) {
			nlohmann::json array = nlohmann::json::array();
			for (int n = 0; n < item.maps.size(); ++n)array.push_back(item.maps[n]);
			arr_kinds.push_back({ {"name", item.name},{"explain", item.explain}, {"mask", item.mask},
				{"maps", array}, {"IsScript", item.IsScript}, {"scriptPath", item.scriptPath} });
		}
		j["ats"] = arr_kinds;
	}
};

struct VectoAlg {
	std::string name = {};//信息名
	double value = 0.0f;//信息值
	bool sameline = false;//是否在与上一条信息在同一行绘制
	int savedigit = 2;//小数点后保留位数
};

struct RunMsgs {
	//寻路状态参数_
	std::atomic<int> findmod{ 0 };//寻路状态_0未开始 1寻路中 2寻路结束
	std::atomic<bool> getend{ true };//寻路结果

	//时间参数
	std::atomic<bool> timeseted{ false };//是否开始计时
	std::atomic<std::chrono::system_clock::time_point> start_tp; //打印开始时间
	std::string timet = {};
	std::atomic<SteadyTimePoint> coming = {};//线程开始时间
	std::atomic<double> sectime = 0.0f;//线程用总耗时

	//算法信息
	std::vector<VectoAlg>algmsg = {};

	void SetAriTime() {
		coming = std::chrono::steady_clock::now(); 
		start_tp = std::chrono::system_clock::now();
		timet = TimePointToString(start_tp.load());
	}
	void GetAriTime() {
		auto delta = std::chrono::steady_clock::now() - coming.load();
		sectime = std::chrono::duration<double, std::milli>(delta).count();
	}

	void setAlgmsg(std::vector<VectoAlg>am) {
		algmsg.clear();
		algmsg = am;
	}

	void clear() {
		findmod = 0;
		getend = false;

		timeseted = false;
		sectime = 0.0f;

		algmsg.clear();
	}
};


// 文档数据结构，一个标签对应一条
struct EditorTab {
	TextEditor editor;
	std::string name = "";//文件名称
	std::string path = "";//文件路径
	int mod = 0;//文件获取属性 1 导入  2 新建
	std::string lang = "";//文件类型
	bool isModified = false;//是否改动，用来提示保存
	bool isLua = false;//是否是Lua脚本
};

struct CodeEditMsgs {
	std::string projectSavPath = "./projects/";//项目保存地址
	bool save = false;//保存
	bool close = false;//关闭
	bool load = false;//导入
	bool savToCPP = false;//导出为C++文件

	bool Createnew = false;//是否新建文件
	std::string Createkind = "";//新建文件类型
};

class CodeEditor {
public:
	std::vector<EditorTab>tabs = {};
	int actTab = -1;
	CodeEditMsgs editmsgs = {};
	std::string inputname = "";
	int filegetmod = 1;//1导入文本 2导入地图
	ImGui::FileBrowser filegetter{
		ImGuiFileBrowserFlags_SkipItemsCausingError | ImGuiFileBrowserFlags_EditPathString,//跳过会引发错误的目录项 + 允许编辑路径字符串
		editmsgs.projectSavPath
	};//文件浏览器

	void add(std::string kind, std::string name);
	void load(std::string path);

	void save();
	void saveall();

	std::string erase();

	void setEditor(json& j);
	void getEditor(json& j);
	void clear();

	void setFilepath(std::string path);
	std::string getTabpath();

	bool testSameFilename(std::string name) {
		for (int i = 0; i < tabs.size(); ++i) {
			if (tabs[i].name == name && tabs[i].lang == editmsgs.Createkind)return true;
		}
		return false;
	}

	void draw();
};

#include"Pos_Base.h"
inline PosBase posvecs;

//给钩子传取消标志
inline char lua_cancel_key = 0;   // 放在 class LUAAPP 之前，文件作用域
class LUAAPP {
public:
	std::atomic<bool> th_exit{ false };//退出线程标识
	std::atomic<bool> th_luarun{ false };//运行
	std::atomic<bool> th_luapause{ true };//线程暂停
	std::atomic<bool> th_luastop{ true };//终止
	std::atomic<bool> th_luarerun{ false };//重载
	std::atomic<bool> th_luaerror{ false };//运行出错
	std::atomic<bool> th_operate{ false };//主线程有操作
	std::thread luath = {};
	std::string cur_path = {};//本次要跑的脚本路径（主线程算好，worker 读）

	void Init(sol::state& lua);

	void registerLoadToEnv(sol::state& lua, sol::environment& env);

	void TestTh();

	void luath_run();
	void luath_stop();
	void luath_rerun();
	void luath_operate();
	bool get_run();
	bool get_error();
	bool th_testContinue();

	//设置脚本阻塞钩子
	static void hook_cancel(lua_State* L, lua_Debug*);

	void alth_work_loop();

	void Render();

	void OpeQueue();
	
	LUAAPP() : luath(&LUAAPP::alth_work_loop, this) {}
	~LUAAPP() {
		LUATHLOCK();
		th_exit = true;
		th_luarun = false;
		th_luastop = true;
		LUATHUNLOCK();
		if (luath.joinable())luath.join();
	}
	// 禁止拷贝，只允许unique_ptr管理
	LUAAPP(const LUAAPP&) = delete;
	LUAAPP& operator=(const LUAAPP&) = delete;

};

class IARI {
public:
	virtual ~IARI() = default;

	int arimask = 0;
	bool IsScript = false;
	std::string scpath = "";

	virtual bool SetAriAny(std::any& map, std::any& start, std::any& goal) = 0;

	virtual bool StepAny() = 0;

	virtual void FindPathAny() = 0;

	virtual std::any GetPresAny() = 0;

	virtual std::any GetExploredNodesAny() = 0;

	virtual bool IsOK() = 0;
	virtual bool IsTP() = 0;
	virtual std::vector<VectoAlg>GetAlgs() = 0;

	virtual std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys) { return {}; }
	virtual std::vector<Vertex> getVerts_Line(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys) { return {}; }
	virtual std::vector<Vert_Point> getVerts_Point(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys) { return {}; }    
	virtual std::vector<Vert_Text> getVerts_Text(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys) { return {}; }

	virtual void clear() = 0;
	virtual void reset() = 0;
};

struct ThemeColorItem {
	std::string name;
	ImGuiCol idx;
	ImVec4 color = {};
};
enum class GridTheme {
	Background = 1,
	Backbound,
	Backgrid,
	X,
	Y,
	Begin,
	End, 
	Obstacle,
	Grid,
	Grid_net,
	Grid_closed,
	Grid_path,
	Node,
	Edge_begin,
	Edge_end,
	Edge_closed,
	Edge_path
};
glm::vec4 getDrawColor(GridTheme gt);
struct DrawColorItem {
	std::string name;
	GridTheme idx;
	glm::vec4 color = {};
};
struct Settings {
	int UImod = 1;//UI背景模式
	float UIzoom = 1.0f;//UI缩放

	bool DRAWbacknets = false;//绘制背景网格开关
	bool DRAWobsvalue = false;//绘制代价值
	bool DRAWanti_aliasing = false;//抗锯齿
	float DRAWline_size = 3.0f;//绘制线条宽度
	int DRAWfps = 120;//帧率
	bool DRAWsyn = true;//垂直同步开关

	glm::vec2 CAMzoom_range = {0.1f,1.5f};//相机缩放范围
	glm::vec4 CAMmotion_range = {-10,10,-10,10};//相机移动范围

	float WORLDrange = 20;//世界空间大小（边长）

	glm::vec4 MAPmotion_range = {-10,10,-10,10};//世界空间内地图移动范围 左右上下

	//控件颜色设置
	ThemeColorItem themeItems[39] = {
		// ===== 文本 =====
		{"文字",               ImGuiCol_Text,                       {1.00f, 1.00f, 1.00f, 1.00f}},
		{"禁用文字",           ImGuiCol_TextDisabled,               {0.50f, 0.50f, 0.50f, 1.00f}},
		// ===== 窗口 / 背景 / 弹窗 =====
		{"窗口背景",           ImGuiCol_WindowBg,                   {0.06f, 0.06f, 0.06f, 0.94f}},
		{"子窗口背景",         ImGuiCol_ChildBg,                    {0.00f, 0.00f, 0.00f, 0.00f}},
		{"提示框背景",         ImGuiCol_PopupBg,                    {0.08f, 0.08f, 0.08f, 0.94f}},
		{"标题栏背景",         ImGuiCol_TitleBg,                    {0.04f, 0.04f, 0.04f, 1.00f}},
		{"标题栏激活",         ImGuiCol_TitleBgActive,              {0.16f, 0.29f, 0.48f, 1.00f}},
		{"菜单栏背景",         ImGuiCol_MenuBarBg,                  {0.14f, 0.14f, 0.14f, 1.00f}},
		{"模态遮罩",           ImGuiCol_ModalWindowDimBg,           {0.80f, 0.80f, 0.80f, 0.35f}},
		{"边框",               ImGuiCol_Border,                     {0.43f, 0.43f, 0.50f, 0.50f}},
		// ===== Frame / 输入控件 / Slider =====
		{"Frame 常态",         ImGuiCol_FrameBg,                    {0.16f, 0.29f, 0.48f, 0.54f}},
		{"Frame 悬浮",         ImGuiCol_FrameBgHovered,             {0.26f, 0.59f, 0.98f, 0.40f}},
		{"Frame 激活",         ImGuiCol_FrameBgActive,              {0.26f, 0.59f, 0.98f, 0.67f}},
		{"输入光标",           ImGuiCol_InputTextCursor,            {1.00f, 1.00f, 1.00f, 1.00f}},
		{"选中文字背景",       ImGuiCol_TextSelectedBg,             {0.26f, 0.59f, 0.98f, 0.35f}},
		{"对勾颜色",           ImGuiCol_CheckMark,                  {0.26f, 0.59f, 0.98f, 1.00f}},
		{"滑块常态",           ImGuiCol_SliderGrab,                 {0.24f, 0.52f, 0.88f, 1.00f}},
		{"滑块激活",           ImGuiCol_SliderGrabActive,           {0.26f, 0.59f, 0.98f, 1.00f}},
		// ===== 按钮 =====
		{"按钮常态",           ImGuiCol_Button,                     {0.26f, 0.59f, 0.98f, 0.40f}},
		{"按钮悬浮",           ImGuiCol_ButtonHovered,              {0.26f, 0.59f, 0.98f, 1.00f}},
		{"按钮激活",           ImGuiCol_ButtonActive,               {0.06f, 0.53f, 0.98f, 1.00f}},
		// ===== 列表 / Header =====
		{"列表行常态",         ImGuiCol_Header,                     {0.26f, 0.59f, 0.98f, 0.31f}},
		{"列表行悬浮",         ImGuiCol_HeaderHovered,              {0.26f, 0.59f, 0.98f, 0.80f}},
		{"列表行高亮",         ImGuiCol_HeaderActive,               {0.26f, 0.59f, 0.98f, 1.00f}},
		// ===== 滚动条 =====
		{"滚动条轨道",         ImGuiCol_ScrollbarBg,                {0.02f, 0.02f, 0.02f, 0.53f}},
		{"滚动条滑块",         ImGuiCol_ScrollbarGrab,              {0.31f, 0.31f, 0.31f, 1.00f}},
		{"滚动条滑块悬浮",     ImGuiCol_ScrollbarGrabHovered,       {0.41f, 0.41f, 0.41f, 1.00f}},
		{"滚动条滑块激活",     ImGuiCol_ScrollbarGrabActive,        {0.51f, 0.51f, 0.51f, 1.00f}},
		// ===== Tab =====
		{"Tab 常态",           ImGuiCol_Tab,                        {0.18f, 0.35f, 0.58f, 0.862f}},
		{"Tab 悬浮",           ImGuiCol_TabHovered,                 {0.26f, 0.59f, 0.98f, 0.80f}},
		{"Tab 激活颜色",       ImGuiCol_TabSelected,                {0.20f, 0.41f, 0.68f, 1.00f}},
		{"Tab 选中上边线",     ImGuiCol_TabSelectedOverline,        {0.26f, 0.59f, 0.98f, 1.00f}},
		{"Tab 失焦常态",       ImGuiCol_TabDimmed,                  {0.068f, 0.102f, 0.148f, 0.972f}},
		{"Tab 失焦选中",       ImGuiCol_TabDimmedSelected,          {0.136f, 0.262f, 0.424f, 1.00f}},
		{"Tab 失焦选中上边线", ImGuiCol_TabDimmedSelectedOverline,  {0.50f, 0.50f, 0.50f, 0.00f}},
		// ===== 表格 =====
		{"表头背景",           ImGuiCol_TableHeaderBg,              {0.19f, 0.19f, 0.20f, 1.00f}},
		{"表格粗边框",         ImGuiCol_TableBorderStrong,          {0.31f, 0.31f, 0.35f, 1.00f}},
		{"表格细边框",         ImGuiCol_TableBorderLight,           {0.23f, 0.23f, 0.25f, 1.00f}},
		// ===== 分隔线 =====
		{"分隔线",             ImGuiCol_Separator,                  {0.43f, 0.43f, 0.50f, 0.50f}},
	};
	ImVec4 ui_colors[39] = {
		// ===== 文本 =====
		{1.00f, 1.00f, 1.00f, 1.00f},
		{0.50f, 0.50f, 0.50f, 1.00f},
		// ===== 窗口 / 背景 / 弹窗 =====
		{0.06f, 0.06f, 0.06f, 0.94f},
		{0.00f, 0.00f, 0.00f, 0.00f},
		{0.08f, 0.08f, 0.08f, 0.94f},
		{0.04f, 0.04f, 0.04f, 1.00f},
		{0.16f, 0.29f, 0.48f, 1.00f},
		{0.14f, 0.14f, 0.14f, 1.00f},
		{0.80f, 0.80f, 0.80f, 0.35f},
		{0.43f, 0.43f, 0.50f, 0.50f},
		// ===== Frame / 输入控件 / Slider =====
		{0.16f, 0.29f, 0.48f, 0.54f},
		{0.26f, 0.59f, 0.98f, 0.40f},
		{0.26f, 0.59f, 0.98f, 0.67f},
		{1.00f, 1.00f, 1.00f, 1.00f},
		{0.26f, 0.59f, 0.98f, 0.35f},
		{0.26f, 0.59f, 0.98f, 1.00f},
		{0.24f, 0.52f, 0.88f, 1.00f},
		{0.26f, 0.59f, 0.98f, 1.00f},
		// ===== 按钮 =====
		{0.26f, 0.59f, 0.98f, 0.40f},
		{0.26f, 0.59f, 0.98f, 1.00f},
		{0.06f, 0.53f, 0.98f, 1.00f},
		// ===== 列表 / Header =====
		{0.26f, 0.59f, 0.98f, 0.31f},
		{0.26f, 0.59f, 0.98f, 0.80f},
		{0.26f, 0.59f, 0.98f, 1.00f},
		// ===== 滚动条 =====
		{0.02f, 0.02f, 0.02f, 0.53f},
		{0.31f, 0.31f, 0.31f, 1.00f},
		{0.41f, 0.41f, 0.41f, 1.00f},
		{0.51f, 0.51f, 0.51f, 1.00f},
		// ===== Tab =====
		{0.18f, 0.35f, 0.58f, 0.862f},
		{0.26f, 0.59f, 0.98f, 0.80f},
		{0.20f, 0.41f, 0.68f, 1.00f},
		{0.26f, 0.59f, 0.98f, 1.00f},
		{0.068f, 0.102f, 0.148f, 0.972f},
		{0.136f, 0.262f, 0.424f, 1.00f},
		{0.50f, 0.50f, 0.50f, 0.00f},
		// ===== 表格 =====
		{0.19f, 0.19f, 0.20f, 1.00f},
		{0.31f, 0.31f, 0.35f, 1.00f},
		{0.23f, 0.23f, 0.25f, 1.00f},
		// ===== 分隔线 =====
		{0.43f, 0.43f, 0.50f, 0.50f},
	};

	DrawColorItem drawItems[17] = {
		{"背景填充", GridTheme::Background,{0.0235f, 0.0235f, 0.0235f, 0.71f}},
		{"绘制边界", GridTheme::Backbound,{1.0f,1.0f,1.0f,0.5f}},
		{"背景网格", GridTheme::Backgrid,{ 0.25f,0.25f,0.25f,0.9f }},

		{"x轴", GridTheme::X,{ 0.0f,0.75f,0.0f,0.9f }},
		{"y轴", GridTheme::Y,{0.75f,0.0f,0.0f,0.9f}},

		{"起点", GridTheme::Begin,{1.0f,0.4f,0.4f,0.8f}},
		{"终点", GridTheme::End,{0.4f,1.0f,0.4f,0.8f}},
		{"障碍", GridTheme::Obstacle, {0.4f,0.4f,1.0f,0.8f}},

		{"填充网格", GridTheme::Grid,{0.35f,0.35f,0.35f,0.35f}},
		{"网格边框", GridTheme::Grid_net, {0.75f,0.75f,0.75f,0.25f}},
		{"已探索网格", GridTheme::Grid_closed,{0.7f,0.7f,0.7f,0.35f}},
		{"路径网格", GridTheme::Grid_path,{1.0f,1.0f,1.0f,0.35f}},
		{"节点", GridTheme::Node,{ 0.85f, 0.85f, 0.85f, 0.8f }},
		{"边出发侧", GridTheme::Edge_begin,{ 0.85f, 0.35f, 0.35f, 0.5f }},
		{"边到达侧", GridTheme::Edge_end,{ 0.35f, 0.85f, 0.35f, 0.5f }},
		{"已探索边", GridTheme::Edge_closed,{1.0f,1.0f,1.0f,0.35f}},
		{"路径边", GridTheme::Edge_path,{1.0f,1.0f,1.0f,0.9f}},
	};
	glm::vec4 draw_colors[17] = {
		{0.0235f, 0.0235f, 0.0235f, 0.71f} ,
		{1.0f,1.0f,1.0f,0.5f} ,
		{ 0.25f,0.25f,0.25f,0.9f } ,
		{ 0.0f,0.75f,0.0f,0.9f } ,
		{0.75f,0.0f,0.0f,0.9f} ,
		{1.0f,0.4f,0.4f,0.8f} ,
		{0.4f,1.0f,0.4f,0.8f} ,
		{0.4f,0.4f,1.0f,0.8f} ,
		{0.35f,0.35f,0.35f,0.35f},
		{0.75f,0.75f,0.75f,0.25f},
		{0.7f,0.7f,0.7f,0.35f},
		{1.0f,1.0f,1.0f,0.35f},
		{ 0.85f, 0.85f, 0.85f, 0.8f },
		{ 0.85f, 0.35f, 0.35f, 0.5f },
		{ 0.35f, 0.85f, 0.35f, 0.5f },
		{1.0f,1.0f,1.0f,0.35f},
		{1.0f,1.0f,1.0f,0.9f} 
	};

	int ARIsStepMax = 100;
	int ARIsMsgSynn = 5;

	int LOGmaxsize = 800;
	bool LOGvolsave = false;
	
	void set(json& j) {
		UImod = j["settings"]["UImod"];
		UIzoom = j["settings"]["UIzoom"];
		ARIsStepMax = j["settings"]["ARIsStepMax"];
		ARIsMsgSynn = j["settings"]["ARIsMsgSynn"];
		LOGmaxsize = j["settings"]["LOGmaxsize"];
		LOGvolsave = j["settings"]["LOGvolsave"];
		DRAWbacknets = j["settings"]["DRAWbacknets"];
		DRAWobsvalue = j["settings"]["DRAWobsvalue"];
		DRAWline_size = j["settings"]["DRAWline_size"];
		DRAWanti_aliasing = j["settings"]["DRAWanti_aliasing"];
		DRAWfps = j["settings"]["DRAWfps"];
		DRAWsyn = j["settings"]["DRAWsyn"];
		WORLDrange = j["settings"]["WORLDrange"];
		{
			auto arr1 = j["settings"]["CAMzoom_range"].get<std::vector<float>>();
			CAMzoom_range.x = arr1[0];
			CAMzoom_range.y = arr1[1];
			auto arr2 = j["settings"]["CAMmotion_range"].get<std::vector<float>>();
			CAMmotion_range.x = arr2[0];
			CAMmotion_range.y = arr2[1];
			CAMmotion_range.z = arr2[2];
			CAMmotion_range.w = arr2[3];
			auto arr4 = j["settings"]["MAPmotion_range"].get<std::vector<float>>();
			MAPmotion_range.x = arr4[0];
			MAPmotion_range.y = arr4[1];
			MAPmotion_range.z = arr4[2];
			MAPmotion_range.w = arr4[3];
		}

		auto arr = j["settings"]["themeItems"];
		for (size_t i = 0; i < arr.size(); i++) {
			auto& obj = arr[i];
			auto& item = themeItems[i];

			item.name = obj["name"].get<std::string>();
			item.idx = (ImGuiCol)obj["mask"].get<int>();
			auto& c = obj["color"];
			item.color.x = c[0].get<float>();
			item.color.y = c[1].get<float>();
			item.color.z = c[2].get<float>();
			item.color.w = c[3].get<float>();
		}
		auto darr = j["settings"]["drawItems"];
		for (size_t i = 0; i < darr.size(); i++) {
			auto& obj = darr[i];
			auto& item = drawItems[i];

			item.name = obj["name"].get<std::string>();
			item.idx = (GridTheme)obj["mask"].get<int>();
			auto& c = obj["color"];
			item.color.x = c[0].get<float>();
			item.color.y = c[1].get<float>();
			item.color.z = c[2].get<float>();
			item.color.w = c[3].get<float>();
		}
	}
	void get(json& j) {
		j["settings"] = { {"UImod",UImod},{"UIzoom",UIzoom},
						{"ARIsStepMax",ARIsStepMax}, {"ARIsMsgSynn",ARIsMsgSynn},
						{"LOGmaxsize",LOGmaxsize}, {"LOGvolsave",LOGvolsave},
						{"DRAWbacknets",DRAWbacknets},{"DRAWobsvalue",DRAWobsvalue},{"DRAWline_size",DRAWline_size},
						{"DRAWanti_aliasing",DRAWanti_aliasing}, {"DRAWfps",DRAWfps}, {"DRAWsyn",DRAWsyn},
						{"CAMzoom_range",{CAMzoom_range.x,CAMzoom_range.y}},
						{"CAMmotion_range",{CAMmotion_range.x,CAMmotion_range.y,CAMmotion_range.z,CAMmotion_range.w}},
						{"WORLDrange",WORLDrange},
						{"MAPmotion_range",{MAPmotion_range.x,MAPmotion_range.y,MAPmotion_range.z,MAPmotion_range.w}} };
		json arr_themeItems = json::array();
		for (auto& item : themeItems) {
			json obj;
			obj["name"] = item.name;
			obj["mask"] = (int)item.idx; // ImGuiCol是枚举，转int存
			// ImVec4拆成 [r,g,b,a]
			obj["color"] = { item.color.x, item.color.y, item.color.z, item.color.w };
			arr_themeItems.push_back(obj);
		}
		j["settings"]["themeItems"] = arr_themeItems;

		json arr_drawItems = json::array();
		for (auto& item : drawItems) {
			json obj;
			obj["name"] = item.name;
			obj["mask"] = (int)item.idx; // GridTheme是枚举，转int存
			// ImVec4拆成 [r,g,b,a]
			obj["color"] = { item.color.x, item.color.y, item.color.z, item.color.w };
			arr_drawItems.push_back(obj);
		}
		j["settings"]["drawItems"] = arr_drawItems;
	}

	void flash_uicolor() {
		constexpr size_t ThemeColorCount = IM_ARRAYSIZE(themeItems);
		for (int i = 0; i < ThemeColorCount; ++i) themeItems[i].color = ui_colors[i];
		ImGuiStyle& style = ImGui::GetStyle();
		for (int i = 0; i < ThemeColorCount; ++i) {
			style.Colors[themeItems[i].idx] = themeItems[i].color;
		}
	}
	void flash_drawcolor() {
		constexpr size_t DrawColorCount = IM_ARRAYSIZE(drawItems);
		for (int i = 0; i < DrawColorCount; ++i) drawItems[i].color = draw_colors[i];
	}
};
bool isDrawBackNet();
bool isDrawObsValue();
float getDrawLineSize();
struct ProjectContext {
	MapMod mapmod = {};
	AlgorithmMod almod = {};
	RunMsgs runmsg = {};
	LOGS logs = {};
	CodeEditor editor;
	LUAAPP lua;
	FPS fpsgetter;

	std::atomic<bool> th_exit{ false };
	std::atomic<float> th_alrun_time{ 100 };
	std::atomic<bool> th_alrun{ false };
	std::atomic<bool> th_alpause{ true };
	std::atomic<bool> th_alrun_once{ false };
	IARI* iari = nullptr;
	std::thread alth = {};
	
	ProjectContext(std::string path) : alth(&ProjectContext::alth_work_loop, this) {
		json j1;
		std::ifstream inToFile1(path + "mapmod.json");
		if (inToFile1.is_open()) {
			inToFile1 >> j1;
			mapmod.set(j1);
			inToFile1.close();
		}

		json j2;
		std::ifstream inToFile2(path + "almod.json");
		if (inToFile2.is_open()) {
			inToFile2 >> j2;
			almod.set(j2);
			inToFile2.close();
		}

		json j3;
		std::ifstream inToFile3(path + "editor.json");
		if (inToFile3.is_open()) {
			inToFile3 >> j3;
			editor.setEditor(j3);
			inToFile3.close();
		}
	}
	~ProjectContext() {
		std::unique_lock<std::mutex> lock(th_mutex);
		th_exit = true;
		th_alrun = false;
		lock.unlock();
		if (alth.joinable())alth.join();
	}
	//线程基本搞定，还剩runmsg线程时间统计

	// 主线程接口
	void alth_switch(IARI* iari_ptr) { 
		if (!iari_ptr)std::cout << UTG("空指针") << std::endl;
		iari = iari_ptr;
	}//切换算法
	void alth_start() {
		THLOCK();
		th_alpause = th_alrun_once = false;
		th_alrun = true;
	}
	void alth_ronce() {
		THLOCK();
		th_alpause = th_alrun = false;
		th_alrun_once = true;
	}
	void alth_pause() {
		THLOCK();
		th_alrun = th_alrun_once = false;
		th_alpause = true;
	}
	void alth_reset() {
		THLOCK();
		ARIWLOCK();
		if (iari) {
			std::cout << UTG("iari重置数据") << std::endl;
			iari->reset();
		}
		runmsg.findmod = 0;
		runmsg.getend = false;
		THUNLOCK();
		alth_pause();
	}
	bool alth_state() {
		THLOCK();
		if ((th_alrun.load() || th_alrun_once.load()) && iari != nullptr)return true;
		else return false;
	}
	void alth_settime(int sec_val) {
		THLOCK();
		float time = 1000 / sec_val;
		th_alrun_time = time;
	}

	void alth_work_loop() {
		float lastFrame = 0.0f;
		while (!th_exit.load()) {
			{
				THLOCK();
				if (th_alpause.load() || iari == nullptr) {
					THUNLOCK();
					std::this_thread::sleep_for(std::chrono::milliseconds(50));
					continue;
				}
			}
			//第一遍外循环单步调用Step()统计数据，第二遍调用FindPath()统计时间
			THLOCK();
			if (th_alrun.load()) {
				std::cout << UTG("th_alrun") << std::endl;
				if (!runmsg.timeseted) {
					runmsg.timeseted = true;
					runmsg.SetAriTime();
				}
				runmsg.findmod = 1;
				THUNLOCK();
				bool is = false;
				while (th_testContinue()) {
					std::cout << UTG("while") << std::endl;
					ARIWLOCK();
					if (!iari->StepAny()) {
						THLOCK();
						runmsg.findmod = 2;
						if (iari->IsTP())runmsg.getend = true;
						THUNLOCK();
						iari->clear();
						iari->FindPathAny();
						{
							THLOCK();
							runmsg.timeseted = false;
							runmsg.GetAriTime();
							THUNLOCK();
						}
						alth_pause();
						break;
					}
					ARIWUNLOCK();
					double currentFrame = SDL_GetTime() * 1000.0;
					THLOCK();
					double targettime = th_alrun_time;
					THUNLOCK();
					while (targettime > currentFrame - lastFrame)currentFrame = SDL_GetTime() * 1000.0;
					lastFrame = currentFrame;
				}
			}
			if (th_alrun_once.load()) {
				std::cout << UTG("th_alrun_once") << std::endl;
				if (!runmsg.timeseted) {
					runmsg.timeseted = true;
					runmsg.SetAriTime();
				}
				runmsg.findmod = 1;
				THUNLOCK();
				ARIWLOCK();
				if (!iari->StepAny()) {
					THLOCK();
					runmsg.findmod = 2;
					if (iari->IsTP())runmsg.getend = true;
					THUNLOCK();
					iari->clear();
					iari->FindPathAny();
					{
						THLOCK();
						runmsg.timeseted = false;
						runmsg.GetAriTime();
						THUNLOCK();
					}
					alth_pause();
				}
				th_alrun_once = false;
			}
		}
	}
	bool th_testContinue() {
		THLOCK();
		if (!(th_alpause.load() || iari == nullptr))return true;
		return false;
	}

	void saveProj(std::string path);
	void loadProj(std::string path) {
		json j1;
		std::ifstream inToFile1(path + "mapmod.json");
		if (inToFile1.is_open()) {
			inToFile1 >> j1;
			mapmod.set(j1);
			inToFile1.close();
		}

		json j2;
		std::ifstream inToFile2(path + "almod.json");
		if (inToFile2.is_open()) {
			inToFile2 >> j2;
			almod.set(j2);
			inToFile2.close();
		}

		json j3;
		std::ifstream inToFile3(path + "editor.json");
		if (inToFile3.is_open()) {
			inToFile3 >> j3;
			editor.setEditor(j3);
			inToFile3.close();
		}

		lua.TestTh();
	}
	// 禁止拷贝，只允许unique_ptr管理
	ProjectContext(const ProjectContext&) = delete;
	ProjectContext& operator=(const ProjectContext&) = delete;
};

enum class PathSim_MouseEvents {
	PS_MOUSEDOWM = 1,
	PS_MOUSEMOTION,
	PS_MOUSEUP,
	PS_MOUSEWHEEL
};

#include"Shader_Tool.h"
inline ShadersController shaders;
#include"CameraController.h"
inline CameraController cameras;
// PosTypeFlag 从 int 安全转换
inline std::optional<PosTypeFlag> PosTypeFlagFromInt(int v) {
	if (v == static_cast<int>(PosTypeFlag::Pos)) return PosTypeFlag::Pos;
	if (v == static_cast<int>(PosTypeFlag::Point)) return PosTypeFlag::Point;
	if (v == static_cast<int>(PosTypeFlag::OnlyInt)) return PosTypeFlag::OnlyInt;
	if (v == static_cast<int>(PosTypeFlag::OnlyFloat)) return PosTypeFlag::OnlyFloat;
	if (v == static_cast<int>(PosTypeFlag::Char)) return PosTypeFlag::Char;
	return std::nullopt;
}
// ShaderKindFlag 从 int 安全转换
inline std::optional<ShaderKindFlag> ShaderKindFlagFromInt(int v) {
	if (v == static_cast<int>(ShaderKindFlag::Triangle)) return ShaderKindFlag::Triangle;
	if (v == static_cast<int>(ShaderKindFlag::Point)) return ShaderKindFlag::Point;
	if (v == static_cast<int>(ShaderKindFlag::Line)) return ShaderKindFlag::Line;
	if (v == static_cast<int>(ShaderKindFlag::Text)) return ShaderKindFlag::Text;
	return std::nullopt;
}
inline std::optional<CameraFlags> CameraFlagFromInt(int v) {
	if (v == static_cast<int>(CameraFlags::D3_FPS)) return CameraFlags::D3_FPS;
	if (v == static_cast<int>(CameraFlags::D2_XZ)) return CameraFlags::D2_XZ;
	return std::nullopt;
}
inline int PosTypeFlagToInt(PosTypeFlag v) { return static_cast<int>(v); }
inline int ShaderKindFlagToInt(ShaderKindFlag v) { return static_cast<int>(v); }
inline int CameraFlagToInt(CameraFlags v) { return static_cast<int>(v); }
#include"CharRenderer.h"
inline CharRender CharRenderer;
#include"Map_Base.h"
#include"Arithmetic_Base.h"

struct SoftwareMsg {
	std::string Exepath = "./";//应用文件(exe)存储位置
	std::string msgpath = "./config/";//应用文件(exe)存储位置
	std::string Projpath = "./projects/";//项目存储位置
	std::vector<std::string>Projnames = {};//项目名数组
	GET_FILE_NAMES getfilenames = {};

	std::string nowproj = "";
	std::string inputname = "";
	// 当前打开的项目，为空=没有打开项目
	std::unique_ptr<ProjectContext> actProj = nullptr;
	Settings settings = {};

	MapUser mapuser = {};

	std::string getProjname(int num) {
		return getfilenames.getFileNames()[num];
	}

	bool addProj(std::string projname) {
		if (FILE_CONTROLLER::Create_Directory_R(Projpath, projname)) {
			Projnames.emplace_back(projname);
			flashFileNames();
			if (!nowproj.empty()) {
				if(actProj)actProj->saveProj(UTG(Projpath + nowproj + '/'));
				actProj.reset();
				nowproj = projname;
				actProj = std::make_unique<ProjectContext>(UTG(Projpath + nowproj + '/'));
				actProj->saveProj(UTG(Projpath + nowproj + '/'));
				actProj->editor.setFilepath((Projpath + nowproj + '/'));
				saveMsg();
			}
			else {
				nowproj = projname;
				actProj = std::make_unique<ProjectContext>(UTG(Projpath + nowproj + '/'));
				actProj->saveProj(UTG(Projpath + nowproj + '/'));
				actProj->editor.setFilepath((Projpath + nowproj + '/'));
				saveMsg();
			}
			return true;
		}
		else return false;
	}
	void delProj(std::string name) {
		for (int i = 0; i < Projnames.size(); ++i) {
			if (Projnames[i] == name) {
				FILE_CONTROLLER::Delete_Directory(Projpath + Projnames[i]);
				Projnames.erase(Projnames.begin() + i);
				saveMsg();
				break;
			}
		}
	}
	void choiceProj(int num) {
		nowproj = getfilenames.getFileNames()[num];
		actProj = std::make_unique<ProjectContext>(UTG(Projpath + nowproj + '/'));
		actProj->editor.setFilepath((Projpath + nowproj + '/'));
	}
	void outputProj() {
		if (actProj)actProj->saveProj(UTG(Projpath + nowproj + '/'));
		actProj.reset();
		nowproj = "";
		mapuser.Reset();
		shaders.clear();
		posvecs.clear();
		cameras.clear();
	}

	bool testSameDirname(std::string name) {
		for (int i = 0; i < Projnames.size(); ++i) {
			if (Projnames[i] == name)return true;
		}
		return false;
	}

	void saveMsg() {
		json savemsg;
		json arr_Projnames = json::array();
		for (auto& item : Projnames)
		{
			arr_Projnames.push_back({ {"dirname",item} });
		}
		savemsg["Projnames"] = arr_Projnames;

		savemsg["Exepath"] = Exepath;
		savemsg["msgpath"] = msgpath;
		savemsg["Projpath"] = Projpath;
		
		std::ofstream ofs(UTG(msgpath + "config.json"));
		if (ofs.is_open()) {
			ofs << savemsg.dump(4);
			ofs.close();
		}

		saveSettings();

		if (!nowproj.empty())actProj->saveProj(UTG(Projpath + nowproj + '/'));
	}
	void saveSettings() {
		json savesets;
		settings.get(savesets);

		std::ofstream ofs(UTG(msgpath + "settings.json"));
		if (ofs.is_open()) {
			ofs << savesets.dump(4);
			ofs.close();
		}
	}
	void loadMsg() {
		if (!FILE_CONTROLLER::TestDir_exist(Exepath))FILE_CONTROLLER::Create_Directory(Exepath);
		if (!FILE_CONTROLLER::TestDir_exist(msgpath))FILE_CONTROLLER::Create_Directory(msgpath);
		if (!FILE_CONTROLLER::TestDir_exist(Projpath))FILE_CONTROLLER::Create_Directory(Projpath);
		json loadmsg;
		std::ifstream ifs(UTG(msgpath + "config.json"));
		if (ifs.is_open()) {
			ifs >> loadmsg;

			Exepath = loadmsg["Exepath"];
			msgpath = loadmsg["msgpath"];
			Projpath = loadmsg["Projpath"];

			Projnames.clear();
			for (int i = 0; i < loadmsg["Projnames"].size(); ++i) {
				std::string name = loadmsg["Projnames"][i]["dirname"];
				if (FILE_CONTROLLER::TestDir_exist(Projpath + name))Projnames.push_back(name);
			}

			ifs.close();
		}
		flashFileNames();
		loadSettings();
	}
	void loadSettings() {
		json loadsets; 
		std::ifstream ifs(UTG(msgpath + "settings.json"));
		if (ifs.is_open()) {
			ifs >> loadsets;
			settings.set(loadsets);
			ifs.close();
		}
	}
	void setSettings(SDL_Window*win, ImGuiIO& io) {
		if (settings.UImod == 0)ImGui::StyleColorsDark();
		else if (settings.UImod == 1)ImGui::StyleColorsLight();
		else if (settings.UImod == 2)ImGui::StyleColorsClassic();
		io.FontGlobalScale = settings.UIzoom;

		constexpr size_t ThemeColorCount = IM_ARRAYSIZE(settings.themeItems);
		ImGuiStyle& style = ImGui::GetStyle();
		for (int i = 0; i < ThemeColorCount; ++i) { style.Colors[settings.themeItems[i].idx] = settings.themeItems[i].color; }

		if(settings.DRAWsyn) SDL_GL_SetSwapInterval(1);
		else SDL_GL_SetSwapInterval(0);
	}
	void flashFileNames() {
		getfilenames.Clear();
		getfilenames.setDirmsg(Projpath, 1);
		for (int i = getfilenames.getFileNames().size() - 1; i >= 0; --i) {
			bool del = true;
			for (int j = 0; j < Projnames.size(); ++j) {
				if (Projnames[j] == getfilenames.getFileNames()[i]) {
					del = false;
					break;
				}
			}
			if (del)getfilenames.delaFilename(i);
		}
	}
};
extern SoftwareMsg sfmsg;

#include"LuaAPIDoc.h"
#include"PathSimAboutGuide.h"
