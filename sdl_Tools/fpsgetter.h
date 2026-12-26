#pragma once
#include<SDL3/SDL.h>
#include <chrono>
#include<queue>
//帧率显示器
class FPS {
private:
	//帧率计算相关
	std::chrono::steady_clock::time_point lastTime = std::chrono::steady_clock::now();
	std::queue<double>flashTime;
	const int MAXOfflash = 50;
	float fps = 0.0;
	int nowfps = 0;
	float stop_seconds = 0.0;
public:
	//void FPS::updateFPS(SDL_Renderer* rend, TTF_Font* font, int x, int y, SDL_Color color) {
	void updateFPS();
	int GetFPS();
	float GetSFPS();
	void setstop_seconds(float sec);
	float returnstop_seconds();
};
