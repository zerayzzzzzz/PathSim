#pragma once
#include <ft2build.h>
#include FT_FREETYPE_H
#include"include.h"

//字形信息 一个字形在图集里的元数据
struct GlyphInfo {
    float u0, v0, u1, v1; // 图集中的 UV 矩形
    int width;            // 位图宽
    int height;           // 位图高
    int bearingX;         // 左边距
    int bearingY;         // 顶边距
    int advance;          // 写下一个字的推进距离（像素）
};


class CharRender {
public:
    //初始化字体
	bool Init_FT() {
        if (FT_Init_FreeType(&ft)) {// 返回 0 表示成功
            std::cout << UTG("初始化失败") << std::endl;
            return false;
        }
        if (FT_New_Face(ft, fontPath.c_str(), 0, &face)) {
            std::cout << UTG("加载字体失败") << std::endl;
            return false;
        }
        FT_Set_Pixel_Sizes(face, 0, 18); // 0 表示宽度自动
        return true;
	}
    bool Init(std::string font) {
        fontPath = font;
        if (!Init_FT())return false;
        CreateCharsTarget();
        glGenTextures(1, &fontAtlas); // 创建一张纹理
        glBindTexture(GL_TEXTURE_2D, fontAtlas); // 绑定为 2D 纹理
        // 单通道 R8 每行宽度不一定按 4 字节对齐，设为 1 防止错位
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        // 把 CPU 上的灰度图集上传到 GPU
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, ATLAS_W, ATLAS_H, 0, GL_RED, GL_UNSIGNED_BYTE, atlas.data() );
        // 放大/缩小都用线性过滤，文字边缘更平滑
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // 超出边缘时钳制到边缘，避免采到图集外的颜色
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return true;
    }
    void CreateCharsTarget() {
        atlas.resize(ATLAS_W * ATLAS_H, 0);
        // 当前图集写到哪一行、哪一列；从 (1,1) 开始，避开边界
        int penX = 1;
        int penY = 1;
        // 当前这一行里最高的字形高度，换行时要用
        int rowHeight = 0;

        // 只加载 ASCII 可打印字符 32..126
        for (unsigned int ch = 32; ch < 127; ++ch) {
            // 加载失败直接跳过这个字符
            if (FT_Load_Char(face, ch, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL)) continue;

            FT_GlyphSlot g = face->glyph;
            // 只接受灰度位图
            if (g->bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) continue;

            int w = (int)g->bitmap.width;
            int h = (int)g->bitmap.rows;

            // 这一行放不下，就换到下一行
            if (penX + w + 2 > ATLAS_W) {
                penX = 1;
                penY += rowHeight + 2; // 留 2 像素间距
                rowHeight = 0;
            }
            // 整张图集也放不下了，第一版先停止
            if (penY + h + 2 > ATLAS_H) break;

            // 把 FreeType 的位图按行拷贝到图集，row 0 对应字形顶部
            for (int row = 0; row < h; ++row) {
                const unsigned char* src = g->bitmap.buffer + row * g->bitmap.pitch;
                unsigned char* dst = atlas.data() + (penY + row) * ATLAS_W + penX;
                memcpy(dst, src, w);
            }
            // 记录这个字形在图集里的 UV 和尺寸信息
            GlyphInfo info;
            info.u0 = (float)penX / ATLAS_W;
            info.v0 = (float)penY / ATLAS_H;
            info.u1 = (float)(penX + w) / ATLAS_W;
            info.v1 = (float)(penY + h) / ATLAS_H;
            info.width = w;
            info.height = h;
            info.bearingX = g->bitmap_left;
            info.bearingY = g->bitmap_top;
            info.advance = (int)(g->advance.x >> 6);
            // 放进字形表，之后按字符编码查
            glyphs[ch] = info;
            // 推进到下一个打包位置
            penX += w + 2;
            rowHeight = std::max(rowHeight, h);
        }
    }

    GlyphInfo getGlyph(char c) { return glyphs[c]; }
    GLuint getFontAtlas() { return fontAtlas; }

    std::vector<Vert_Text>getVerts(std::vector<char>& vc, SDL_FRect rect, glm::vec4 color, float scale = 1.0f, bool needModdle = false, glm::vec3 moddle = {}) {
        if (vc.empty())return {};
        glm::vec2 penPlace = { rect.x,rect.y };
        //居中
        // 先算整串文字总宽度，才能水平居中
        float totalWidth = 0.0f;
        int charHigh = glyphs[(unsigned char)vc[0]].advance;
        for (char ch : vc) {
            // 查字形表，取这个字符的推进距离
            totalWidth += glyphs[(unsigned char)ch].advance * scale;
        }
        // 起点 = 中心 - 一半宽度
        penPlace.x = (rect.x + rect.w / 2) - totalWidth * 0.5f;
        penPlace.y = (rect.y + rect.h / 2) - charHigh * scale * 0.5f;

        std::vector<Vert_Text>vertices = {};
        std::vector<glm::vec3>vecs = {};
        for (char& ch : vc) {
            const GlyphInfo& info = glyphs[(unsigned char)ch];
            // x0/x1: 字形左右屏幕坐标；yTop/yBottom: 字形上下屏幕坐标
            float x0 = penPlace.x;
            float yTop = penPlace.y;
            float x1 = x0 + info.width * scale;
            float yBottom = yTop + info.height * scale;
            if (needModdle) {
                x0 = moddle.x + x0 * moddle.z;
                yTop = moddle.y + yTop * moddle.z;
                x1 = moddle.x + x1 * moddle.z;
                yBottom = moddle.y + yBottom * moddle.z;
            }
            vecs.push_back(getVec3byCS({ x0,yTop }, cameras.getCoorSys(cameras.getOnCamera())));
            vecs.push_back(getVec3byCS({ x0,yBottom }, cameras.getCoorSys(cameras.getOnCamera())));
            vecs.push_back(getVec3byCS({ x1,yTop }, cameras.getCoorSys(cameras.getOnCamera())));
            vecs.push_back(getVec3byCS({ x1,yBottom }, cameras.getCoorSys(cameras.getOnCamera())));
            pushTriangle(vertices, vecs, { {info.u0,info.v0},{info.u0,info.v1},{info.u1,info.v0},{info.u1,info.v1} }, color);
            vecs.clear();
            penPlace.x += info.advance * scale;
        }

        return vertices;
    }

    void Destroy() {
        // 先释放 face，再释放 FreeType 库
        FT_Done_Face(face);
        FT_Done_FreeType(ft);
    }
private:
    // FT_Library 是 FreeType 的全局库对象，所有操作从它开始
    FT_Library ft = nullptr;
    // 一个字体文件对应一个 FT_Face；0 表示字体集合里的第一个字面
    FT_Face face = nullptr;
    std::string fontPath = {};//字体文件路径
    // 图集总尺寸；用一张纹理装下所有字符
    const int ATLAS_W = 1024;
    const int ATLAS_H = 1024;
    // 先准备一片全 0 的灰度内存，后面把每个字形写进对应位置
    std::vector<unsigned char> atlas = {}; 
    // ASCII 字形表：下标就是字符编码，0..127
    // 每个元素保存该字符的 UV、宽高、bearing 和 advance
    GlyphInfo glyphs[128] = {};

    GLuint fontAtlas = 0;//上传opengl的纹理图ID

};