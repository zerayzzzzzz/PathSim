#pragma once
#include"fpsgetter.h"

//Ö¡ÂÊÏÔÊ¾Æ÷

//void FPS::updateFPS(SDL_Renderer* rend, TTF_Font* font, int x, int y, SDL_Color color) {
//    auto now = std::chrono::steady_clock::now();
//    double timeOfmul = std::chrono::duration_cast<std::chrono::duration<double>>(now - lastTime).count();
//    nowfps = (int)(1 / timeOfmul);
//    lastTime = now;
//    flashTime.push(timeOfmul);
//    if (flashTime.size() > MAXOfflash)flashTime.pop();
//    double newfps = 0.0;
//    std::queue<double>smallft = flashTime;
//    while (!smallft.empty()) {
//        newfps += smallft.front();
//        smallft.pop();
//    }
//    fps = flashTime.size() / newfps;
//    Drawprint(rend, font, u8"FPS:" + std::to_string(fps), x, y, color);
//}
void FPS::updateFPS() {
    auto now = std::chrono::steady_clock::now();
    double timeOfmul = std::chrono::duration_cast<std::chrono::duration<double>>(now - lastTime).count();
    nowfps = (int)(1 / timeOfmul);
    lastTime = now;
    flashTime.push(timeOfmul);
    if (flashTime.size() > MAXOfflash)flashTime.pop();
    double newfps = 0.0;
    std::queue<double>smallft = flashTime;
    while (!smallft.empty()) {
        newfps += smallft.front();
        smallft.pop();
    }
    fps = flashTime.size() / newfps;
}
int FPS::GetFPS() { return nowfps; }
float FPS::GetSFPS() { return fps; }
void FPS::setstop_seconds(float sec) { stop_seconds = sec; }
float FPS::returnstop_seconds() { return stop_seconds; }
