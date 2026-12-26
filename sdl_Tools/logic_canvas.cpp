#pragma once
#include"logic_canvas.h"

//逻辑画布
// 创建一个纹理当画布
void LOGIC_CANVAS::setCanvas(SDL_Renderer* rend, int w, int h) {
    canvas = SDL_CreateTexture(
        rend,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_TARGET,  // 关键：可以当渲染目标
        w, h
    );
    SDL_SetTextureBlendMode(canvas, SDL_BLENDMODE_BLEND);
}
//把渲染目标设为画布
void LOGIC_CANVAS::SetRenderTargetToCanvas(SDL_Renderer* rend, SDL_Color color) {
    SDL_SetRenderTarget(rend, canvas);
    SDL_SetRenderDrawColor(rend, color.r, color.g, color.b, color.a);
}
//渲染目标切回屏幕
void LOGIC_CANVAS::SetRenderTargetToRend(SDL_Renderer* rend) { SDL_SetRenderTarget(rend, NULL); }
// 把 canvas 等比缩放渲染到当前窗口，不拉伸、不变形
void LOGIC_CANVAS::render_scaled_keep_ratio(SDL_Renderer* rend) {
    int win_w, win_h;
    SDL_GetCurrentRenderOutputSize(rend, &win_w, &win_h);

    float logic_w, logic_h;
    SDL_GetTextureSize(canvas, &logic_w, &logic_h);
    // 计算等比缩放后的宽高
    float scale_w = (float)win_w / logic_w;
    float scale_h = (float)win_h / logic_h;
    float scale = scale_w < scale_h ? scale_w : scale_h;

    int draw_w = (int)(logic_w * scale);
    int draw_h = (int)(logic_h * scale);

    // 居中
    int x = (win_w - draw_w) / 2;
    int y = (win_h - draw_h) / 2;

    SDL_FRect dst = { x, y, draw_w, draw_h };
    SDL_RenderTexture(rend, canvas, NULL, &dst);
}
SDL_Texture* LOGIC_CANVAS::returnCanvas() { return canvas; }
void LOGIC_CANVAS::DesRes() { if (canvas)SDL_DestroyTexture(canvas); }
