#pragma once

#define SDL_MAIN_HANDLED
#undef main
#include"include.h"


SoftwareMsg sfmsg = {};
LOGS* logs = NULL; 
SDL_WindowID mainWindowID = 0;

struct flashUI {
	int value = 0;
	bool proj = false;
	bool func = false;
	bool func_button = false;
	bool func_carton = false;
	bool func_map = false;
	bool func_cmap = false;
	bool set = false;
	void inproj() {
		func = true;
		func_button = true;
		func_carton = true;
		func_map = true;
		func_cmap = true;
		set = true;
		proj = false;
	}
	void outproj() {
		func = false;
		func_button = false;
		func_carton = false;
		func_map = false;
		func_cmap = false;
		set = false;
		proj = true;
		value++;
	}
}flashui = {};

glm::vec4 getDrawColor(GridTheme gt) {
	constexpr size_t DrawColorCount = IM_ARRAYSIZE(sfmsg.settings.drawItems);
	for (int i = 0; i < DrawColorCount; ++i) if (sfmsg.settings.drawItems[i].idx == gt)return sfmsg.settings.drawItems[i].color;
	if (logs) logs->AddRemind("没有找到颜色项");
	return {};
}
bool isDrawBackNet() { return sfmsg.settings.DRAWbacknets; }
bool isDrawObsValue() { return sfmsg.settings.DRAWobsvalue; }
float getDrawLineSize() { return sfmsg.settings.DRAWline_size; }

void TestDrawWinEvents(SDL_Event& event);

void DrawImgProj(SDL_Window* win, ImGuiIO& io, ImGuiViewport* main_vp, bool& run);
void DrawImgFunc(SDL_Window* win, ImGuiIO& io, ImGuiViewport* main_vp, bool& back);
void DrawSettings(SDL_Window* win, ImGuiIO& io, ImGuiViewport* main_vp, bool& draw);
void DrawLuaApiList(SDL_Window* win, ImGuiIO& io, bool& open);

bool TestMouseInWin(FuncWins wins) {
	float x = 0.0f, y = 0.0f;
	SDL_GetMouseState(&x, &y);
	if (x<wins.DRAW.x + wins.DRAW.w && x>wins.DRAW.x && y<wins.DRAW.y + wins.DRAW.h && y>wins.DRAW.y)return true;
	return false;
}
glm::vec2 SDL_GetMousePos() {
	float x = 0.0f, y = 0.0f;
	SDL_GetMouseState(&x, &y);
	return { x,y };
}
glm::vec2 SDL_gl_GetMousePos(FuncWins wins) {
	float x = 0.0f, y = 0.0f;
	SDL_GetMouseState(&x, &y);
	x = x * (SCR_WIDTH / wins.DRAW.w);
	y = y * (SCR_HEIGHT / wins.DRAW.h);
	y = SCR_HEIGHT - y;
	return { x,y };
}

bool switch_ari(int mask, bool IsScript = false) {
	if (IsScript) {
		auto ari = std::make_unique<ARI_SCRIPT>();
		ari->IsScript = true;
		ari->scpath = sfmsg.actProj->almod.ats[mask - 1].scriptPath;
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	if (mask == 1) {//bfs_array
		auto ari = std::make_unique<BFSSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 2) {//astar_array
		auto ari = std::make_unique<DijkstraSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 3) {//astar_array
		auto ari = std::make_unique<AStarSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 4) {//astar_graph
		auto ari = std::make_unique<AStarSearch_Graph>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 5) {//astar_navmesh
		auto ari = std::make_unique<AStarAndFunnelSearch_Navmesh>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 6) {//jps_array
		auto ari = std::make_unique<JumpPointSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 7) {//hpastar_array
		auto ari = std::make_unique<HPAStarSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 8) {//lazythetastar_array
		auto ari = std::make_unique<LazyThetaStarSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 9) {//dstar_array
		auto ari = std::make_unique<DStarLiteSearch_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	else if (mask == 10) {//flowfield_array
		auto ari = std::make_unique<FlowField_Array>();
		sfmsg.actProj->alth_switch(ari.get());
		sfmsg.mapuser.SetAri(std::move(ari));
		sfmsg.mapuser.setAriMask(mask);
		return true;
	}
	return false;
}
bool create_map(int mask, int& cmask, bool IsScript = false, std::string name = {}) {
	if (IsScript) {
		auto map = std::make_unique<MAP_SCRIPT>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		map->IsScript = true;
		map->scpath = sfmsg.actProj->mapmod.kinds[mask - 1].scriptPath;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		return true;
	}
	if (mask == 1) {//2d4s
		auto map = std::make_unique<MAP_2D4S>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		if (sfmsg.actProj->mapmod.cre == 1) { map->CreateAMap(); }
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 2) {//2d4s_iso
		auto map = std::make_unique<MAP_2D4S_ISOM>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		if (sfmsg.actProj->mapmod.cre == 1) { map->CreateAMap(); }
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 3) {//2d6s_ft
		auto map = std::make_unique<MAP_2D6S_FT>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		if (sfmsg.actProj->mapmod.cre == 1) { map->CreateAMap(); }
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 4) {//2d6s_pt
		auto map = std::make_unique<MAP_2D6S_PT>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		if (sfmsg.actProj->mapmod.cre == 1) { map->CreateAMap(); }
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 5) {//2dg
		auto map = std::make_unique<MAP_2D_GRAPH>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		if (sfmsg.actProj->mapmod.cre == 1) { map->CreateAMap(); }
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 6) {//2dnm
		auto map = std::make_unique<MAP_2D_NAVMESH>();
		if (name.empty()) {
			map->name = std::to_string(cmask);
			cmask++;
		}
		else map->name = name;
		map->mapmask = mask;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	return false;
}
bool load_map(int mask, std::ifstream& ifs,std::string name) {
	if (mask == 1) {//2d4s
		auto map = std::make_unique<MAP_2D4S>();
		map->LoadMap(ifs);
		map->name = name;
		map->mapmask = mask;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 2) {//2d4s
		auto map = std::make_unique<MAP_2D4S_ISOM>();
		map->LoadMap(ifs);
		map->name = name;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 3) {//2d6s_ft
		auto map = std::make_unique<MAP_2D6S_FT>();
		map->LoadMap(ifs);
		map->name = name;
		map->mapmask = mask;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 4) {//2d6s_pt
		auto map = std::make_unique<MAP_2D6S_PT>();
		map->LoadMap(ifs);
		map->name = name;
		map->mapmask = mask;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 5) {//2dg
		auto map = std::make_unique<MAP_2D_GRAPH>();
		map->LoadMap(ifs);
		map->name = name;
		map->mapmask = mask;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	else if (mask == 6) {//2dnm
		auto map = std::make_unique<MAP_2D_NAVMESH>();
		map->LoadMap(ifs);
		map->name = name;
		map->mapmask = mask;
		sfmsg.mapuser.AddMapInstance(std::move(map));
		sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
		return true;
	}
	return false;
}

//int main() {//Debug调试用
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShwo) {//Release正式版用

	if (!SDL_Init(SDL_INIT_VIDEO)) { std::cout << UTG("SDL初始化失败") << std::endl; return 0; }

	SetGLVersion(3, 3);
	//窗口缓冲、深度模板缓冲配置
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);    // 开启双缓冲（画面无闪烁必备，1=开启，0=关闭）
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);     // 深度缓冲24位，3D/2D遮挡判断用（RTS地图遮挡需要）
	SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);    // 模板缓冲8位，遮罩、描边特效用

	SetScreenRetio(&SCR_RETIO, &SCR_WIDTH, &SCR_HEIGHT);

	SDL_Window* win = SDL_CreateWindow("PathSim", SCR_WIDTH, SCR_HEIGHT, SDL_WINDOW_OPENGL);
	if (!win) { std::cout << UTG("SDL窗口创建失败") << std::endl; return 0; }

	mainWindowID = SDL_GetWindowID(win);
	SDL_SetWindowMinimumSize(win, SCR_WIDTH / 3 * 2, SCR_HEIGHT / 3 * 2);//最小宽高
	SDL_StartTextInput(win);//接收SDL_EVENT_TEXT_INPUT

	SDL_GLContext glContext = SDL_GL_CreateContext(win);
	SDL_GL_MakeCurrent(win, glContext);	
	SDL_GL_SetSwapInterval(1);//开启垂直同步（VSync），控制画面刷新率
	SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); //窗口启动时自动居中到显示器

	if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
		std::cout << UTG("glad加载失败") << std::endl;
		SDL_GL_DestroyContext(glContext);
		SDL_DestroyWindow(win);
		SDL_Quit();
		return 0;
	}

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//平滑抗锯齿
	glEnable(GL_LINE_SMOOTH);

	glEnable(GL_PROGRAM_POINT_SIZE); 

	//面剔除 & 深度状态
	glDisable(GL_CULL_FACE);
	glDepthFunc(GL_LEQUAL);

	shaders.pushShader("triangle","./triangle.vert", "./triangle.frag", true);
	shaders.pushShader("point", "./point.vert", "./point.frag", true);
	shaders.pushShader("line", "./line.vert", "./line.geom", "./line.frag", true);
	shaders.pushShader("char", "./char.vert", "./char.frag", true);

	sfmsg.loadMsg();
	static bool CRInited = true;
	if (!CharRenderer.Init("./TTFs/simhei.ttf")) CRInited = false;

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;                   // 获取IO输入管理对象（鼠标、键盘、字体、文件配置全部在这里）
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // 开启键盘快捷键控制UI
	//io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // 开启窗口拖拽停靠（分栏面板）
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;       // 开启多视口：UI窗口可以拖出主窗口独立成系统窗口
	// 设置字体
	io.Fonts->AddFontFromFileTTF("./TTFs/simhei.ttf", 16.0f);

	ImGui::StyleColorsDark();            // 使用深色主题UI
	// DPI 高分屏 UI 缩放适配
	float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
	ImGuiStyle& style = ImGui::GetStyle();
	style.ScaleAllSizes(main_scale);        // 整体UI控件大小按屏幕DPI缩放，高分屏不会过小
	style.FontScaleDpi = main_scale;        // 字体基础缩放
	io.ConfigDpiScaleFonts = true;          // 实验功能：切换显示器时自动缩放字体
	io.ConfigDpiScaleViewports = true;      // 实验功能：多窗口跟随显示器DPI自动缩放
	//多视口窗口样式微调
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		style.WindowRounding = 0.0f;        // 拖出的独立窗口取消圆角，和系统原生窗口统一观感
		style.Colors[ImGuiCol_WindowBg].w = 1.0f; // 窗口背景完全不透明
	}
	ImGui_ImplSDL3_InitForOpenGL(win, glContext); // SDL窗口/输入绑定ImGui
	const char* glsl_version = "#version 330";
	ImGui_ImplOpenGL3_Init(glsl_version);// OpenGL渲染管线绑定ImGui
	ImGuiViewport* main_vp = ImGui::GetMainViewport();

	//ImGui窗口属性修改//在创建窗口（begin）三参加入该标识
	ImGuiWindowFlags No_Mo_Re_Ti_Co_Sc = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar/* | ImGuiWindowFlags_MenuBar*/;
	ImGuiWindowFlags No_Mo_Re_Ti_Co_Sc_Me = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_MenuBar;
	ImGuiWindowFlags No_Mo_Re_Co_Sc = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;

	wins.FlashSize(SCR_WIDTH, SCR_HEIGHT);
	struct ResizeWinVec {
		int xs = 0;
		int ys = 0;
		ResizeWinVec(int xsize, int ysize) :xs(xsize), ys(ysize) {}
		void FlashSize(int xsize, int ysize){
			xs = xsize;
			ys = ysize;
		}
		int TestVec(int datx, int daty) {
			if (abs(datx - xs) * SCR_RETIO > abs(daty - ys))return 1;
			else if (abs(datx - xs) * SCR_RETIO < abs(daty - ys))return 2;
			else return 0;
		}
	}RWV(SCR_WIDTH, SCR_HEIGHT);
	sfmsg.setSettings(win, io);

	bool run = true;
	bool back = false;//项目回退至项目管理器
	bool clickInDrawWin = false;
    //计算一帧渲染用时
	double deltaTime = 0.0f;//当前帧与上一帧的时间差
	double lastFrame = 0.0f;//上一帧时间

	SDL_Event event;
	
	while (run) {

        while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_WINDOW_RESIZED && mainWindowID == event.window.windowID && !sfmsg.nowproj.empty()) {
				int kind = RWV.TestVec(event.window.data1, event.window.data2);
				if (kind == 0) {
					SCR_WIDTH = event.window.data1;
					SCR_HEIGHT = event.window.data2;
				}
				else if (kind == 1) {
					SCR_WIDTH = event.window.data1;
					SCR_HEIGHT = SCR_WIDTH * SCR_RETIO;
					SDL_SetWindowSize(win, SCR_WIDTH, SCR_HEIGHT);
				}
				else if (kind == 2) {
					SCR_HEIGHT = event.window.data2;
					SCR_WIDTH = SCR_HEIGHT / SCR_RETIO;
					SDL_SetWindowSize(win, SCR_WIDTH, SCR_HEIGHT);
				}
				SetScreenMax(&SCR_WIDTH, &SCR_HEIGHT);
				RWV.FlashSize(SCR_WIDTH, SCR_HEIGHT);
				wins.FlashSize(SCR_WIDTH, SCR_HEIGHT);
				glViewport(wins.DRAW.x, wins.DRAW.y + wins.CHOICE.h, wins.DRAW.w, wins.DRAW.h);
				break;
			}

			ImGui_ImplSDL3_ProcessEvent(&event);
			ImGuiIO& io = ImGui::GetIO();
			if (io.WantCaptureMouse) { clickInDrawWin = false; continue; }//如果事件发生在ImGui窗口上，则会拦截鼠标事件

			if (mainWindowID == event.window.windowID) {
				TestDrawWinEvents(event);
				if (!sfmsg.mapuser.nsc.CtrlDown)cameras.chargeMouse("cam", event, deltaTime, wins.DRAW.w / SCR_WIDTH);
				// 窗口点击关闭按钮
				if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) { run = false; }
				// 窗口大小改变，等价原来 framebuffer_size_callback
				if (event.type == SDL_EVENT_KEY_DOWN) {
					if (event.key.key == SDLK_ESCAPE) { run = false; }
				}
			}
        }
		if (mainWindowID == event.window.windowID && (TestMouseInWin(wins) || clickInDrawWin))cameras.chargeKeyDown("cam", (float)deltaTime);

		// ImGui 新帧开始
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();

		if (!sfmsg.nowproj.empty()) {
			ImGui::PushID((sfmsg.nowproj + std::to_string(flashui.value)).c_str());
			DrawImgFunc(win, io, main_vp, back);
			ImGui::PopID();
		}
		else {
			ImGui::PushID("ProjectController");
			DrawImgProj(win, io, main_vp, run);
			ImGui::PopID();
			if (!sfmsg.nowproj.empty()) {
				flashui.inproj();
				logs = &sfmsg.actProj->logs;
				SDL_SetWindowResizable(win, true);
				glViewport(wins.DRAW.x, wins.DRAW.y + wins.CHOICE.h, wins.DRAW.w, wins.DRAW.h);
				cameras.CreateACamera(CameraFlags::D2_XZ, "cam");
				cameras.flashCamera("cam", glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
				cameras.flashSize("cam", sfmsg.settings.WORLDrange, wins.DRAW.w, wins.DRAW.h);
				cameras.flashZoomRange("cam", sfmsg.settings.CAMzoom_range);
				cameras.flashMotionRange("cam", sfmsg.settings.CAMmotion_range);
				if(sfmsg.mapuser.GetMap()) sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());

				/*int abaaba = 0;
				create_map(1, abaaba, false, "初始地图");*/

				if (!CRInited&&logs)logs->AddRemind("ASCII文本绘制初始化失败，将无法正常绘制ASCII字符");
			}
		}

		//渲染管线（先清屏 → 提交 UI 绘制命令 → 渲染 UI）
		ImGui::Render(); // 收集所有UI绘制指令，生成绘制列表ImDrawData
		//清空屏幕
		glm::vec4 Clear_color = getDrawColor(GridTheme::Background);
		glClearColor(Clear_color.r, Clear_color.g, Clear_color.b, Clear_color.a);
		glClear(GL_COLOR_BUFFER_BIT/* | GL_DEPTH_BUFFER_BIT*/);//每一帧开始清除颜色缓冲与深度缓冲数据，防止被上一帧污染

		//渲染区逻辑
		if (!sfmsg.nowproj.empty() && sfmsg.mapuser.CanDraw()) {
			if (cameras.getState("cam")) {
				cameras.flashCameraMats("cam");
				sfmsg.mapuser.Render();
			}
			sfmsg.actProj->lua.Render();
		}
		//把UI绘制列表交给OpenGL渲染到画面
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); 
		//多独立 UI 窗口（Viewport）渲染处理
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
			SDL_Window* backup_current_window = SDL_GL_GetCurrentWindow(); // 保存当前激活窗口
			SDL_GLContext backup_current_context = SDL_GL_GetCurrentContext(); // 保存当前GL上下文
			ImGui::UpdatePlatformWindows();  // 更新所有拖出的独立UI窗口
			ImGui::RenderPlatformWindowsDefault(); // 渲染独立子窗口
			SDL_GL_MakeCurrent(backup_current_window, backup_current_context); // 切回主窗口上下文
		}
		SDL_GL_SwapWindow(win);

		if (!sfmsg.nowproj.empty() && sfmsg.actProj) {
			//操作shader控制器队列
			shaders.OpeQueue();
			//操作lua资源清理队列
			sfmsg.actProj->lua.OpeQueue();
			//捕获算法线程中算法运行的当前数据
			static float getariTime = 0.0f;
			getariTime += deltaTime;
			THLOCK();
			if (getariTime > 1000 / sfmsg.settings.ARIsMsgSynn && sfmsg.actProj->runmsg.findmod) {
				THUNLOCK();
				getariTime = 0.0f;
				sfmsg.actProj->runmsg.algmsg.clear();
				sfmsg.actProj->runmsg.algmsg = sfmsg.mapuser.GetAriAlgs();
				sfmsg.mapuser.canvas_changed = true;
			}
			THISUNLOCKED();
			//更新帧率显示
			sfmsg.actProj->fpsgetter.updateFPS();
			//保存文本编辑器里的文件
			if(sfmsg.actProj->editor.editmsgs.save)sfmsg.actProj->editor.save();
			//刷新鼠标坐标
			sfmsg.mapuser.setMousePos(SDL_gl_GetMousePos(wins));
			//检查并开启SDL文本输入检测
			if (!SDL_TextInputActive(win))SDL_StartTextInput(win);
			//刷新绘制区数据
			if (sfmsg.mapuser.canvas_changed) 
				sfmsg.mapuser.setVertices(-cameras.getCamera<Camera_2D>("cam")->base_size,
					cameras.getCamera<Camera_2D>("cam")->base_size * -1,
					cameras.getCamera<Camera_2D>("cam")->base_size * 2,
					cameras.getCamera<Camera_2D>("cam")->base_size * 2);
		}

		//退出至项目管理器设置窗口状态
		if (back) {
			if (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN)SDL_SetWindowFullscreen(win, false);//是全屏，退出全屏
			if (SDL_GetWindowFlags(win) & SDL_WINDOW_MAXIMIZED)SDL_RestoreWindow(win);//还原窗口，退出最大化状态
			SDL_SetWindowSize(win, wins.PROJCHOICE.w, wins.PROJCHOICE.h);
			RWV.FlashSize(wins.PROJCHOICE.w, wins.PROJCHOICE.h);
			wins.FlashSize(wins.PROJCHOICE.w, wins.PROJCHOICE.h);
			SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); //窗口启动时自动居中到显示器
			SDL_SetWindowResizable(win, false);
			back = false;
		}
		//帧率控制
		//计算渲染时间
		static double currentFrame = SDL_GetTime() * 1000.0;
		deltaTime = 1000.0 / sfmsg.settings.DRAWfps;
		while (deltaTime > currentFrame - lastFrame) { currentFrame = SDL_GetTime() * 1000.0; /*或者用SDL_Delay();*/ }
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
	}

	sfmsg.saveMsg();
	// SDL资源释放
	ImGui_ImplOpenGL3_Shutdown();// 销毁OpenGL ImGui后端资源
	ImGui_ImplSDL3_Shutdown();// 销毁SDL ImGui后端资源
	ImGui::DestroyContext(); // 销毁ImGui全局UI上下文，释放字体、窗口内存

	SDL_GL_DestroyContext(glContext);
	SDL_DestroyWindow(win);
	SDL_Quit();

	return 0;
}

void TestDrawWinEvents(SDL_Event& event) {
	if (event.type == SDL_EVENT_KEY_DOWN) {
		if (event.key.scancode == SDL_SCANCODE_LCTRL || event.key.scancode == SDL_SCANCODE_RCTRL) {
			sfmsg.mapuser.nsc.CtrlDown = true;
		}
	}
	if (event.type == SDL_EVENT_KEY_UP) {
		if (event.key.scancode == SDL_SCANCODE_LCTRL || event.key.scancode == SDL_SCANCODE_RCTRL) {
			sfmsg.mapuser.nsc.CtrlDown = false;
		}
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
		if (event.button.button == SDL_BUTTON_RIGHT) {
			if (sfmsg.mapuser.nsc.CtrlDown) {
				sfmsg.mapuser.nsc.MouseRightDown = true;
			}
		}
		else if (event.button.button == SDL_BUTTON_LEFT) {
			if (TestMouseInWin(wins) && !sfmsg.mapuser.Empty() && !sfmsg.actProj->th_alrun.load()) sfmsg.mapuser.EditMap(sfmsg.actProj->mapmod.pen, PathSim_MouseEvents::PS_MOUSEDOWM);
		}
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
		if (event.button.button == SDL_BUTTON_RIGHT) {
			sfmsg.mapuser.nsc.MouseRightDown = false;
		}
		else if (event.button.button == SDL_BUTTON_LEFT) {
			if (TestMouseInWin(wins) && !sfmsg.mapuser.Empty() && !sfmsg.actProj->th_alrun.load()) sfmsg.mapuser.EditMap(sfmsg.actProj->mapmod.pen, PathSim_MouseEvents::PS_MOUSEUP);
		}
	}
	if (event.type == SDL_EVENT_MOUSE_MOTION) {
		if (event.button.button == SDL_BUTTON_LEFT) {
			if (TestMouseInWin(wins) && !sfmsg.mapuser.Empty() && !sfmsg.actProj->th_alrun.load()) sfmsg.mapuser.EditMap(sfmsg.actProj->mapmod.pen, PathSim_MouseEvents::PS_MOUSEMOTION);
		}
		if (sfmsg.mapuser.nsc.CtrlDown && sfmsg.mapuser.nsc.MouseRightDown) {
			// 取屏幕上两个点，求1像素对应的世界空间增量
			glm::vec2 w0 = cameras.getCamera<Camera_2D>("cam")->screenToWorld(0, 0);
			glm::vec2 w1 = cameras.getCamera<Camera_2D>("cam")->screenToWorld(1, 1);
			glm::vec2 pixelDeltaWorld = w1 - w0;

			// 鼠标移动多少像素，就乘上这个每像素世界偏移
			float dx_screen = event.motion.xrel;
			float dy_screen = event.motion.yrel;
			glm::vec2 worldDelta = pixelDeltaWorld * glm::vec2(dx_screen, -dy_screen);

			// 相机位置 += 世界位移（你原来用 -=，注意方向）
			sfmsg.mapuser.nsc.pos.x += worldDelta.x;
			sfmsg.mapuser.nsc.pos.y += worldDelta.y;
			// 边界裁剪，让Pos不越界
			sfmsg.mapuser.nsc.pos.x = glm::clamp(sfmsg.mapuser.nsc.pos.x, sfmsg.settings.MAPmotion_range.x, sfmsg.settings.MAPmotion_range.y);
			sfmsg.mapuser.nsc.pos.y = glm::clamp(sfmsg.mapuser.nsc.pos.y, sfmsg.settings.MAPmotion_range.z, sfmsg.settings.MAPmotion_range.w);
			sfmsg.mapuser.canvas_changed = true;
			//std::cout << sfmsg.mapuser.nsc.pos.x<<" "<< sfmsg.mapuser.nsc.pos.y << " "<< sfmsg.mapuser.nsc.lw << " "<< sfmsg.mapuser.nsc.lh << std::endl;
		}
	}
	if (event.type == SDL_EVENT_MOUSE_WHEEL && sfmsg.mapuser.nsc.CtrlDown) {
		sfmsg.mapuser.nsc.zoom += event.wheel.y * 0.1f;
		sfmsg.mapuser.nsc.zoom = glm::clamp(sfmsg.mapuser.nsc.zoom, 0.5f, 2.0f);
		sfmsg.mapuser.nsc.base = 0.5 * sfmsg.mapuser.nsc.zoom;
		sfmsg.mapuser.canvas_changed = true;
	}
}

ImVec2 ToDesktop(const ImVec2& local, ImGuiViewport* vp) { return ImVec2(vp->Pos.x + local.x, vp->Pos.y + local.y); }
void DrawImgProj(SDL_Window* win, ImGuiIO& io, ImGuiViewport* main_vp, bool& run) {
	static ImGuiWindowFlags No_Mo_Re_Ti_Co_Sc = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar/* | ImGuiWindowFlags_MenuBar*/;
	static bool Win_Settings = false;
	static int sel_proj = -1; // 当前选中项目下标
	static bool downbutton = false, nullname = false, samename = false;
	if (flashui.proj) {
		downbutton = false, nullname = false, samename = false;
		Win_Settings = false;
		sel_proj = -1;
		flashui.proj = false;
	}

	ImGui::SetNextWindowViewport(main_vp->ID);
	ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.PROJCHOICE.x, wins.PROJCHOICE.y), main_vp), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(wins.PROJCHOICE.w / 2 , wins.PROJCHOICE.h), ImGuiCond_Always);
	ImGui::Begin("项目管理器", nullptr, No_Mo_Re_Ti_Co_Sc);
	ImGui::BeginChild("项目管理器组", ImVec2((wins.PROJCHOICE.w / 2) / 25 * 24, wins.PROJCHOICE.h / 25 * 20));
	if (ImGui::BeginTable("项目", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp)) {
		ImGui::TableSetupColumn("项目名称");//插入内容
		ImGui::SameLine();

		ImGui::TableSetupColumn("修改时间");
		ImGui::TableHeadersRow();//以标题形式更新内容
		ImGui::TableSetColumnIndex(0); // 切到第0列（项目名称）
		ImGui::Text("项目名称");
		ImGui::SameLine();
		HelpMarker("项目按创建时间排序");
		ImGui::TableSetColumnIndex(1); // 切到第1列（修改时间）
		ImGui::Text("修改时间");

		for (int i = 0; i < sfmsg.getfilenames.getFileNames().size(); ++i) {
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);//在哪列添加
			bool is_selected = (sel_proj == i);
			if (ImGui::Selectable(sfmsg.getfilenames.getFileNames()[i].c_str(), &is_selected)) sel_proj = i;
			// 双击打开判断：ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)
			if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && sel_proj == i) {
				sfmsg.choiceProj(i);
				break;
			}
			ImGui::TableSetColumnIndex(1);
			ImGui::Text(FileTimeToString(std::filesystem::last_write_time(sfmsg.Projpath + sfmsg.getfilenames.getFileNames()[i])).c_str()); // 这里替换成真实修改时间
		}
		ImGui::EndTable();
	}
	ImGui::EndChild();
	if (sel_proj >= 0) {
		if (ImGui::Button("打开")) {
			sfmsg.choiceProj(sel_proj);
		}
		ImGui::SameLine();
		if (ImGui::Button("删除")) {
			sfmsg.delProj(sfmsg.getfilenames.getFileNames()[sel_proj]);
			FILE_CONTROLLER::Delete_Directory(sfmsg.Projpath + sfmsg.getfilenames.getFileNames()[sel_proj]);
			sfmsg.getfilenames.delaFilename(sel_proj);
		}
	}
	if (sfmsg.getfilenames.getFileNames().empty())sel_proj = -1;
	if (ImGui::Button("设置面板"))Win_Settings = true;
	if (ImGui::Button("退出"))run = false;
	ImGui::End();

	ImGui::SetNextWindowViewport(main_vp->ID);
	ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.PROJCHOICE.x + wins.PROJCHOICE.w / 2, wins.PROJCHOICE.y), main_vp), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(wins.PROJCHOICE.w / 2 , wins.PROJCHOICE.h), ImGuiCond_Always);
	ImGui::Begin("项目管理器新建项目组", nullptr, No_Mo_Re_Ti_Co_Sc);
	ImVec2 avail = ImGui::GetContentRegionAvail();
	ImGui::SetWindowFontScale(1.5f);
	ImVec2 btnsize = ImGui::CalcTextSize("创建新项目");
	ImGui::SetCursorPos(ImVec2((avail.x - btnsize.x) / 2 - 20, (avail.y - btnsize.y) / 2 - 60));
	ImGui::Text("创建新项目");
	ImGui::SetWindowFontScale(1.0f);

	ImGui::SetCursorPos(ImVec2((avail.x - btnsize.x) / 2 - 20, (avail.y - btnsize.y) / 2));
	ImGui::SetNextItemWidth(btnsize.x+40);
	ImGui::InputText("##输入项目名称：", &sfmsg.inputname);

	ImGui::SetCursorPos(ImVec2((avail.x - btnsize.x) / 2 - 20, (avail.y - btnsize.y) / 2 + 60));

	if (ImGui::Button("确定##2")) {
		downbutton = false, nullname = false, samename = false;
		if (sfmsg.inputname.empty())nullname = true;
		else if (sfmsg.testSameDirname(sfmsg.inputname))samename = true;
		else downbutton = true;
	}
	if (nullname) {
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
		ImGui::Text("空项目名");
		ImGui::PopStyleColor();
	}
	if (samename) {
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
		ImGui::Text("重复项目名");
		ImGui::PopStyleColor();
	}
	if (downbutton) {
		downbutton = false, nullname = false, samename = false;
		sfmsg.addProj(sfmsg.inputname);
		sfmsg.inputname.clear();
		SDL_SetWindowResizable(win, true);
	}

	ImGui::End();

	if(Win_Settings)DrawSettings(win, io, main_vp, Win_Settings);
}
void DrawImgFunc(SDL_Window* win, ImGuiIO& io, ImGuiViewport* main_vp, bool& back) {
	//ImGui窗口属性修改//在创建窗口（begin）三参加入该标识
	static ImGuiWindowFlags No_Mo_Re_Ti_Co_Sc = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar/* | ImGuiWindowFlags_MenuBar*/;
	static ImGuiWindowFlags No_Mo_Re_Ti_Co_Sc_Me = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_MenuBar;
	static ImGuiWindowFlags No_Mo_Re_Co_Sc = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;

	static bool Win_Editname = false;
	static bool Win_Issave = false;
	static bool Win_Settings = false;
	static bool Win_LuaAPIDoc = false;
	if (flashui.func) {
		Win_Editname = false;
		Win_Issave = false;
		Win_Settings = false;
		Win_LuaAPIDoc = false;
		flashui.func = false;
	}

	ImGui::SetNextWindowViewport(main_vp->ID);
	ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.CHOICE.x, wins.CHOICE.y), main_vp), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(wins.CHOICE.w, wins.CHOICE.h), ImGuiCond_Always);
	ImGui::Begin("功能选择面板", nullptr, No_Mo_Re_Ti_Co_Sc);

	if (ImGui::BeginTabBar("功能选择框")) {
		if (ImGui::BeginTabItem("地图")) {//激活该选项卡，进入下面的事件
			ImGui::BeginChild("地图管理编辑器组", ImVec2(0, 0));
			static int mask{};
			auto map_list = sfmsg.mapuser.GetMapsList();
			int emptymask = 0;
			static char name[32] = {};
			static std::string mapname = {};
			if (flashui.func_map) {
				mask = {};
				for (auto& c : name)c = ' ';
				mapname = {};
				flashui.func_map = false;
			}
			for (int i = 0; i < map_list.size(); ++i) {
				mapname = map_list[i];
				if (mapname.empty())mapname = "未命名";
				ImGui::RadioButton(mapname.c_str(), &mask, i);
				if (mask == i) {
					if (sfmsg.mapuser.draw != mask) {
						sfmsg.mapuser.draw = mask;
						posvecs.clearPoss();
						sfmsg.mapuser.canvas_changed = true;
						std::string str = sfmsg.mapuser.GetMap()->name;
						for (int i = 0; i < 32; ++i) {
							if (str.empty() || i >= str.size()) {
								name[i] = '\0';
								break;
							}
							else name[i] = str[i];
							if (i == 31)name[i] = '\0';
						}
						sfmsg.mapuser.FlashState();
						sfmsg.actProj->mapmod.pen = 0;
						sfmsg.actProj->mapmod.setpens(sfmsg.mapuser.GetMap()->GetPens());
						sfmsg.actProj->almod.atmask = sfmsg.mapuser.getAriMask();
						//算法重置
						sfmsg.actProj->alth_reset();
						sfmsg.actProj->alth_switch(sfmsg.mapuser.GetAri());
						THLOCK();
						sfmsg.actProj->runmsg.clear();
					}
					if (ImGui::InputText("重命名", name, 32)) { 
						std::string namet = name;
						for (int n = 0; n < map_list.size(); ++n) {
							if (map_list[n] == namet)namet = "_" + namet;
						}
						sfmsg.mapuser.GetMap()->name = namet;
					}

					if (!sfmsg.mapuser.GetMap()->IsScript && ImGui::CollapsingHeader("编辑笔刷")) {
						for (int i = 0; i < sfmsg.actProj->mapmod.pens->size(); ++i) {
							ImGui::RadioButton((*sfmsg.actProj->mapmod.pens)[i].name.c_str(), &sfmsg.actProj->mapmod.pen, (*sfmsg.actProj->mapmod.pens)[i].flag);
							if ((*sfmsg.actProj->mapmod.pens)[i].uif == 1) {
								ImGui::SameLine();
								ImGui::InputFloat(("##节点代价输入框" + (*sfmsg.actProj->mapmod.pens)[i].name).c_str(), &(*sfmsg.actProj->mapmod.pens)[i].sav.fSav, 1, 99.9, ((std::string)("%.1f")).c_str());
								if ((*sfmsg.actProj->mapmod.pens)[i].sav.fSav < 1)(*sfmsg.actProj->mapmod.pens)[i].sav.fSav = 1;
								else if ((*sfmsg.actProj->mapmod.pens)[i].sav.fSav > 99.9)(*sfmsg.actProj->mapmod.pens)[i].sav.fSav = 99.9;
							}
						}
					}
					if (!sfmsg.mapuser.GetMap()->IsScript) ImGui::BulletText((*sfmsg.actProj->mapmod.pens)[sfmsg.actProj->mapmod.pen].name.c_str());

					if (ImGui::CollapsingHeader("寻路算法")) {
						for (int i = 0; i < sfmsg.actProj->almod.ats.size(); ++i) {
							if (testMapUseAri(sfmsg.mapuser.GetMap()->mapmask, sfmsg.actProj->almod.ats[i].maps)) {
								if (ImGui::RadioButton(sfmsg.actProj->almod.ats[i].name.c_str(), &sfmsg.actProj->almod.atmask, sfmsg.actProj->almod.ats[i].mask) &&
									sfmsg.actProj->almod.atmask != sfmsg.mapuser.getAriMask()) {
									if (switch_ari(sfmsg.actProj->almod.atmask, sfmsg.actProj->almod.ats[sfmsg.actProj->almod.atmask - 1].IsScript)) logs->AddRemind("算法设置成功");
									else { if (logs)logs->AddRemind("算法设置失败"); }
								}
								ImGui::SameLine();
								HelpMarker(sfmsg.actProj->almod.ats[i].explain.c_str());
								if (sfmsg.actProj->almod.ats[i].IsScript) {
									ImGui::SameLine();
									std::string maker = "这是一个脚本算法，可通过控制->运行或操作->运行\n该脚本地址为：" + sfmsg.actProj->almod.ats[i].scriptPath;
									HelpMarker(maker.c_str());
								}
							}
						}
					}
					if (sfmsg.mapuser.getAriMask() == 0)ImGui::BulletText("未设置");
					else ImGui::BulletText(sfmsg.actProj->almod.ats[sfmsg.mapuser.getAriMask() - 1].name.c_str());//前面加了个圆点

					if (!sfmsg.mapuser.GetMap()->IsScript) {
						if (ImGui::Button("重置")) { sfmsg.mapuser.ResetMap(); sfmsg.actProj->alth_reset(); }
						ImGui::SameLine();
						if (ImGui::Button("导出")) { sfmsg.mapuser.GetMap()->Save(sfmsg.Projpath + sfmsg.nowproj + '/'); }
						ImGui::SameLine();
						if (sfmsg.settings.DRAWobsvalue) {
							if (ImGui::Button("显示代价")) {
								sfmsg.settings.DRAWobsvalue = !sfmsg.settings.DRAWobsvalue;
								sfmsg.mapuser.canvas_changed = true;
							}
						}
						else {
							ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.55f, 0.55f, 1.0f));
							if (ImGui::Button("显示代价")) {
								sfmsg.settings.DRAWobsvalue = !sfmsg.settings.DRAWobsvalue;
								sfmsg.mapuser.canvas_changed = true;
							}
							ImGui::PopStyleColor();
						}
					}
					else {
						if (ImGui::Button("运行")) {
							sfmsg.actProj->lua.luath_stop();
							sfmsg.actProj->lua.cur_path = sfmsg.mapuser.GetMap()->scpath;
							sfmsg.actProj->lua.luath_run();
						}
					}
					ImGui::SameLine();
					if (ImGui::Button("删除")) {
						sfmsg.actProj->alth_reset();
						sfmsg.actProj->alth_switch(nullptr);
						THLOCK();
						sfmsg.actProj->runmsg.clear();
						sfmsg.mapuser.DelMap(sfmsg.mapuser.draw);
						sfmsg.actProj->almod.atmask = 0;
					}
				}
			}
			ImGui::Separator();
			if (ImGui::Button("清空地图")) {
				sfmsg.actProj->mapmod.pen = 0;
				sfmsg.actProj->almod.atmask = sfmsg.mapuser.getAriMask();
				//算法重置
				sfmsg.actProj->alth_reset();
				sfmsg.actProj->alth_switch(nullptr);
				sfmsg.mapuser.Reset();
				THLOCK();
				sfmsg.actProj->runmsg.clear();
				name[0] = '\0';
			}

			ImGui::Separator(); ImGui::Separator();

			if (ImGui::CollapsingHeader("地图类型")) {
				for (int i = 0; i < sfmsg.actProj->mapmod.kinds.size(); ++i) {
					ImGui::RadioButton(sfmsg.actProj->mapmod.kinds[i].kindname.c_str(), &sfmsg.actProj->mapmod.kin, sfmsg.actProj->mapmod.kinds[i].mask);
					ImGui::SameLine();
					HelpMarker(sfmsg.actProj->mapmod.kinds[i].explain.c_str());
					if (sfmsg.actProj->mapmod.kinds[i].IsScript) {
						ImGui::SameLine();
						std::string maker = "这是一个脚本地图类型，仅支持在脚本中修改地图\n该脚本地址为：" + sfmsg.actProj->mapmod.kinds[i].scriptPath;
						HelpMarker(maker.c_str());
					}
				}
			}
			if (sfmsg.actProj->mapmod.kin == 0)ImGui::Text("未设置");
			else ImGui::BulletText(sfmsg.actProj->mapmod.kinds[sfmsg.actProj->mapmod.kin - 1].kindname.c_str());//前面加了个圆点
			if (ImGui::CollapsingHeader("地图生成模式")) {
				for (int i = 0; i < sfmsg.actProj->mapmod.creater.size(); ++i) {
					ImGui::RadioButton(sfmsg.actProj->mapmod.creater[i].createname.c_str(), &sfmsg.actProj->mapmod.cre, sfmsg.actProj->mapmod.creater[i].mask);
				}
			}
			if (sfmsg.actProj->mapmod.cre == 0)ImGui::Text("未设置");
			else ImGui::BulletText(sfmsg.actProj->mapmod.creater[sfmsg.actProj->mapmod.cre - 1].createname.c_str());
			ImGui::Separator();
			if (ImGui::Button("创建地图")) {
				static int createvalue = 0;
				if (flashui.func_cmap) {
					createvalue = 0;
					flashui.func_cmap = false;
				}
				if (create_map(sfmsg.actProj->mapmod.kin, createvalue, sfmsg.actProj->mapmod.kinds[sfmsg.actProj->mapmod.kin - 1].IsScript)) if (logs)logs->AddRemind("创建地图成功");
				else logs->AddRemind("创建地图失败");
			}
			ImGui::SameLine();
			if (ImGui::Button("导入地图")) {
				sfmsg.actProj->editor.filegetmod = 2;
				sfmsg.actProj->editor.filegetter.SetTypeFilters({ ".sav", ".*.sav" });//设置文件后缀过滤，只显示需要的文件
				sfmsg.actProj->editor.filegetter.SetTitle("选择文件");
				sfmsg.actProj->editor.filegetter.SetDirectory(sfmsg.actProj->editor.editmsgs.projectSavPath);
				sfmsg.actProj->editor.filegetter.Open();
			}
			ImGui::EndChild();
			ImGui::EndTabItem();//Begin需与End成对
		}
		if (ImGui::BeginTabItem("控制")) {
			ImGui::BeginChild("运行控制组", ImVec2(0, 0));
			if (sfmsg.mapuser.getAriMask() == 0)ImGui::BulletText("未选择算法");
			else if (sfmsg.actProj->alth_state())ImGui::BulletText((sfmsg.actProj->almod.ats[sfmsg.mapuser.getAriMask() - 1].name + "运行中").c_str());
			else ImGui::BulletText((sfmsg.actProj->almod.ats[sfmsg.mapuser.getAriMask() - 1].name + "待命中").c_str());
			ImGui::Separator();
			if (ImGui::Button("运行")) {
				THLOCK();
				if (sfmsg.actProj->runmsg.findmod != 2) {
					if (sfmsg.mapuser.GetAri() && sfmsg.mapuser.GetAri()->IsScript) {
						outt("test"+ sfmsg.mapuser.GetAri()->scpath);
						sfmsg.actProj->lua.luath_stop();
						sfmsg.actProj->lua.cur_path = sfmsg.mapuser.GetAri()->scpath;
						sfmsg.actProj->lua.luath_run();
					}
					else if (!sfmsg.actProj->th_alrun) {
						THUNLOCK();
						sfmsg.actProj->alth_start();
					}
					outt(sfmsg.actProj->lua.cur_path);
				}
			}
			ImGui::SameLine();
			if (ImGui::Button("单步运行") && sfmsg.mapuser.GetAri() && !sfmsg.mapuser.GetAri()->IsScript) {
				if(sfmsg.actProj->runmsg.findmod != 2) sfmsg.actProj->alth_ronce();
			}
			if (ImGui::Button("暂停") && sfmsg.mapuser.GetAri() && !sfmsg.mapuser.GetAri()->IsScript) {
				THLOCK();
				if (!sfmsg.actProj->th_alpause && sfmsg.actProj->runmsg.findmod != 2) {
					THUNLOCK();
					sfmsg.actProj->alth_pause();
				}
			}
			if (ImGui::Button("重置") && sfmsg.mapuser.GetAri() && !sfmsg.mapuser.GetAri()->IsScript) {
				sfmsg.actProj->alth_reset();
				posvecs.clearPoss();
				sfmsg.mapuser.canvas_changed = true;
				THLOCK();
				sfmsg.actProj->runmsg.clear();
			}
			static int CartonSpeed = 10;
			if (flashui.func_carton) {
				CartonSpeed = 10;
				flashui.func_carton = false;
			}
			ImGui::Text("动画播放速度:");
			if (ImGui::SliderInt("##动画播放速度", &CartonSpeed, 1, sfmsg.settings.ARIsStepMax, "%d")) { sfmsg.actProj->alth_settime(CartonSpeed); }
			ImGui::EndChild();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("设置")) {//激活该选项卡，进入下面的事件
			ImGui::BeginChild("设置组件组", ImVec2(0, 0));
			ImGui::BulletText(("当前项目:" + sfmsg.nowproj).c_str());
			if (ImGui::Button("退出项目")) {
				sfmsg.outputProj();
				flashui.outproj();
				logs = NULL;
				ImGui::EndChild();
				ImGui::EndTabItem();
				ImGui::EndTabBar();
				ImGui::End();
				back = true;
				return;
			}
			if (ImGui::Button("设置面板"))Win_Settings = true;
			if (ImGui::Button("刷新配置")) {
				ImGui::SameLine();
				HelpMarker("将程序配置写入磁盘文件，再通过磁盘文件读取刷新");
				sfmsg.saveMsg();
				sfmsg.loadMsg();
			}
			ImGui::EndChild();
			ImGui::EndTabItem();//Begin需与End成对
		}
		ImGui::EndTabBar();//需成对出现
	}
	ImGui::End();

	ImGui::SetNextWindowViewport(main_vp->ID);
	ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.MSGS.x, wins.MSGS.y), main_vp), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(wins.MSGS.w, wins.MSGS.h), ImGuiCond_Always);
	ImGui::Begin("数据统计面板", nullptr, No_Mo_Re_Ti_Co_Sc);
	if (ImGui::BeginTabBar("数据统计功能选择框")) {
		if (ImGui::BeginTabItem("数据统计")) {//激活该选项卡，进入下面的事件
			ImGui::BeginChild("数据统计组", ImVec2(0, 0));
			if (ImGui::CollapsingHeader("设备信息统计")) {
				ImGui::Text("帧率: %.2f", sfmsg.actProj->fpsgetter.GetSFPS());
				ImGui::Text("内存占用: %.2f MB", GetProcessMemoryMB());
			}
			if (ImGui::CollapsingHeader("寻路数据统计")) {
				if (sfmsg.actProj->runmsg.findmod == 0)ImGui::BulletText("未开始");
				else {
					if (sfmsg.actProj->runmsg.findmod == 1)ImGui::BulletText("寻路进行中");
					else if (sfmsg.actProj->runmsg.findmod == 2) {
						if (sfmsg.actProj->runmsg.getend)ImGui::BulletText("寻路完成");
						else ImGui::BulletText("未寻到路");
					}
					ImGui::Separator();
					ImGui::Text(("线程开始时间:" + sfmsg.actProj->runmsg.timet).c_str());
					THLOCK();
					ImGui::Text("线程耗时(ms):%0.2f", sfmsg.actProj->runmsg.sectime.load());
					THUNLOCK();
					ImGui::Separator();
					if (ImGui::CollapsingHeader("算法信息")) {
						for (int i = 0; i < sfmsg.actProj->runmsg.algmsg.size(); ++i) {
							if (i > 0 && sfmsg.actProj->runmsg.algmsg[i - 1].sameline) ImGui::SameLine();
							ImGui::Text((sfmsg.actProj->runmsg.algmsg[i].name + "%." + std::to_string(sfmsg.actProj->runmsg.algmsg[i].savedigit) + "lf").c_str(),
								sfmsg.actProj->runmsg.algmsg[i].value);
						}
					}
				}
			}
			ImGui::EndChild();
			ImGui::EndTabItem();//Begin需与End成对
		}
		static ImVec4 remcolor = {};
		static ImVec4 logcolor = {};
		if (logs->nclicked_rem)remcolor = {0.8f,0.5f,0.2f,0.862f };
		else remcolor = sfmsg.settings.themeItems[28].color;
		if (logs->nclicked_log)logcolor = { 0.8f,0.5f,0.2f,0.862f };
		else logcolor = sfmsg.settings.themeItems[28].color;
		ImGui::PushStyleColor(ImGuiCol_Tab, remcolor);
		if (ImGui::BeginTabItem("运行日志")) {
			logs->nclicked_rem = false;
			ImGui::BeginChild("运行日志组", ImVec2(0, -50));
			ImGui::SetWindowFontScale(0.65f); // 本窗口全部文字缩小至0.65倍
			ImGuiListClipper clipper;
			clipper.Begin((int)logs->Remind.size(), ImGui::GetTextLineHeight());//信息总条目数
			while (clipper.Step()) {
				for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
					if (i >= logs->GetRemindSize())continue;
					if (i == clipper.DisplayStart) ImGui::TextWrapped(logs->GetRemind(i, true).c_str());//文本可根据窗口尺寸自动排版
					else ImGui::TextWrapped(logs->GetRemind(i).c_str());//文本可根据窗口尺寸自动排版
				}
			}
			if (logs->addnew_rem) {
				ImGui::SetScrollHereY(0.0f);//新增日志时，滚动条跳到末尾
				logs->addnew_rem = false;
			}
			ImGui::EndChild();
			ImGui::EndTabItem();
			if (logs->Remind.empty()) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.55f, 0.55f, 1.0f));
				ImGui::Button("清空");
				ImGui::SameLine();
				ImGui::Button("导出");
				ImGui::PopStyleColor();
			}
			else {
				if (ImGui::Button("清空"))logs->ClearRemind();
				ImGui::SameLine();
				if (ImGui::Button("导出"))logs->SaveRemind(sfmsg.actProj->editor.editmsgs.projectSavPath);
			}
		}
		ImGui::PopStyleColor();
		ImGui::PushStyleColor(ImGuiCol_Tab, logcolor);
		if (ImGui::BeginTabItem("脚本输出")) {
			logs->nclicked_log = false;
			ImGui::BeginChild("脚本输出组", ImVec2(0, -50));
			ImGui::SetWindowFontScale(0.65f); // 本窗口全部文字缩小至0.65倍
			ImGuiListClipper clipper;
			clipper.Begin((int)logs->Log.size(), ImGui::GetTextLineHeight());//信息总条目数
			while (clipper.Step()) {
				for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
					if (i >= logs->GetLogSize())continue;
					if (i == clipper.DisplayStart) ImGui::TextWrapped(logs->GetLog(i, true).c_str());//文本可根据窗口尺寸自动排版
					else ImGui::TextWrapped(logs->GetLog(i).c_str());//文本可根据窗口尺寸自动排版
				}
			}
			if (logs->addnew_log) {
				ImGui::SetScrollHereY(0.0f);//新增日志时，滚动条跳到末尾
				logs->addnew_log = false;
			}
			ImGui::EndChild();
			ImGui::EndTabItem();
			if (logs->Log.empty()) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.55f, 0.55f, 1.0f));
				ImGui::Button("清空");
				ImGui::PopStyleColor();
			}
			else {
				if (ImGui::Button("清空"))logs->ClearLog();
			}
		}
		ImGui::PopStyleColor();
		ImGui::EndTabBar();//需成对出现
	}
	ImGui::End();

	ImGui::SetNextWindowViewport(main_vp->ID);
	ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.EDITOR.x, wins.EDITOR.y), main_vp), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(wins.EDITOR.w, wins.EDITOR.h), ImGuiCond_Always);
	ImGui::Begin("文本编辑面板", nullptr, No_Mo_Re_Ti_Co_Sc_Me);
	if (ImGui::BeginMenuBar()) {
		if (ImGui::BeginMenu("文件")) {
			if (ImGui::BeginMenu("新建")) {
				if (ImGui::MenuItem("lua")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "lua"; }
				if (ImGui::MenuItem("cpp")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "cpp"; }
				if (ImGui::MenuItem("hpp")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "hpp"; }
				if (ImGui::MenuItem("h"))   { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "h"; }
				if (ImGui::MenuItem("json")){ Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "json"; }
				if (ImGui::MenuItem("txt")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "txt"; }
				if (ImGui::MenuItem("vert")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "vert"; }
				if (ImGui::MenuItem("geom")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "geom"; }
				if (ImGui::MenuItem("frag")) { Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = true; sfmsg.actProj->editor.editmsgs.Createkind = "frag"; }
				ImGui::EndMenu();
			}
			ImGui::Separator();
			if (sfmsg.actProj->editor.tabs.empty() || sfmsg.actProj->editor.actTab < 0) {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
				ImGui::MenuItem("保存当前文件");
				ImGui::MenuItem("关闭当前文件");
				ImGui::PopStyleColor();
			}
			else {
				if (ImGui::MenuItem("保存当前文件"))sfmsg.actProj->editor.editmsgs.save = true;
				if (sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].isLua && ImGui::MenuItem("导出C++文件"))sfmsg.actProj->editor.editmsgs.savToCPP = true;
				if (ImGui::MenuItem("关闭当前文件")) {
					if (sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].isModified) { Win_Issave = true; }
					sfmsg.actProj->editor.editmsgs.close = true;
				}
			}
			if (ImGui::MenuItem("导入")) {
				sfmsg.actProj->editor.filegetmod = 1;
				sfmsg.actProj->editor.filegetter.SetTypeFilters({ ".cpp",".h",".hpp",".c",".json",".lua",".txt",".vert",".geom",".frag" });//设置文件后缀过滤，只显示需要的文件
				sfmsg.actProj->editor.filegetter.SetTitle("选择文件");
				sfmsg.actProj->editor.filegetter.SetDirectory(sfmsg.actProj->editor.editmsgs.projectSavPath);
				sfmsg.actProj->editor.filegetter.Open();
			}
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("操作")) {
			if (!sfmsg.actProj->editor.tabs.empty() && sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].isLua) {
				if (ImGui::MenuItem("运行")) {
					sfmsg.actProj->editor.saveall();
					sfmsg.actProj->lua.luath_stop();
					sfmsg.actProj->lua.cur_path.clear();
					sfmsg.actProj->lua.luath_run();
				}
				if (!sfmsg.actProj->lua.get_run()) {
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
					ImGui::MenuItem("停止");
					ImGui::PopStyleColor();
				}
				else {
					if (ImGui::MenuItem("停止")) {
						sfmsg.actProj->lua.luath_stop();
						sfmsg.actProj->lua.luath_operate();
					}
				}
				if (!sfmsg.actProj->lua.get_error()) {
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
					ImGui::MenuItem("重载");
					ImGui::PopStyleColor();
				}
				else {
					if (ImGui::MenuItem("重载")) {
						sfmsg.actProj->lua.cur_path.clear();
						sfmsg.actProj->lua.luath_rerun();
						sfmsg.actProj->lua.luath_operate();
					}
				}
				ImGui::Separator(); // 分割线，分组好看
				if (sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].editor.CanUndo()) {
					if (ImGui::MenuItem("撤销"))sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].editor.Undo();
				}
				else {
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
					ImGui::MenuItem("撤销");
					ImGui::PopStyleColor();
				}
				if (sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].editor.CanRedo()) {
					if (ImGui::MenuItem("取消撤销"))sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].editor.Redo();
				}
				else {
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
					ImGui::MenuItem("取消撤销");
					ImGui::PopStyleColor();
				}
			}
			else {
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
				ImGui::MenuItem("运行");
				ImGui::MenuItem("停止");
				ImGui::MenuItem("重载");
				ImGui::Separator();
				ImGui::MenuItem("撤销");
				ImGui::MenuItem("取消撤销");
				ImGui::PopStyleColor();
			}
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("帮助")) {
			static bool apilistopen = false;
			if (apilistopen = ImGui::MenuItem("脚本接口表"), ImGui::SameLine(), HelpMarker("查看程序注册进脚本的接口说明表"), apilistopen) Win_LuaAPIDoc = true;
			ImGui::EndMenu();
		}
		ImGui::EndMenuBar();
	}
	if (!sfmsg.actProj->editor.tabs.empty()) {
		if (ImGui::BeginTabBar("文本编辑框")) {
			for (int i = 0; i < sfmsg.actProj->editor.tabs.size(); ++i) {
				if (ImGui::BeginTabItem((sfmsg.actProj->editor.tabs[i].name + '.' + sfmsg.actProj->editor.tabs[i].lang + "##" + std::to_string(i)).c_str())) {
					sfmsg.actProj->editor.actTab = i;
					ImGui::EndTabItem();//Begin需与End成对
				}
			}
			ImGui::EndTabBar();//需成对出现
		}
		sfmsg.actProj->editor.draw();
	}
	ImGui::End();

	try {
		sfmsg.actProj->editor.filegetter.SetWindowPos(wins.DRAW.x, wins.DRAW.y);
		sfmsg.actProj->editor.filegetter.SetWindowSize(wins.DRAW.w, wins.DRAW.h);
		sfmsg.actProj->editor.filegetter.Display();
		if (sfmsg.actProj->editor.filegetter.HasSelected()) {
			std::filesystem::path path = sfmsg.actProj->editor.filegetter.GetSelected();
			if (sfmsg.actProj->editor.filegetmod == 1)sfmsg.actProj->editor.load(GTU(path.string()));
			else if (sfmsg.actProj->editor.filegetmod == 2) {
				std::ifstream ifs(path.string(), std::ios::binary);
				if (ifs.is_open()) {
					std::string name;
					int size = 0;
					ifs.read((char*)&size, sizeof(size));
					name.resize(size);
					ifs.read(&name[0], size);

					int mask = 0;
					ifs.read((char*)&mask, sizeof(mask));

					if (load_map(mask, ifs, name)) {
						logs->AddRemind("地图导入成功");
						sfmsg.mapuser.canvas_changed = true;
					}
					else logs->AddRemind("地图文件导入失败");

					ifs.close();
				}
				else logs->AddRemind("地图文件打开失败");
			}
			sfmsg.actProj->editor.filegetter.ClearSelected();//清除选中状态
			sfmsg.actProj->editor.filegetter.Close();
		}
	}
	catch (const std::filesystem::filesystem_error& e) {
		logs->AddRemind(std::string("异常：") + e.what());
	}
	catch (...) { logs->AddRemind(std::string("错误：发生位置在ImGuiFileDialog::Instance()->Display...")); }

	if (sfmsg.actProj->editor.editmsgs.Createnew) {
		if (!Win_Editname) { sfmsg.actProj->editor.editmsgs.Createnew = false; sfmsg.actProj->editor.editmsgs.Createkind = ""; }
		else {
			ImGui::SetNextWindowViewport(main_vp->ID);
			ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.NAMESETTER.x, wins.NAMESETTER.y), main_vp), ImGuiCond_Always);
			ImGui::SetNextWindowSize(ImVec2(wins.NAMESETTER.w, wins.NAMESETTER.h), ImGuiCond_Always);
			ImGui::OpenPopup("命名框");
			if (ImGui::BeginPopupModal("命名框", &Win_Editname, No_Mo_Re_Co_Sc)) {
				ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPos().x, ImGui::GetCursorPos().y));//设置下一个控件渲染位置
				ImGui::SetNextItemWidth(wins.NAMESETTER.w - 40);//设置宽度，仅对下一个控件生效
				ImGui::InputText("##给文件命名：", &sfmsg.actProj->editor.inputname);
				static bool downbutton = false, nullname = false, samename = false;
				if (flashui.func_button) {
					downbutton = false, nullname = false, samename = false;
					flashui.func_button = false;
				}
				if (ImGui::Button("确定##1")) {
					nullname = samename = downbutton = false;
					if (sfmsg.actProj->editor.inputname.empty())nullname = true;
					else if (GET_FILE_NAMES::testSameFilename(sfmsg.actProj->editor.editmsgs.projectSavPath, sfmsg.actProj->editor.inputname, sfmsg.actProj->editor.editmsgs.Createkind) ||
						sfmsg.actProj->editor.testSameFilename(sfmsg.actProj->editor.inputname))samename = true;
					else downbutton = true;
				}
				if (nullname) {
					ImGui::SameLine();
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
					ImGui::Text("空文件名");
					ImGui::PopStyleColor();
				}
				if (samename) {
					ImGui::SameLine();
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
					ImGui::Text("重复名称");
					ImGui::PopStyleColor();
				}
				if (downbutton) {
					nullname = samename = downbutton = Win_Editname = sfmsg.actProj->editor.editmsgs.Createnew = false;
					sfmsg.actProj->editor.add(sfmsg.actProj->editor.editmsgs.Createkind, sfmsg.actProj->editor.inputname);
					if (!SDL_TextInputActive(win))SDL_StartTextInput(win);
					sfmsg.actProj->editor.editmsgs.Createkind.clear();
					sfmsg.actProj->editor.inputname.clear();
				}
				ImGui::EndPopup();
			}
		}
	}
	if (sfmsg.actProj->editor.editmsgs.close) {
		if (sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].isModified) {
			if (!Win_Issave) { sfmsg.actProj->editor.editmsgs.close = false; }
			else {
				ImGui::SetNextWindowViewport(main_vp->ID);
				ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.FILESAVER.x, wins.FILESAVER.y), main_vp), ImGuiCond_Always);
				ImGui::SetNextWindowSize(ImVec2(wins.FILESAVER.w, wins.FILESAVER.h), ImGuiCond_Always);
				ImGui::OpenPopup("是否保存文件？");
				if (ImGui::BeginPopupModal("是否保存文件？", &Win_Issave, No_Mo_Re_Co_Sc)) {
					if (ImGui::Button("是", ImVec2(80, 0))) {
						sfmsg.actProj->editor.save();
						logs->AddRemind("文件" + sfmsg.actProj->editor.erase() + "已关闭");
						Win_Issave = sfmsg.actProj->editor.editmsgs.close = false;
					}
					// 计算：可用区域宽度 - 按钮宽度，作为新的X起始坐标
					float availWidth = ImGui::GetContentRegionAvail().x;
					ImGui::SameLine(ImGui::GetCursorPosX() + availWidth - 80);//80是按钮宽度
					if (ImGui::Button("否", ImVec2(80, 0))) {
						sfmsg.actProj->editor.tabs[sfmsg.actProj->editor.actTab].isModified = false;
						logs->AddRemind("文件" + sfmsg.actProj->editor.erase() + "已关闭");
						Win_Issave = sfmsg.actProj->editor.editmsgs.close = false;
					}
					ImGui::EndPopup();
				}
			}
		}
		else {
			logs->AddRemind("文件" + sfmsg.actProj->editor.erase() + "已关闭");
			sfmsg.actProj->editor.editmsgs.close = false;
		}
	}
	if (Win_LuaAPIDoc)DrawLuaApiList(win, io, Win_LuaAPIDoc);
	if (Win_Settings)DrawSettings(win, io, main_vp, Win_Settings);
}
void DrawSettings(SDL_Window* win, ImGuiIO& io, ImGuiViewport* main_vp, bool& draw) {
	static ImGuiWindowFlags No_Mo_Re_Ti_Co_Sc = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar/* | ImGuiWindowFlags_MenuBar*/;

	static int selectedSettingIdx = 0;
	if (flashui.set) {
		selectedSettingIdx = 0;
		flashui.set = false;
	}

	ImGui::SetNextWindowViewport(main_vp->ID);
	ImGui::SetNextWindowPos(ToDesktop(ImVec2(wins.SETTINGS.x, wins.SETTINGS.y), main_vp), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(wins.SETTINGS.w, wins.SETTINGS.h), ImGuiCond_Always);
	ImGui::OpenPopup("设置调试框");
	if (ImGui::BeginPopupModal("设置调试框", nullptr, No_Mo_Re_Ti_Co_Sc)) {
		ImGui::BeginChild("##左种类标签", ImVec2(wins.SETTINGS.w / 4, -50), true);
		{
			if (ImGui::Selectable("界面与渲染", selectedSettingIdx == 0)) selectedSettingIdx = 0;
			if (ImGui::Selectable("颜色配置", selectedSettingIdx == 1)) selectedSettingIdx = 1;
			if (ImGui::Selectable("相机", selectedSettingIdx == 2)) selectedSettingIdx = 2;
			if (ImGui::Selectable("地图", selectedSettingIdx == 3)) selectedSettingIdx = 3;
			if (ImGui::Selectable("算法", selectedSettingIdx == 4)) selectedSettingIdx = 4;
			if (ImGui::Selectable("日志", selectedSettingIdx == 5)) selectedSettingIdx = 5;
			if (ImGui::Selectable("版本与关于", selectedSettingIdx == 6)) selectedSettingIdx = 6;
			if (ImGui::Selectable("指南", selectedSettingIdx == 7)) selectedSettingIdx = 7;
		}
		ImGui::EndChild();
		ImGui::SameLine();
		ImGui::BeginChild("##右详细选项", ImVec2(0, 0), true);
		{
			static bool setstest = false;
			if (selectedSettingIdx == 0) {
				static int bnOn_off = sfmsg.settings.DRAWbacknets;
				static int synm = sfmsg.settings.DRAWsyn;

				ImGui::Text("UI");

				ImGui::Separator();

				ImGui::Text("UI模式"); ImGui::SameLine(); HelpMarker("修改此项会重置UI颜色值"); ImGui::SameLine();
				static const char* names[3] = { "深色","浅色","复古" };
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::Combo("##UI模式", &sfmsg.settings.UImod, names, IM_ARRAYSIZE(names))) {
					if (sfmsg.settings.UImod == 0)ImGui::StyleColorsDark();
					else if (sfmsg.settings.UImod == 1)ImGui::StyleColorsLight();
					else if (sfmsg.settings.UImod == 2)ImGui::StyleColorsClassic();
					setstest = true;
				}
				ImGui::Text("UI缩放"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::SliderFloat("##设置UI比例", &sfmsg.settings.UIzoom, 0.5, 2, "%0.2f")) {
					io.FontGlobalScale = sfmsg.settings.UIzoom;
					setstest = true;
				}

				ImGui::Separator();
				ImGui::Separator();

				ImGui::Text("渲染");

				ImGui::Separator();

				ImGui::Text("帧率"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputInt("##设置帧率", &sfmsg.settings.DRAWfps, 1)) {
					if (sfmsg.settings.DRAWfps < 1)sfmsg.settings.DRAWfps = 1;
					else if (sfmsg.settings.DRAWfps > 2000)sfmsg.settings.DRAWfps = 2000;
					setstest = true;
				}
				ImGui::Text("垂直同步"); ImGui::SameLine();
				static const char* names3[2] = { "关","开" };
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::Combo("##垂直同步开关", &synm, names3, IM_ARRAYSIZE(names3))) {
					if (synm == 0) {
						sfmsg.settings.DRAWsyn = false;
						SDL_GL_SetSwapInterval(0);
					}
					else if (synm == 1) {
						sfmsg.settings.DRAWsyn = true;
						SDL_GL_SetSwapInterval(1);
					}
					setstest = true;
				}

				ImGui::Separator();
				ImGui::Separator();

				ImGui::Text("绘图");

				ImGui::Separator();

				ImGui::Text("绘制背景网格"); ImGui::SameLine();
				static const char* names1[2] = { "关","开" };
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::Combo("##绘制背景网格开关", &bnOn_off, names1, IM_ARRAYSIZE(names1))) {
					if (bnOn_off == 0)sfmsg.settings.DRAWbacknets = false;
					else if (bnOn_off == 1)sfmsg.settings.DRAWbacknets = true;
					setstest = true;
				}
				ImGui::Text("绘制线宽"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if(ImGui::InputFloat("##设置线宽", &sfmsg.settings.DRAWline_size, 0.5f, 2.0f, "%.1f")) setstest = true;
			}
			else if (selectedSettingIdx == 1) {
				ImGui::Text("UI控件颜色设置");
				ImGui::Separator();

				constexpr size_t ThemeColorCount = IM_ARRAYSIZE(sfmsg.settings.themeItems);
				ImGuiStyle& style = ImGui::GetStyle();
				for (int i = 0; i < ThemeColorCount; ++i) {
					ImGui::Text(sfmsg.settings.themeItems[i].name.c_str()); ImGui::SameLine();

					ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
					ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);

					std::string name = (std::string)("##设置") + sfmsg.settings.themeItems[i].name;
					if (ImGui::ColorEdit4(name.c_str(), (float*)&sfmsg.settings.themeItems[i].color, ImGuiColorEditFlags_AlphaBar)) {
						style.Colors[sfmsg.settings.themeItems[i].idx] = sfmsg.settings.themeItems[i].color;
						setstest = true;
					}

				}
				if (ImGui::Button("重置UI颜色")) {
					sfmsg.settings.flash_uicolor();
					setstest = true;
				}

				ImGui::Separator();
				ImGui::Separator();
				ImGui::Text("渲染图形颜色设置");
				ImGui::Separator();

				constexpr size_t DrawColorCount = IM_ARRAYSIZE(sfmsg.settings.drawItems);
				for (int i = 0; i < DrawColorCount; ++i) {
					ImGui::Text(sfmsg.settings.drawItems[i].name.c_str()); ImGui::SameLine();

					ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
					ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);

					std::string name = (std::string)("##设置") + sfmsg.settings.drawItems[i].name;
					if (ImGui::ColorEdit4(name.c_str(), (float*)&sfmsg.settings.drawItems[i].color, ImGuiColorEditFlags_AlphaBar)) {
						if (!sfmsg.nowproj.empty() && sfmsg.mapuser.CanDraw())sfmsg.mapuser.canvas_changed = true;
						setstest = true;
					}
				}

				if (ImGui::Button("重置图形颜色")) {
					sfmsg.settings.flash_drawcolor();
					setstest = true;
				}
			}
			else if (selectedSettingIdx == 2) {
				static bool cztest = false;
				static bool cmtest = false;

				ImGui::Text("相机缩放范围"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("最小值##相机缩放最小值", &sfmsg.settings.CAMzoom_range.x, 0.1f, 0.5f, "%.1f")) {
					if (sfmsg.settings.CAMzoom_range.x + 0.1f > sfmsg.settings.CAMzoom_range.y)sfmsg.settings.CAMzoom_range.x = sfmsg.settings.CAMzoom_range.y - 0.1f;
					else if (sfmsg.settings.CAMzoom_range.x < 0.005f)sfmsg.settings.CAMzoom_range.x = 0.005f;
					cztest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("最大值##相机缩放最大值", &sfmsg.settings.CAMzoom_range.y, 0.1f, 0.5f, "%.1f")) {
					if (sfmsg.settings.CAMzoom_range.y - 0.1f < sfmsg.settings.CAMzoom_range.x)sfmsg.settings.CAMzoom_range.y = sfmsg.settings.CAMzoom_range.x + 0.1f;
					else if (sfmsg.settings.CAMzoom_range.y > 50)sfmsg.settings.CAMzoom_range.y = 50.0f;
					cztest = true;
				}
				if (cztest) {
					cztest = false;
					cameras.flashZoomRange("cam", sfmsg.settings.CAMzoom_range);
					setstest = true;
				}
				ImGui::Text("相机移动范围"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("左边界##相机移动左边界", &sfmsg.settings.CAMmotion_range.x, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.CAMmotion_range.x > -1)sfmsg.settings.CAMmotion_range.x = -1;
					cmtest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("右边界##相机移动右边界", &sfmsg.settings.CAMmotion_range.y, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.CAMmotion_range.y < 1)sfmsg.settings.CAMmotion_range.y = 1;
					cmtest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("上边界##相机移动上边界", &sfmsg.settings.CAMmotion_range.z, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.CAMmotion_range.z > -1)sfmsg.settings.CAMmotion_range.z = -1;
					cmtest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("下边界##相机移动下边界", &sfmsg.settings.CAMmotion_range.w, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.CAMmotion_range.w < 1)sfmsg.settings.CAMmotion_range.w = 1;
					cmtest = true;
				}
				if (cmtest) {
					cmtest = false;
					cameras.flashMotionRange("cam", sfmsg.settings.CAMmotion_range);
					setstest = true;
				}
			}
			else if (selectedSettingIdx == 3) {
				static bool mdtest = false;

				ImGui::Text("地图绘制边长"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("##地图绘制边长", &sfmsg.settings.WORLDrange, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.WORLDrange < 2)sfmsg.settings.WORLDrange = 2;
					mdtest = true;
				}
				if (mdtest) {
					mdtest = false;
					cameras.flashSize("cam", sfmsg.settings.WORLDrange, wins.DRAW.w, wins.DRAW.h);
					setstest = true;
				}
				ImGui::Text("地图移动范围"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("左边界##地图移动左边界", &sfmsg.settings.MAPmotion_range.x, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.MAPmotion_range.x > -1)sfmsg.settings.MAPmotion_range.x = -1;
					setstest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("右边界##地图移动右边界", &sfmsg.settings.MAPmotion_range.y, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.MAPmotion_range.y < 1)sfmsg.settings.MAPmotion_range.y = 1;
					setstest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("上边界##地图移动上边界", &sfmsg.settings.MAPmotion_range.z, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.MAPmotion_range.z > -1)sfmsg.settings.MAPmotion_range.z = -1;
					setstest = true;
				}
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputFloat("下边界##地图移动下边界", &sfmsg.settings.MAPmotion_range.w, 1.0f, 5.0f, "%.1f")) {
					if (sfmsg.settings.MAPmotion_range.w < 1)sfmsg.settings.MAPmotion_range.w = 1;
					setstest = true;
				}
			}
			else if (selectedSettingIdx == 4) {
				ImGui::Text("每秒算法步上限"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputInt("##算法每秒步上限", &sfmsg.settings.ARIsStepMax, 1)) {
					if (sfmsg.settings.ARIsStepMax < 1)sfmsg.settings.ARIsStepMax = 1;
					else if (sfmsg.settings.ARIsStepMax > 10000)sfmsg.settings.ARIsStepMax = 10000;
					setstest = true;
				}
				ImGui::Text("每秒算法信息同步频率"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputInt("##每秒算法信息同步频率", &sfmsg.settings.ARIsMsgSynn, 1)) {
					if (sfmsg.settings.ARIsMsgSynn < 1)sfmsg.settings.ARIsMsgSynn = 1;
					else if (sfmsg.settings.ARIsMsgSynn > 1000)sfmsg.settings.ARIsMsgSynn = 1000;
					setstest = true;
				}
			}
			else if (selectedSettingIdx == 5) {
				static int mask = sfmsg.settings.LOGvolsave;

				ImGui::Text("日志最大缓存"); ImGui::SameLine();
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::InputInt("##输入日志最大缓存", &sfmsg.settings.LOGmaxsize, 1)) {
					if (sfmsg.settings.LOGmaxsize > 5000)sfmsg.settings.LOGmaxsize = 5000;
					else if (sfmsg.settings.LOGmaxsize < 100)sfmsg.settings.LOGmaxsize = 100;
					setstest = true;
				}
				ImGui::Text("日志退出自动保存"); ImGui::SameLine();
				static const char* nfnames[2] = { "关","开" };
				ImGui::SetCursorPosX(wins.SETTINGS.w / 8 * 3);
				ImGui::SetNextItemWidth(wins.SETTINGS.w / 4);
				if (ImGui::Combo("##日志自动保存开关", &mask, nfnames, IM_ARRAYSIZE(nfnames))) {
					if (mask == 0)sfmsg.settings.LOGvolsave = false;
					else if (mask == 1)sfmsg.settings.LOGvolsave = true; 
					setstest = true;
				}
			}
			else if (selectedSettingIdx == 6) {
				static bool loaded = false;
				static bool Isok = false;
				if (!loaded) {
					std::string err = {};
					if (!loadPathSimAbout(UTG("./config/PathSim_About.json"), PSAbout, &err)) { logs->AddRemind("项目介绍文档加载失败：" + err); }
					else Isok = true;
					loaded = true;
				}
				if (Isok) {
					ImGui::TextWrapped(PSAbout.title.c_str());
					ImGui::TextWrapped(PSAbout.subtitle.c_str());
					ImGui::TextWrapped(("版本：" + PSAbout.version).c_str());
					ImGui::TextWrapped(("状态：" + PSAbout.status).c_str());
					ImGui::TextWrapped(("作者：" + PSAbout.author).c_str());
					ImGui::TextWrapped(("平台：" + PSAbout.platform).c_str());
					ImGui::Text(" ");
					ImGui::TextWrapped(("  " + PSAbout.summary).c_str());
					ImGui::Text(" ");
					for (auto& s : PSAbout.description)ImGui::TextWrapped(("  " + s).c_str());
					ImGui::Text(" ");
					for (auto& psaf : PSAbout.features) {
						ImGui::BulletText(psaf.title.c_str());
						ImGui::TextWrapped(("  " + psaf.text).c_str());
					}
					ImGui::Text(" ");
					ImGui::Text("技术栈");
					if (ImGui::BeginTable("tech_stack_table", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
						ImGui::TableSetupColumn("名称", ImGuiTableColumnFlags_WidthFixed, 220.0f);
						ImGui::TableSetupColumn("作用", ImGuiTableColumnFlags_WidthStretch);
						ImGui::TableHeadersRow();
						for (auto& psat : PSAbout.tech_stack) {//参数
							ImGui::TableNextRow();
							ImGui::TableSetColumnIndex(0);//在哪列添加
							ImGui::Text(psat.name.c_str());
							ImGui::TableSetColumnIndex(1);
							ImGui::TextWrapped(psat.role.c_str());
						}
						ImGui::EndTable();
					}
					ImGui::Text(" ");
					ImGui::TextWrapped("如有bug请联系");
					ImGui::TextWrapped("  zz1520370699@gmail.com");
					ImGui::TextWrapped("  2801967206@qq.com");
					ImGui::Text(" ");
					ImGui::TextWrapped("致谢");
					for (auto& s : PSAbout.credits)ImGui::TextWrapped(("  " + s).c_str());
					ImGui::Text(" ");
					ImGui::TextWrapped(PSAbout.license.c_str());
					ImGui::TextWrapped(PSAbout.copyright.c_str());
				}
				else {
					ImGui::TextWrapped("PathSim  寻路模拟器");
					ImGui::TextWrapped("版本：1.0");
					ImGui::TextWrapped("状态：开发版");
					ImGui::TextWrapped("作者：zeray");
					ImGui::TextWrapped("平台：Windows / MSVC");
					ImGui::Text(" ");
					ImGui::TextWrapped("  PathSim 是一个可视化寻路模拟器。它将地图编辑、寻路算法、运行统计和 Lua 脚本扩展集中在同一个程序中，适合用来学习、调试和观察寻路算法");
					ImGui::Text(" ");
					ImGui::TextWrapped("  你可以创建不同类型的地图，选择内置算法或编写 Lua 脚本，观察寻路路径、探索区域和运行统计");
					ImGui::Text(" ");
					ImGui::TextWrapped("程序使用 SDL3 和 OpenGL 3.3 进行渲染，使用 Dear ImGui 构建界面，并内置 Lua 5.4 与 sol2 脚本支持");
					ImGui::Text(" ");
					ImGui::TextWrapped("主要功能");
					ImGui::TextWrapped(" 地图编辑：支持正方形、等轴测、六边形、导航图和导航网格");
					ImGui::TextWrapped(" 寻路算法：内置 BFS、Dijkstra、A * 、JPS、HPA * 、Lazy Theta * 、D * Lite、流场等算法，也支持脚本算法");
					ImGui::TextWrapped(" 脚本扩展：Lua 脚本可以读写地图、控制算法、创建实体、注入绘制内容和保存配置");
					ImGui::TextWrapped(" 可视化调试：支持运行、暂停、单步、查看路径和探索区域，并读取运行统计");
					ImGui::Text(" ");
					ImGui::TextWrapped("技术栈");
					ImGui::TextWrapped("  C++17、SDL3、OpenGL 3.3、Dear ImGui、Lua 5.4、sol2、Clipper2、FreeType、nlohmann / json、glm");
					ImGui::Text(" ");
					ImGui::TextWrapped("如有bug请联系");
					ImGui::TextWrapped("  zz1520370699@gmail.com");
					ImGui::TextWrapped("  2801967206@qq.com");
					ImGui::Text(" ");
					ImGui::TextWrapped("致谢");
					ImGui::TextWrapped("  感谢 SDL3、Dear ImGui、Lua、sol2、Clipper2、FreeType 等开源项目");
					ImGui::Text(" ");
					ImGui::TextWrapped("Copyright(c) zeray");
				}
			}
			else if (selectedSettingIdx == 7) {
				static bool loaded = false;
				static bool Isok = false;
				if (!loaded) {
					std::string err = {};
					if (!loadPathSimGuide(UTG("./config/PathSim_Guide.json"), PSGuide, &err)) { logs->AddRemind("项目教程文档加载失败：" + err); }
					else Isok = true;
					loaded = true;
				}
				if (Isok) {
					ImGui::TextWrapped((PSGuide.title + "  (" + PSGuide.language + ")").c_str());
					ImGui::TextWrapped(PSGuide.summary.c_str());
					ImGui::Text(" ");
					ImGui::BeginTabBar("项目使用指南分类框");
					for (const auto& psgs : PSGuide.sections) {
						if (ImGui::BeginTabItem(psgs.title.c_str())) {
							ImGui::TextWrapped(psgs.summary.c_str());
							ImGui::Separator(); ImGui::Separator();
							for (auto& psgt : psgs.topics) {
								ImGui::BulletText(psgt.title.c_str());
								ImGui::Separator();
								ImGui::Text(" ");
								for (auto& s : psgt.body)ImGui::TextWrapped(("  " + s).c_str());
								ImGui::Text(" ");
								if (!psgt.steps.empty()) {
									ImGui::Text("步骤");
									for (auto& s : psgt.steps)ImGui::TextWrapped(("  " + s).c_str());
								}
								ImGui::Text(" ");
								if (!psgt.tips.empty()) {
									ImGui::Text("注意");
									for (auto& s : psgt.tips)ImGui::TextWrapped(("  " + s).c_str());
								}
								ImGui::Text(" ");
								if (!psgt.examples.empty()) {
									ImGui::Text("举例");
									for (auto& s : psgt.examples)ImGui::TextWrapped(("  " + s).c_str());
								}
								ImGui::Separator();
							}
							ImGui::EndTabItem();
						}
					}
					ImGui::EndTabBar();
				}
				else { ImGui::Text("指南文档缺失"); }
			}
			if (setstest) {
				sfmsg.saveSettings();
				setstest = false;
			}
		}
		ImGui::EndChild();
		ImGui::SetCursorPosY(ImGui::GetItemRectSize().y - 30);
		if (ImGui::Button("返回##1")) {
			selectedSettingIdx = 0;
			draw = false;
		}
		ImGui::EndPopup();
	}
}
void DrawLuaApiList(SDL_Window* win, ImGuiIO& io, bool&open) {
	static bool loaded = false;
	if (!loaded) {
		std::string err = {};
		if (!loadLuaAPIDocs(UTG("./config/PathSim_LuaAPI.json"), lapiDoc, &err)) logs->AddRemind("Lua API文档加载失败：" + err);
		loaded = true;
	}
	ImGui::Begin("Lua 注册接口表", &open, ImGuiWindowFlags_NoScrollbar); 
	ImGui::BeginChild("地图管理编辑器组", ImVec2(0, 0));

	ImGui::TextWrapped(lapiDoc.meta.title.c_str());
	ImGui::TextWrapped(lapiDoc.meta.source.c_str());
	ImGui::TextWrapped(("接口数量:" + std::to_string(lapiDoc.meta.function_count)).c_str());
	ImGui::Text("");
	ImGui::Separator();
	ImGui::Text("");
	ImGui::TextWrapped(("  " + lapiDoc.meta.conventions["table_index"]).c_str());
	ImGui::TextWrapped(("  " + lapiDoc.meta.conventions["optional"]).c_str());
	ImGui::TextWrapped(("  " + lapiDoc.meta.conventions["returns"]).c_str());
	ImGui::TextWrapped(("  " + lapiDoc.meta.conventions["side_effect"]).c_str());
	ImGui::TextWrapped(("  " + lapiDoc.meta.conventions["types"]).c_str());
	ImGui::Text("");
	ImGui::Separator(); ImGui::Separator();
	ImGui::BeginTabBar("脚本接口分类框");
	for (const auto& group : lapiDoc.groups) {
		if (ImGui::BeginTabItem(group.title.c_str())) {
			ImGui::TextWrapped(group.description.c_str());
			ImGui::Separator();
			for (const auto& fn : group.functions) {
				ImGui::BulletText(fn.name.c_str());// fn.name名字
				ImGui::TextWrapped(fn.description.c_str());// fn.description 描述、说明
				ImGui::Text("");
				ImGui::Text(("签名:" + fn.signature).c_str());// fn.signature 签名，也就是调用格式
				ImGui::Text("");
				int pval = 0;
				if (!fn.params.empty() && ImGui::BeginTable("param_table", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
					ImGui::TableSetupColumn("序号", ImGuiTableColumnFlags_WidthFixed, 80.0f);
					ImGui::TableSetupColumn("名称", ImGuiTableColumnFlags_WidthFixed, 150.0f);
					ImGui::TableSetupColumn("类型", ImGuiTableColumnFlags_WidthFixed, 150.0f);
					ImGui::TableSetupColumn("必填", ImGuiTableColumnFlags_WidthFixed, 80.0f);
					ImGui::TableSetupColumn("说明", ImGuiTableColumnFlags_WidthStretch/*自动占用剩余宽度*/);
					ImGui::TableHeadersRow();

					for (auto& ladp : fn.params) {//参数
						pval++;
						ImGui::TableNextRow();
						ImGui::TableSetColumnIndex(0);//在哪列添加
						ImGui::Text("%d", pval);
						ImGui::TableSetColumnIndex(1);
						ImGui::Text("%s", ladp.name.c_str());
						ImGui::TableSetColumnIndex(2);
						ImGui::Text("%s", ladp.type.c_str());
						ImGui::TableSetColumnIndex(3);
						ImGui::Text("%s", ladp.optional ? "否" : "是");
						ImGui::TableSetColumnIndex(4);
						ImGui::TextWrapped("%s", ladp.description.c_str());
					}
					ImGui::EndTable();
				}
				if (!pval)ImGui::Text("参数列表为空");
				ImGui::Text("");
				ImGui::Text(("返回值:type\t" + fn.returns.type + "\t" + fn.returns.description).c_str());// fn.returns 返回值
				ImGui::Text("");
				if (!fn.notes.empty()) {
					ImGui::Text("备注");
					ImGui::TextWrapped(("  " + fn.notes).c_str());// fn.notes 备注
					ImGui::Text("");
				}
				if (!fn.examples.empty()) {
					ImGui::Text("示例");
					for (auto& s : fn.examples) ImGui::Text(("  " + s).c_str());// fn.examples 示例
					ImGui::Text("");
				}
				ImGui::Separator();
			}
			ImGui::EndTabItem();
		}
	}
	ImGui::EndTabBar();
	ImGui::EndChild();
	ImGui::End();
}
