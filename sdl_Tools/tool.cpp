#pragma once
#include"tool.h"

//字符编码转换
std::string GBKtoU8(std::string str) {
    auto conv = UniConv::GetInstance();
    auto result = conv->ConvertEncodingFast(str, "GBK", "UTF-8");
    if (result.IsSuccess()) return result.GetValue();
    else return "";
}
std::string U8toGBK(std::string str) {
    auto conv = UniConv::GetInstance();
    auto result = conv->ConvertEncodingFast(str, "UTF-8", "GBK");
    if (result.IsSuccess()) return result.GetValue();
    else return "";
}
std::wstring GBKtoWCHARS(std::string str) {
    auto conv = UniConv::GetInstance();
    auto result = conv->ConvertEncodingFast(str, "GBK", "UTF-16LE");
    std::wstring wstr((wchar_t*)result.GetValue().data(), result.GetValue().size() / 2);
    if (result.IsSuccess()) return wstr;
    else return L"";
}
std::string WCHARStoGBK(std::wstring str) {
    auto conv = UniConv::GetInstance();
    auto result = conv->ConvertEncodingFast(std::string((char*)str.data(), str.size() * 2), "UTF-16LE", "GBK");
    if (result.IsSuccess()) return result.GetValue();
    else return "";
}
std::wstring U8toWCHARS(std::string str) {
    auto conv = UniConv::GetInstance();
    auto result = conv->ConvertEncodingFast(str, "UTF-8", "UTF-16LE");
    std::wstring wstr((wchar_t*)result.GetValue().data(), result.GetValue().size() / 2);
    if (result.IsSuccess()) return wstr;
    else return L"";
}
std::string WCHARStoU8(std::wstring str) {
    auto conv = UniConv::GetInstance();
    auto result = conv->ConvertEncodingFast(std::string((char*)str.data(), str.size() * 2), "UTF-16LE", "UTF-8");
    if (result.IsSuccess()) return result.GetValue();
    else return "";
}

//渲染工具
//SDL绘制png图片
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect, int alpha) {
    if (!rend || !tex) return;
    SDL_SetTextureAlphaMod(tex, alpha);
    SDL_RenderTexture(rend, tex, nullptr, &rect);
    SDL_SetTextureAlphaMod(tex, 255);
}
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect) {
    if (!rend || !tex) { return; }
    SDL_RenderTexture(rend, tex, nullptr, &rect);
}
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect, SDL_FRect rectt) {
    if (!rend || !tex) { return; }
    SDL_RenderTexture(rend, tex, &rect, &rectt);
}
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect, SDL_FRect rectt, int alpha) {
    if (!rend || !tex) { return; }
    SDL_SetTextureAlphaMod(tex, alpha);
    SDL_RenderTexture(rend, tex, &rect, &rectt);
    SDL_SetTextureAlphaMod(tex, 255);
}
//easyx颜色枚举转换SDL_Color
SDL_Color easyxTosdl(COLORREF color) {
    SDL_Color sdlc;
    sdlc.r = GetRValue(color);
    sdlc.g = GetGValue(color);
    sdlc.b = GetBValue(color);
    sdlc.a = 255;
    return sdlc;
}
//绘制矩形
void Drawrect(SDL_Renderer* rend, RBP start, RBP end, SDL_Color sc, bool unfill) {
    SDL_SetRenderDrawColor(rend, sc.r, sc.g, sc.b, sc.a);
    SDL_FRect rect = { start.x,start.y,end.x - start.x,end.y - start.y };
    if (unfill)SDL_RenderRect(rend, &rect);
    else SDL_RenderFillRect(rend, &rect);
    SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
}
void Drawrect(SDL_Renderer* rend, SDL_FRect rect, SDL_Color sc, bool unfill) {
    SDL_SetRenderDrawColor(rend, sc.r, sc.g, sc.b, sc.a);
    if (unfill)SDL_RenderRect(rend, &rect);
    else SDL_RenderFillRect(rend, &rect);
    SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
}
void Drawprint_Quick(SDL_Renderer* rend, SDL_Texture* text, int x, int y) {
    SDL_FRect rect = { x,y };
    SDL_GetTextureSize(text, &rect.w, &rect.h);
    SDL_RenderTexture(rend, text, NULL, &rect);
}
void Drawprint_Quick(SDL_Renderer* rend, SDL_Texture* text, SDL_FRect rect) {//居中
    float w = 0, h = 0;
    SDL_GetTextureSize(text, &w, &h);
    rect.x = rect.x + (rect.w - w) / 2;
    rect.y = rect.y + (rect.h - h) / 2;
    rect.w = w, rect.h = h;
    SDL_RenderTexture(rend, text, NULL, &rect);
}
void Drawprint_Quick(SDL_Renderer* rend, SDL_Texture* text, SDL_FRect rect, int alpha) {//居中
    float w = 0, h = 0;
    SDL_GetTextureSize(text, &w, &h);
    rect.x = rect.x + (rect.w - w) / 2;
    rect.y = rect.y + (rect.h - h) / 2;
    rect.w = w, rect.h = h;
    SDL_SetTextureAlphaMod(text, alpha);
    SDL_RenderTexture(rend, text, nullptr, &rect);
    SDL_SetTextureAlphaMod(text, 255);
}
//绘制可控粗细线条
void Drawline(SDL_Renderer* rend, int size, RBP start, RBP end, SDL_Color color) {
    SDL_SetRenderDrawColor(rend, color.r, color.g, color.b, color.a);
    if (!rend) {
        SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
        return;
    }
    // 最小尺寸处理
    if (size <= 1) {
        SDL_RenderLine(rend, start.x, start.y, end.x, end.y);
        SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
        return;
    }
    // 向量与长度
    double dx = (double)end.x - (double)start.x;
    double dy = (double)end.y - (double)start.y;
    double len = sqrt(dx * dx + dy * dy);
    // 零长度（起点==终点）用正方形/点填充
    if (len < 1e-6) {
        int half = size / 2;
        SDL_FRect r = { start.x - half, start.y - half, size, size };
        SDL_RenderFillRect(rend, &r);
        SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
        return;
    }
    // 计算单位法向（垂直于线段、长度为1）
    double nx = -dy / len;
    double ny = dx / len;
    // 对称偏移绘制多条平行线以模拟线宽
    int half = size / 2;
    for (int off = -half; off <= half; ++off) {
        double ox = nx * (double)off;
        double oy = ny * (double)off;
        int sx = (int)std::lround(start.x + ox);
        int sy = (int)std::lround(start.y + oy);
        int ex = (int)std::lround(end.x + ox);
        int ey = (int)std::lround(end.y + oy);
        SDL_RenderLine(rend, sx, sy, ex, ey);
    }
    // 对于偶数宽度，可在外侧再补一条以更接近目标宽度
    if ((size % 2) == 0) {
        double ox = nx * (double)(half + 1);
        double oy = ny * (double)(half + 1);
        int sx = (int)std::lround(start.x + ox);
        int sy = (int)std::lround(start.y + oy);
        int ex = (int)std::lround(end.x + ox);
        int ey = (int)std::lround(end.y + oy);
        SDL_RenderLine(rend, sx, sy, ex, ey);
    }
    SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
}
//绘制可控粗细矩形方框
void Drawrect_change(SDL_Renderer* rend, int size, int x, int y, int w, int h, SDL_Color color) {
    SDL_SetRenderDrawColor(rend, color.r, color.g, color.b, color.a);
    SDL_FRect rect = { x,y,w,h };
    for (int i = 0; i < size; ++i) {
        rect.x++;
        rect.y++;
        rect.w -= 2;
        rect.h -= 2;
        if (rect.w <= 0 || rect.h <= 0)return;
        SDL_RenderRect(rend, &rect);
    }
    SDL_SetRenderDrawColor(rend, 0, 0, 0, 0);
}
//绘制y轴范围内显示的文本
void Draw_portion_y(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect texrect, SDL_FRect drawrect) {
    float w = 0, h = 0;
    SDL_GetTextureSize(tex, &w, &h);
    if (texrect.y + texrect.h<drawrect.y + h || texrect.y>drawrect.y + drawrect.h - h)return;
    if (texrect.y < drawrect.y + h) {
        SDL_FRect rects = { 0,drawrect.y + h - texrect.y,w,h * (texrect.y + texrect.h - (drawrect.y + h)) / texrect.h };
        SDL_FRect rectt = { texrect.x,drawrect.y + h, texrect.w,texrect.y + texrect.h - (drawrect.y + h) };
        Drawpng(rend, tex, rects, rectt);
    }
    else if (texrect.y + texrect.h > drawrect.y + drawrect.h - h) {
        SDL_FRect rects = { 0,0,w,h * ((drawrect.y + drawrect.h - h) - texrect.y - 5) / texrect.h };
        SDL_FRect rectt = { texrect.x,texrect.y, texrect.w,(drawrect.y + drawrect.h - h) - texrect.y - 5 };
        Drawpng(rend, tex, rects, rectt);
    }
    else Drawpng(rend, tex, texrect);
}

//获得两坐标点间的距离
int getDistance(RBP source_rbp, RBP target_rbp) { return abs(source_rbp.x - target_rbp.x) + abs(source_rbp.y - target_rbp.y); }
//判断两点间距是否在一个自定义区间内
bool chargeDistance(RBP source_rbp, RBP target_rbp, int length_d, int length_s) {
    if (abs(source_rbp.x - target_rbp.x) >= length_s && abs(source_rbp.x - target_rbp.x) <= length_d &&
        abs(source_rbp.y - target_rbp.y) >= length_s && abs(source_rbp.y - target_rbp.y) <= length_d)return true;
    else return false;
}
//判断两坐标是否相同
bool equalRBP(RBP source_rbp, RBP target_rbp) {
    if (source_rbp.x == target_rbp.x && source_rbp.y == target_rbp.y)return true;
    else return false;
}
//判断一个坐标是否在规定区间内
bool Test_Interval(RBP rbp, RBP LTrbp, int w, int h) {
    if (rbp.x >= LTrbp.x && rbp.x <= LTrbp.x + w && rbp.y >= LTrbp.y && rbp.y <= LTrbp.y + h)return true;
    return false;
}
//检测该坐标是否与目标坐标相邻
bool TestNeighbor(RBP rbp, RBP mask) {
    if (abs(rbp.x - mask.x) <= 1 && abs(rbp.y - mask.y) <= 1 && !equalRBP(rbp, mask))return true;
    return false;
}
//检测两坐标单维间距是否大于一个数值
bool TestDistance_Large(RBP r1, RBP r2, int largevalue) {
    if (abs(r1.x - r2.x) >= largevalue || abs(r1.y - r2.y) >= largevalue)return true;
    return false;
}

bool equalRBPs(RBP rbp, SDL_FRect rect) {
    if (rbp.x > rect.x && rbp.y > rect.y && rbp.x < rect.x + rect.w && rbp.y < rect.y + rect.h)return true;
    return false;
}
