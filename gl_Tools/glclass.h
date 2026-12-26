#pragma once
#ifndef SHADER_H
#define SHADER_H
#endif

#include <glad/glad.h>
#include <glm.hpp>
#include <gtc/type_ptr.hpp>

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

class Shader {
public:
    unsigned int ID;

    Shader(const char* vertexPath, const char* geometricPath, const char* fragmentPath, bool path);
    Shader(const char* vertexShaderSource, const char* geometricShaderSource, const char* fragmentShaderSource);
    Shader(const char* vertexPath, const char* fragmentPath, bool path);
    Shader(const char* vertexShaderSource, const char* fragmentShaderSource);
    // 激活着色器程序
    void use();
    // uniform 工具函数
    void setBool(const std::string& name, const bool value) const;
    void setInt(const std::string& name, const int value) const;
    void setFloat(const std::string& name, const float value) const;
    void setIvec2(const std::string& name, const glm::ivec2 vec)const;
    void setFvec2(const std::string& name, const glm::vec2 vec) const;
    void setIvec3(const std::string& name, const glm::ivec3 vec) const;
    void setFvec3(const std::string& name, const glm::vec3 vec) const;
    void setIvec4(const std::string& name, const glm::ivec4 vec) const;
    void setFvec4(const std::string& name, const float r, const float g, const float b, const float a) const;
    void setFvec4(const std::string& name, const glm::vec4 vec) const;
    void setM3fv(const std::string& name, const glm::mat3 matrix) const;
    void setM4fv(const std::string& name, const glm::mat4 matrix) const;

    void setUniform(const std::string& name, bool data)         const { setBool(name, data); }
    void setUniform(const std::string& name, int data)          const { setInt(name, data); }
    void setUniform(const std::string& name, float data)        const { setFloat(name, data); }
    void setUniform(const std::string& name, glm::vec2 data)   const { setFvec2(name, data); }
    void setUniform(const std::string& name, glm::vec3 data)   const { setFvec3(name, data); }
    void setUniform(const std::string& name, glm::vec4 data)   const { setFvec4(name, data); }
    void setUniform(const std::string& name, glm::ivec2 data)  const { setIvec2(name, data); }
    void setUniform(const std::string& name, glm::ivec3 data)  const { setIvec3(name, data); }
    void setUniform(const std::string& name, glm::ivec4 data)  const { setIvec4(name, data); }
    void setUniform(const std::string& name, glm::mat3 data)   const { setM3fv(name, data); }
    void setUniform(const std::string& name, glm::mat4 data)   const { setM4fv(name, data); }

    //释放着色器程序
    void Delete();

    ~Shader() { Delete(); }
private:
    // 工具函数：检查着色器编译、链接错误
    void checkCompileErrors(unsigned int shader, std::string type);
};

#include"stb_image/stb_image.h"

class Texture {
public:
    unsigned int ID;
    int width = 0, height = 0, nrChannels = 0;
    unsigned int samplerValue = 0;

    Texture(const char* path, int sampler, int Smod = 0, int Tmod = 0, int MINmod = 0, int MAGmod = 0);

    void use();

    void Delete();

    ~Texture() { Delete(); }
private:
    std::string TestTail(const char* path);
};

class VBO {
public:
    unsigned int ID;
    int typeSize = 0;
    int bytes = 0;
    VBO(float* vertices, int byte, int bufferMod = 0);
    void set(int byte, int typesize, int bufferMod = 0);
    void use();
    void draw(int dmod, int begin, int pointsize);

    template<typename T>
    void draw_more(const T& vertices, int dmod, int begin, int psize) {
        if (psize <= 0 || typeSize <= 0) return;
        // CPU里全部顶点总字节
        const size_t totalByte = (size_t)psize * typeSize;

        // VBO最大可用字节：this->bytes
        if (totalByte <= (size_t)bytes) {
            // 全部塞得下，一次性写入
            use();
            glBufferSubData(GL_ARRAY_BUFFER, 0, totalByte, vertices.data());
            draw(dmod, 0, psize);
            return;
        }
        // 需要分片
        const size_t chunkByte = bytes; // 每片最多写入 bytes 字节
        const uint8_t* pData = reinterpret_cast<const uint8_t*>(vertices.data());
        size_t offset = 0;

        while (offset < totalByte) {
            size_t writeByte = std::min(chunkByte, totalByte - offset);
            size_t vertCount = writeByte / typeSize;

            use();
            // 写入VBO的0位置，取CPU数据偏移offset的那块
            glBufferSubData(GL_ARRAY_BUFFER, 0, writeByte, pData + offset);

            draw(dmod, begin, (GLsizei)vertCount);
            offset += chunkByte;
        }

        /*if (sizeof(vertices) > bytes) {
            int count = sizeof(vertices) / bytes + 1;
            for (int i = 0; i < count; ++i) {
                if (i + 1 == count) {
                    glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(T) - i * bytes , vertices.data());
                    draw(dmod, begin, psize);
                }
                else {
                    glBufferSubData(GL_ARRAY_BUFFER, 0, bytes, vertices.data());
                    draw(dmod, begin, psize);
                }
            }
        }
        else draw(dmod, begin, psize);*/
    }

    int getBytes() { return bytes; }

    void Delete();

    VBO() = default;
    VBO(const VBO&) = delete;                 // 禁止拷贝:句柄不能有两个主人
    VBO& operator=(const VBO&) = delete;
    VBO(VBO&& o) noexcept : ID(o.ID), bytes(o.bytes), typeSize(o.typeSize) {// 移动 = 转移所有权
        o.ID = 0;
        o.bytes = 0; // 源对象清空，符合所有权转移语义
        o.typeSize = 0;
    }
    VBO& operator=(VBO&& o) noexcept {
        if (this == &o) return *this;
        Delete();
        ID = o.ID;
        bytes = o.bytes;
        typeSize = o.typeSize;
        o.ID = 0;
        o.bytes = 0;
        o.typeSize = 0;
        return *this;
    }
    ~VBO() { Delete(); }
};

class VAO {
public:
    unsigned int ID = 0;
    void set();
    void use();
    void unuse();
    
    void setVAPointer(int location, int size, int mod, bool normal, int stride, GLsizeiptr offset) {
        // 强制绑定当前VAO，避免外面漏写//配置顶点属性
        glVertexAttribPointer(location, size, mod, normal, stride, (void*)(offset)/* 数量*参数类型 */);
        //启用顶点属性
        glEnableVertexAttribArray(location);
    }

    void Delete();

    VAO() = default;
    VAO(const VAO&) = delete;                 // 禁止拷贝:句柄不能有两个主人
    VAO& operator=(const VAO&) = delete;
    VAO(VAO&& o) noexcept : ID(o.ID) { o.ID = 0; }        // 移动 = 转移所有权
    VAO& operator=(VAO&& o) noexcept { Delete(); ID = o.ID; o.ID = 0; return *this; }
    ~VAO() { Delete(); }
};

class EBO {
public:
    unsigned int ID;
    EBO(unsigned int* indices, int bytei, int mod = 0);
    void set(unsigned int* indices, int byte, int mod = 0) {
        glGenBuffers(1, &ID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ID);
        if (mod == 0)glBufferData(GL_ELEMENT_ARRAY_BUFFER, byte, indices, GL_STATIC_DRAW);
        else if (mod == 1)glBufferData(GL_ELEMENT_ARRAY_BUFFER, byte, indices, GL_DYNAMIC_DRAW);
        else if (mod == 2)glBufferData(GL_ELEMENT_ARRAY_BUFFER, byte, indices, GL_STREAM_DRAW);
        else {
            glDeleteBuffers(1, &ID);
            std::cout << "EBO CREATE FAILED" << std::endl;
        }
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, byte, indices, mod);
    }
    void use();
    void draw(int dmod, int pointsize, int searchmod, int offset);

    void Delete();

    EBO() = default;
    EBO(const EBO&) = delete;                 // 禁止拷贝:句柄不能有两个主人
    EBO& operator=(const EBO&) = delete;
    EBO(EBO&& o) noexcept : ID(o.ID) { o.ID = 0; }        // 移动 = 转移所有权
    EBO& operator=(EBO&& o) noexcept { Delete(); ID = o.ID; o.ID = 0; return *this; }
    ~EBO() { Delete(); }
};

class GL_ABE {
private:
    struct aDraw {
        std::string mask = "";
        VAO vao;
        EBO ebo;
        VBO vbo;
        bool useebo = false;
    };
public:
    std::vector<aDraw>draws = {};

    struct VaoSetter {
        int location = 0;
        int size = 0;
        int mod = 0;
        bool normal = 0;
        int stride = 0;
        GLsizeiptr  offset = 0;
    };

    void push(std::string mask, std::vector<VaoSetter> vs, int psize, int tsize, unsigned int* es = nullptr, int count = 0) {
        for (int i = 0; i < draws.size(); ++i) { if (draws[i].mask == mask)return; }
        auto& ad = draws.emplace_back(); // 直接在vector内部构造aDraw
        ad.mask = mask;
        ad.vao.set();
        if (es) { ad.ebo.set(es, sizeof(*es) * count); }
        ad.vbo.set(psize * tsize, tsize);
        if (es)ad.useebo = true;
        ad.vao.use();
        for (int i = 0; i < vs.size(); ++i) {
            ad.vao.setVAPointer(vs[i].location, vs[i].size, vs[i].mod, vs[i].normal, vs[i].stride, vs[i].offset);
        }
        ad.vao.unuse();
    }

    void Delete() {
        for (int i = 0; i < draws.size(); ++i) {
            draws[i].vao.Delete();
            draws[i].vbo.Delete();
            draws[i].ebo.Delete();
        }
        draws.clear();
    }

    GL_ABE() = default;
    GL_ABE(const GL_ABE&) = delete;
    GL_ABE& operator=(const GL_ABE&) = delete;
    GL_ABE(GL_ABE&&) = default;               // aDraw 的成员都可移动了,默认就够
    GL_ABE& operator=(GL_ABE&&) = default;
    ~GL_ABE() { Delete(); }
};

#include<SDL3/SDL.h>

extern unsigned int SCR_WIDTH;
extern unsigned int SCR_HEIGHT;
extern float SCR_RETIO;

//顶点原始坐标 → model(模型矩阵，放方块位置) → view(相机，移动视角) → projection(投影，压缩到NDC) → gl_Position
//gl_Position = projection * view * model * vec4(aPos, 1.0);

class Camera {
public:
    //用于视角移动
    bool firstMouse = true;
    float lastX = 0.0, lastY = 0.0;
    float fov = 45.0f;//视野大小
    float yaw = 270.0f;//y轴与x/z平面的夹角_俯仰角
    float pitch = 0.0f;//由x轴开始的平面夹角_偏航角

    float sensitivity = 0.3f;//灵敏度
    float cameraSpeed = 0.01f;//速度

    float Near = 0.1f, Far = 10.0f;//显示深度

    glm::vec3 Pos;
    glm::vec3 Front;
    glm::vec3 Up;

    glm::mat4 view;//观察矩阵用于将世界坐标转换为观察视角坐标
    glm::mat4 projection;//投影矩阵，这个矩阵用于透视投影(近大远小)，用于将观察坐标转为裁剪坐标，最后显示

    glm::vec3 CoorSys = { 1,0,1 };//该值是PathSim项目针对定义的变量，用于告诉外部的方法该如何构造三维数值

    void flashCamera(float posX, float posY, float posZ, float frontX, float frontY, float frontZ, float upX, float upY, float upZ) {
        Pos = glm::vec3(posX, posY, posZ);
        Front = glm::vec3(frontX, frontY, frontZ);
        Up = glm::vec3(upX, upY, upZ);
    }
    void flashCamera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f)) {
        Pos = position;
        Front = front;
        Up = up;
    }
    void flashDeep(float N, float F) {
        Near = N;
        Far = F;
    }
    void flashCoordinateSystem(glm::vec3 CS) {
        CoorSys = CS;
    }

    void chargeKeyAndMouse(SDL_Event&event,float deltaTime) {
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            if (firstMouse) {
                firstMouse = false;
                lastX = event.motion.x;
                lastY = event.motion.y;
            }
            else {//欧拉角自由移动视角
                lastX = event.motion.xrel;
                lastY = -event.motion.yrel;
                lastX *= sensitivity;
                lastY *= sensitivity;
                yaw += lastX;
                pitch += lastY;
                if (pitch > 89.0f)
                    pitch = 89.0f;
                if (pitch < -89.0f)
                    pitch = -89.0f;
                glm::vec3 front;
                front.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
                front.y = sin(glm::radians(pitch));
                front.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
                Front = glm::normalize(front);
                //std::cout << lastX <<" "<< lastY <<" "<< "yaw" << " " << yaw << " " << "pitch" << " " << pitch << std::endl;
            }
        }
        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            fov -= event.wheel.y;
            if (fov < 1.0f)fov = 1.0f;
            if (fov > 45.0f)fov = 45.0f;
        }
    }
    virtual void chargeKeyDown(float deltaTime) {
        float speed = cameraSpeed * deltaTime;
        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_W])
            Pos += speed * Front;
        if (keys[SDL_SCANCODE_S])
            Pos -= speed * Front;
        if (keys[SDL_SCANCODE_A])
            Pos -= glm::normalize(glm::cross(Front, Up)) * speed;
        if (keys[SDL_SCANCODE_D])
            Pos += glm::normalize(glm::cross(Front, Up)) * speed;
    }

    glm::mat4 GetView() {
        return glm::lookAt(Pos, Pos + Front, Up);//lookAt需要一个位置、目标(方向)和上向量
    }
    void GetView(glm::mat4& view) {
        view = glm::mat4(1.0f);
        view = glm::lookAt(Pos, Pos + Front, Up);
    }

    void SetView() {
        view = glm::mat4(1.0f);
        view = glm::lookAt(Pos, Pos + Front, Up);
    }

    glm::mat4 GetProj_pers(float ratio) {
        return glm::perspective(glm::radians(fov), ratio, Near, Far);//参一影响视角大小，参二影响视角尺寸，参三参四影响观察深度
    }
    glm::mat4 GetProj_ortho(float left, float right, float down, float top) {
        return glm::ortho(left, right, down, top, Near, Far);
    }

    void GetProj_pers(glm::mat4& proj, float ratio) {
        proj = glm::mat4(1.0f);
        proj = glm::perspective(glm::radians(fov), ratio, Near, Far);//参一影响视角大小，参二影响视角尺寸，参三参四影响观察深度
    }
    void GetProj_ortho(glm::mat4& proj, float left, float right, float down, float top){
        proj = glm::mat4(1.0f);
        proj = glm::ortho(left, right, down, top, Near, Far);
    }

    void SetProj_pers(int winw, int winh) {
        projection = glm::mat4(1.0f);
        projection = glm::perspective(glm::radians(fov), (float)(winw / winh), Near, Far);//参一影响视角大小，参二影响视角尺寸，参三参四影响观察深度
    }
    void SetProj_ortho(float left, float right, float down, float top) {
        projection = glm::mat4(1.0f);
        projection = glm::ortho(left, right, down, top, Near, Far);
    }

    glm::vec3 GetCoorSys() { return CoorSys; }

    /*//摄像机
    glm::vec3 Pos = glm::vec3(0.0f, 0.0f, 3.0f);//摄像机位置简单来说就是世界空间中一个指向摄像机位置的向量。
    //z轴正方向指向屏幕外
    glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraDirection = glm::normalize(Pos - cameraTarget);//获取摄像机方向(z轴)：摄像机位置向量-场景原点向量
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 cameraRight = glm::normalize(glm::cross(up, cameraDirection));//获取摄像机空间x轴正方向向量
    glm::vec3 Up = glm::cross(cameraDirection, cameraRight);//获取摄像机正y轴向量
    //创建摄像机观察矩阵
    glm::mat4 view;
    view = glm::lookAt(//lookAt需要一个位置、目标(方向)和上向量
        glm::vec3(0.0f, 0.0f, 3.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f));*/
    /*//让摄像机转起来
        float radius = 2.0f;
        float camX = sin(SDL_GetTime() * radius)*10;
        float camZ = cos(SDL_GetTime() * radius)*10;
        glm::mat4 view;
        view = glm::lookAt(
            glm::vec3(camX, 0.0, camZ),
            glm::vec3(0.0, 0.0, 0.0),
            glm::vec3(0.0, 1.0, 0.0));*/

};
class Camera_FPS :public Camera {
public:

    void chargeKeyDown(float deltaTime)override {
        float speed = cameraSpeed * deltaTime;
        const bool* keys = SDL_GetKeyboardState(nullptr);

        // ===== 核心改动：构造【水平面的前向向量】，丢掉俯仰的Y分量 =====
        glm::vec3 frontXZ = Front;
        frontXZ.y = 0.0f; // 消除上下抬头的影响，只保留水平方向
        frontXZ = glm::normalize(frontXZ);

        // 水平右向量（基于水平面，不会随俯仰变形）
        glm::vec3 right = glm::normalize(glm::cross(frontXZ,Up));

        if (keys[SDL_SCANCODE_W])
            Pos += speed * frontXZ;
        if (keys[SDL_SCANCODE_S])
            Pos -= speed * frontXZ;
        if (keys[SDL_SCANCODE_A])
            Pos -= speed * right;
        if (keys[SDL_SCANCODE_D])
            Pos += speed * right;
        Pos.y = 0.0f;
    }

};
class Camera_2D :public Camera {//相机朝向x/z平面
public:
    //平面数据
    float halfW = 0.0f, halfH = 0.0f;//显示边界
    bool MouseRightDown = false;
    glm::vec2 DownStartScreen;//按下鼠标右键时的鼠标屏幕坐标
    glm::vec2 DownStartWorldPos;//按下时的相机x/y坐标
    float zoom = 1.0f;//视野缩放系数
    glm::vec2 zoom_range = { 0.1f,1.5f };

    float scr_ratio = 0.0f;//屏幕比例
    float base_size = 0.0f;//显示基准尺寸

    bool init_mr = true;
    glm::vec4 motion_range = {};

    void flashCamera(glm::vec3 position = glm::vec3(3.0f, 3.0f, 3.0f), glm::vec3 up = glm::vec3(0.0f, 0.0f, -1.0f)) {
        Pos = position;
        Up = up;
    }
    void flashSize(float halfsize, int winw, int winh) {
        scr_ratio = (float)winw / (float)winh;
        base_size = halfsize;
        halfW = base_size * zoom;
        halfH = base_size / scr_ratio * zoom;
        if (init_mr) {
            motion_range = { -base_size, base_size ,-base_size, base_size };//左右上下
            init_mr = false;
        }
    }
    void flashZoomRange(glm::vec2 range) { zoom_range = range; }
    void flashMotionRange(glm::vec4 range) { motion_range = range; }

    void chargeKeyAndMouse(SDL_Event& event, float deltaTime, float screenp) {
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            if (event.button.button == SDL_BUTTON_RIGHT) {
                MouseRightDown = true;
                DownStartScreen = glm::vec2(event.button.x, event.button.y);
                DownStartWorldPos = glm::vec2(Pos.x, Pos.z);
            }
        }
        if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            if (event.button.button == SDL_BUTTON_RIGHT) {
                MouseRightDown = false;
            }
        }
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            if (MouseRightDown) {
                if (firstMouse) { firstMouse = false; }
                else {
                    /*lastX = event.motion.xrel;
                    lastY = event.motion.yrel;
                    Pos.x += lastX * sensitivity;
                    Pos.y -= lastY * sensitivity;
                    if (Pos.x < Left)Pos.x = Left;
                    if (Pos.x > Right)Pos.x = Right;
                    if (Pos.y < Down)Pos.y = Down;
                    if (Pos.y > Top)Pos.y = Top;*/
                    float mx = event.motion.x;
                    float my = event.motion.y;

                    float pxToWorldX = 2 * halfW / SCR_WIDTH;
                    float pxToWorldY = 2 * halfH / SCR_HEIGHT;

                    // 当前鼠标相对按下点的像素偏移
                    float deltaPxX = (mx - DownStartScreen.x) / screenp;
                    float deltaPxY = (my - DownStartScreen.y) / screenp;

                    // 相机新位置 = 按下时相机位置 + 像素偏移转世界偏移
                    Pos.x = DownStartWorldPos.x - deltaPxX * pxToWorldX;
                    Pos.z = DownStartWorldPos.y - deltaPxY * pxToWorldY;

                    // 边界裁剪，让Pos不越界
                    Pos.x = glm::clamp(Pos.x, motion_range.x, motion_range.y);
                    Pos.z = glm::clamp(Pos.z, motion_range.z, motion_range.w);
                }
            }
        }
        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            zoom -= event.wheel.y * 0.1f;
            zoom = glm::clamp(zoom, zoom_range.x, zoom_range.y);
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        //std::cout << "x " << Pos.x << " y " << Pos.y << " z " << Pos.z << std::endl;
    }
    void chargeKeyDown(float deltaTime)override {
        float speed = cameraSpeed * deltaTime;
        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_W])
            Pos.z -= speed;
        if (keys[SDL_SCANCODE_S])
            Pos.z += speed;
        if (keys[SDL_SCANCODE_A])
            Pos.x -= speed;
        if (keys[SDL_SCANCODE_D])
            Pos.x += speed;
        if (Pos.x < motion_range.x)Pos.x = motion_range.x;
        if (Pos.x > motion_range.y)Pos.x = motion_range.y;
        if (Pos.z < motion_range.z)Pos.z = motion_range.z;
        if (Pos.z > motion_range.w)Pos.z = motion_range.w;
    }

    glm::mat4 GetView() {
        // Pos.x / Pos.y 就是鼠标拖拽的偏移
        return glm::lookAt(Pos, glm::vec3(Pos.x, 0.0f, Pos.z), Up);
            //glm::translate(glm::mat4(1.0f), glm::vec3(-Pos.x, -Pos.y, 0.0f));
    }
    void GetView(glm::mat4& view) {
        view = glm::mat4(1.0f);
        view = glm::lookAt(Pos, glm::vec3(Pos.x, 0.0f, Pos.z), Up);
        //view = glm::translate(view, glm::vec3(Pos.x, Pos.y, 0.0f));//相机前移等价于地图后移，将矩阵向想要移动场景的反方向移动
    }

    void SetView() {
        view = glm::mat4(1.0f);
        view = glm::lookAt(Pos, glm::vec3(Pos.x, 0.0f, Pos.z), Up);
        //view = glm::translate(view, glm::vec3(Pos.x, 0.0f, Pos.y));//相机前移等价于地图后移，将矩阵向想要移动场景的反方向移动
    }

    glm::mat4 GetProj_ortho(int winw, int winh) {
        if (scr_ratio != (float)winw / (float)winh) {
            scr_ratio = (float)winw / (float)winh;
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        return glm::ortho(-halfW, halfW, -halfH, halfH, Near, Far);
    }
    void GetProj_ortho(glm::mat4& proj, int winw, int winh) {
        if (scr_ratio != (float)winw / (float)winh) {
            scr_ratio = (float)winw / (float)winh;
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        proj = glm::mat4(1.0f);
        proj = glm::ortho(-halfW, halfW, -halfH, halfH, Near, Far);
    }

    void SetProj_ortho(int winw, int winh) {
        if (scr_ratio != (float)winw / (float)winh) {
            scr_ratio = (float)winw / (float)winh;
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        projection = glm::mat4(1.0f);
        projection = glm::ortho(-halfW, halfW, -halfH, halfH, Near, Far);
    }

    glm::vec2 screenToWorld(float screenX, float screenY) {
        // 屏幕像素转 [-1,1] NDC
        float ndcX = (2.0f * screenX / SCR_WIDTH) - 1.0f;
        float ndcY = 1.0f - (2.0f * screenY / SCR_HEIGHT);

        // NDC转相机空间，再加相机位置得到世界坐标
        float worldX = ndcX * halfW + Pos.x;
        float worldY = ndcY * halfH + Pos.z;
        return { worldX, worldY };
    }
    glm::vec2 WorldToscreen(float worldX, float worldY) {
        // 屏幕像素转 [-1,1] NDC
        float ndcX = (worldX - Pos.x) / halfW;
        float ndcY = (worldY - Pos.y) / halfH;

        // NDC转相机空间，再加相机位置得到世界坐标
        float screenX = (ndcX + 1.0f) * SCR_WIDTH / 2.0f;
        float screenY = (1.0f - ndcY) * SCR_HEIGHT / 2.0f;
        return { screenX, screenY };
    }
};
class Camera_2D_DW :public Camera {//相机朝向x/z平面
public:
    //平面数据
    float halfW = 0.0f, halfH = 0.0f;//显示边界
    bool MouseRightDown = false;
    glm::vec2 DownStartScreen;//按下鼠标右键时的鼠标屏幕坐标
    glm::vec2 DownStartWorldPos;//按下时的相机x/y坐标
    float zoom = 1.0f;//视野缩放系数

    float scr_ratio = 0.0f;//屏幕比例
    float base_size = 0.0f, base_h = 0.0f;//显示基准尺寸

    void flashCamera(glm::vec3 position = glm::vec3(3.0f, 3.0f, 3.0f), glm::vec3 up = glm::vec3(0.0f, 0.0f, -1.0f)) {
        Pos = position;
        Up = up;
    }
    void flashSize(float basesize, int winw, int winh) {
        scr_ratio = (float)winw / (float)winh;
        base_size = basesize;
        base_h = base_size / scr_ratio;
        halfW = base_size * zoom;
        halfH = base_size / scr_ratio * zoom;
    }

    void chargeKeyAndMouse(SDL_Event& event, float deltaTime, float screenp) {
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            if (event.button.button == SDL_BUTTON_RIGHT) {
                MouseRightDown = true;
                DownStartScreen = glm::vec2(event.button.x, event.button.y);
                DownStartWorldPos = glm::vec2(Pos.x, Pos.z);
            }
        }
        if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            if (event.button.button == SDL_BUTTON_RIGHT) {
                MouseRightDown = false;
            }
        }
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            if (MouseRightDown) {
                if (firstMouse) { firstMouse = false; }
                else {
                    /*lastX = event.motion.xrel;
                    lastY = event.motion.yrel;
                    Pos.x += lastX * sensitivity;
                    Pos.y -= lastY * sensitivity;
                    if (Pos.x < Left)Pos.x = Left;
                    if (Pos.x > Right)Pos.x = Right;
                    if (Pos.y < Down)Pos.y = Down;
                    if (Pos.y > Top)Pos.y = Top;*/
                    float mx = event.motion.x;
                    float my = event.motion.y;

                    float pxToWorldX = 2 * halfW / SCR_WIDTH;
                    float pxToWorldY = 2 * halfH / SCR_HEIGHT;

                    // 当前鼠标相对按下点的像素偏移
                    float deltaPxX = (mx - DownStartScreen.x) / screenp;
                    float deltaPxY = (my - DownStartScreen.y) / screenp;

                    // 相机新位置 = 按下时相机位置 + 像素偏移转世界偏移
                    Pos.x = DownStartWorldPos.x - deltaPxX * pxToWorldX;
                    Pos.z = DownStartWorldPos.y - deltaPxY * pxToWorldY;

                    // 边界裁剪，让Pos不越界
                    Pos.x = glm::clamp(Pos.x, -base_size, base_size);
                    Pos.z = glm::clamp(Pos.z, -base_h, base_h);
                }
            }
        }
        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            zoom -= event.wheel.y * 0.1f;
            zoom = glm::clamp(zoom, 0.3f, 1.5f);
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        //std::cout << "x " << Pos.x << " y " << Pos.y << " z " << Pos.z << std::endl;
    }
    void chargeKeyDown(float deltaTime) {
        float speed = cameraSpeed * deltaTime;
        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_W])
            Pos.z -= speed;
        if (keys[SDL_SCANCODE_S])
            Pos.z += speed;
        if (keys[SDL_SCANCODE_A])
            Pos.x -= speed;
        if (keys[SDL_SCANCODE_D])
            Pos.x += speed;
        if (Pos.x < -base_size)Pos.x = -base_size;
        if (Pos.x > base_size)Pos.x = base_size;
        if (Pos.z < -base_h)Pos.z = -base_h;
        if (Pos.z > base_h)Pos.z = base_h;
    }

    glm::mat4 GetView() {
        // Pos.x / Pos.y 就是鼠标拖拽的偏移
        return glm::lookAt(Pos, glm::vec3(Pos.x, 0.0f, Pos.z), Up);
        //glm::translate(glm::mat4(1.0f), glm::vec3(-Pos.x, -Pos.y, 0.0f));
    }
    void GetView(glm::mat4& view) {
        view = glm::mat4(1.0f);
        view = glm::lookAt(Pos, glm::vec3(Pos.x, 0.0f, Pos.z), Up);
        //view = glm::translate(view, glm::vec3(Pos.x, Pos.y, 0.0f));//相机前移等价于地图后移，将矩阵向想要移动场景的反方向移动
    }

    void SetView() {
        view = glm::mat4(1.0f);
        view = glm::lookAt(Pos, glm::vec3(Pos.x, 0.0f, Pos.z), Up);
        //view = glm::translate(view, glm::vec3(Pos.x, 0.0f, Pos.y));//相机前移等价于地图后移，将矩阵向想要移动场景的反方向移动
    }

    glm::mat4 GetProj_ortho(int winw, int winh) {
        if (scr_ratio != (float)winw / (float)winh) {
            scr_ratio = (float)winw / (float)winh;
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        return glm::ortho(-halfW, halfW, -halfH, halfH, Near, Far);
    }
    void GetProj_ortho(glm::mat4& proj, int winw, int winh) {
        if (scr_ratio != (float)winw / (float)winh) {
            scr_ratio = (float)winw / (float)winh;
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        proj = glm::mat4(1.0f);
        proj = glm::ortho(-halfW, halfW, -halfH, halfH, Near, Far);
    }

    void SetProj_ortho(int winw, int winh) {
        if (scr_ratio != (float)winw / (float)winh) {
            scr_ratio = (float)winw / (float)winh;
            halfW = base_size * zoom;
            halfH = halfW / scr_ratio;
        }
        projection = glm::mat4(1.0f);
        projection = glm::ortho(-halfW, halfW, -halfH, halfH, Near, Far);
    }

    glm::vec2 screenToWorld(float screenX, float screenY) {
        // 屏幕像素转 [-1,1] NDC
        float ndcX = (2.0f * screenX / SCR_WIDTH) - 1.0f;
        float ndcY = 1.0f - (2.0f * screenY / SCR_HEIGHT);

        // NDC转相机空间，再加相机位置得到世界坐标
        float worldX = ndcX * halfW + Pos.x;
        float worldY = ndcY * halfH + Pos.z;
        return { worldX, worldY };
    }
};
class Camera_8S :public Camera {
public:
    const float pitch = 45.0f; // 固定45°俯视，永不改动
    //判断鼠标平移
    bool MouseRightDown = false; 

    glm::vec2 DownStartScreen;//按下鼠标右键时的鼠标屏幕坐标
    glm::vec3 DownStartWorldHit;//世界空间下的三维坐标点

    //世界空间边界
    float halfW = 0.0f, halfH = 0.0f;
    //相机高度
    float cameraH = 0.0f;

    // 8个预设角度（弧度）
    const float yawList[8] = {
        0.0f,
        45.0f,
        90.0f,
        135.0f,
        180.0f,
        225.0f,
        270.0f,
        315.0f
    };
    int yawIndex = 6; // 当前选中第几个方向，0~7

    void flashCamera(glm::vec3 position = glm::vec3(0.0f, 3.0f, 3.0f), glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f)) {
        Pos = position;
        front.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
        front.y = -sin(glm::radians(pitch));
        front.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
        Front = front;
        Up = up;
        cameraH = position.y;
    }
    void flashSize(float w,float h) {
        halfW = w;
        halfH = h;
    }

    // 切换相机方向：+1顺时针，-1逆时针，自动循环
    void RotateStep(int delta) {
        yawIndex = (yawIndex + delta + 8) % 8;
        yaw = yawList[yawIndex];
        glm::vec3 front;
        front.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
        front.y = -sin(glm::radians(pitch));
        front.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
        Front = glm::normalize(front);
    }

    void chargeKeyAndMouse(SDL_Event& event, float deltaTime) {
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            if (event.button.button == SDL_BUTTON_RIGHT) {
                MouseRightDown = true;
                DownStartScreen.x = event.button.x;
                DownStartScreen.y = event.button.y;
                // 按下瞬间，算出鼠标射线打到地面的点，存起来！
                glm::vec3 rayDir = ScreenToWorldRay(event.button.x, event.button.y, SCR_WIDTH, SCR_HEIGHT, projection, view);
                DownStartWorldHit = RayPlaneIntersect(Pos, rayDir, 0.0f);
            }
        }
        if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            if (event.button.button == SDL_BUTTON_RIGHT) {
                MouseRightDown = false;
            }
        }
        if (event.type == SDL_EVENT_KEY_DOWN) {
            if (event.key.scancode == SDL_SCANCODE_Q) {
                RotateStep(-1);
            }
            if (event.key.scancode == SDL_SCANCODE_E) {
                RotateStep(1);
            }
        }
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            if (MouseRightDown) {
                if (firstMouse) { firstMouse = false; }
                else {
                    float mx = event.motion.x;
                    float mz = event.motion.y;
                    // 当前鼠标的射线地面交点
                    glm::vec3 rayDir = ScreenToWorldRay(mx, mz, SCR_WIDTH, SCR_HEIGHT, projection, view);
                    glm::vec3 currentHit = RayPlaneIntersect(Pos, rayDir, 0.0f);

                    // 核心公式：相机移动量 = 起点击中位置 - 当前击中位置
                    Pos = Pos - (DownStartWorldHit - currentHit);
                    
                    TestSize();
                }
            }
        }
        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            fov -= event.wheel.y;
            if (fov < 1.0f)fov = 1.0f;
            if (fov > 45.0f)fov = 45.0f;
        }
    }
    void chargeKeyDown(float deltaTime) {
        float speed = cameraSpeed * deltaTime;
        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_W])
            Pos += speed * Front;
        if (keys[SDL_SCANCODE_S])
            Pos -= speed * Front;
        if (keys[SDL_SCANCODE_A])
            Pos -= glm::normalize(glm::cross(Front, Up)) * speed;
        if (keys[SDL_SCANCODE_D])
            Pos += glm::normalize(glm::cross(Front, Up)) * speed;
        Pos.y = cameraH;
        //if (yaw == 270.0f) {
        //    Pos.x = glm::clamp(Pos.x, -halfW, halfW);
        //    Pos.z = glm::clamp(Pos.z, -halfH + cameraH, halfH + cameraH);
        //}
        //else if (yaw == 315.0f) {//
        //    Pos.x = glm::clamp(Pos.x, -halfW - cameraH, halfW - cameraH);
        //    Pos.z = glm::clamp(Pos.z, -halfH + cameraH, halfH + cameraH);
        //}
        //else if (yaw == 0.0f) {
        //    Pos.x = glm::clamp(Pos.x, -halfW - cameraH, halfW - cameraH);
        //    Pos.z = glm::clamp(Pos.z, -halfH, halfH);
        //}
        //else if (yaw == 45.0f) {//
        //    Pos.x = glm::clamp(Pos.x, -halfW - cameraH, halfW - cameraH);
        //    Pos.z = glm::clamp(Pos.z, -halfH - cameraH, halfH - cameraH);
        //}
        //else if (yaw == 90.0f) {
        //    Pos.x = glm::clamp(Pos.x, -halfW, halfW);
        //    Pos.z = glm::clamp(Pos.z, -halfH - cameraH, halfH - cameraH);
        //}
        //else if (yaw == 135.0f) {//
        //    Pos.x = glm::clamp(Pos.x, -halfW + cameraH, halfW + cameraH);
        //    Pos.z = glm::clamp(Pos.z, -halfH - cameraH, halfH - cameraH);
        //}
        //else if (yaw == 180.0f) {
        //    Pos.x = glm::clamp(Pos.x, -halfW + cameraH, halfW + cameraH);
        //    Pos.z = glm::clamp(Pos.z, -halfH, halfH);
        //}
        //else if (yaw == 225.0f) {//
        //    Pos.x = glm::clamp(Pos.x, -halfW + cameraH, halfW + cameraH);
        //    Pos.z = glm::clamp(Pos.z, -halfH + cameraH, halfH + cameraH);
        //}
        TestSize();
    }

    void TestSize() {
        int yawInt = static_cast<int>(roundf(yaw));
        if (yawInt == 270) {
            Pos.x = glm::clamp(Pos.x, -halfW, halfW);
            Pos.z = glm::clamp(Pos.z, -halfH + cameraH, halfH + cameraH);
        }
        else if (yawInt == 315) {//
            Pos.x = glm::clamp(Pos.x, -halfW - cameraH, halfW - cameraH);
            Pos.z = glm::clamp(Pos.z, -halfH + cameraH, halfH + cameraH);
        }
        else if (yawInt == 0) {
            Pos.x = glm::clamp(Pos.x, -halfW - cameraH, halfW - cameraH);
            Pos.z = glm::clamp(Pos.z, -halfH, halfH);
        }
        else if (yawInt == 45) {//
            Pos.x = glm::clamp(Pos.x, -halfW - cameraH, halfW - cameraH);
            Pos.z = glm::clamp(Pos.z, -halfH - cameraH, halfH - cameraH);
        }
        else if (yawInt == 90) {
            Pos.x = glm::clamp(Pos.x, -halfW, halfW);
            Pos.z = glm::clamp(Pos.z, -halfH - cameraH, halfH - cameraH);
        }
        else if (yawInt == 135) {//
            Pos.x = glm::clamp(Pos.x, -halfW + cameraH, halfW + cameraH);
            Pos.z = glm::clamp(Pos.z, -halfH - cameraH, halfH - cameraH);
        }
        else if (yawInt == 180) {
            Pos.x = glm::clamp(Pos.x, -halfW + cameraH, halfW + cameraH);
            Pos.z = glm::clamp(Pos.z, -halfH, halfH);
        }
        else if (yawInt == 225) {//
            Pos.x = glm::clamp(Pos.x, -halfW + cameraH, halfW + cameraH);
            Pos.z = glm::clamp(Pos.z, -halfH + cameraH, halfH + cameraH);
        }
    }
    // 射线函数  输入屏幕坐标x,y，屏幕宽高，投影矩阵，视图矩阵
    glm::vec3 ScreenToWorldRay(float sx, float sy, float scrW, float scrH, glm::mat4 proj, glm::mat4 view) {
        // NDC坐标 [-1,1]
        float ndcX = 2.0f * sx / scrW - 1.0f;
        float ndcY = 1.0f - 2.0f * sy / scrH; // SDL y向下，翻转Y
        glm::vec4 clip = glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
        glm::vec4 eye = glm::inverse(proj) * clip;
        eye /= eye.w;
        glm::vec4 world = glm::inverse(view) * eye;
        return glm::vec3(world);
    }
    // 地面求交函数  射线求交 y=0 地面
    glm::vec3 RayPlaneIntersect(glm::vec3 rayOrigin, glm::vec3 rayDir, float planeY = 0.0f) {
        float t = (planeY - rayOrigin.y) / rayDir.y;
        return rayOrigin + rayDir * t;
    }



    //// 生成View矩阵 lookAt
    //glm::mat4 GetView()
    //{
    //    // 算出相机看向地面的方向向量
    //    glm::vec3 lookDir;
    //    lookDir.x = cos(pitch) * cos(yaw);
    //    lookDir.y = -sin(pitch); // Y向下看，俯视！重点，这里容易符号翻车
    //    lookDir.z = cos(pitch) * sin(yaw);
    //    glm::vec3 target = Pos + lookDir;
    //    return glm::lookAt(Pos, target, glm::vec3(0, 1, 0));
    //}
};


double SDL_GetTime();
void SetGLVersion(int main, int next);
void SetScreenRetio(float* retio, unsigned int* scrw, unsigned int* scrh); 
void SetScreenMax(unsigned int* scrw, unsigned int* scrh);

// Custom implementation of the LookAt function
//glm::mat4 calculate_lookAt_matrix(glm::vec3 position, glm::vec3 target, glm::vec3 worldUp)
//{
//    // 1. Position = known
//    // 2. Calculate cameraDirection
//    glm::vec3 zaxis = glm::normalize(position - target);
//    // 3. Get positive right axis vector
//    glm::vec3 xaxis = glm::normalize(glm::cross(glm::normalize(worldUp), zaxis));
//    // 4. Calculate camera up vector
//    glm::vec3 yaxis = glm::cross(zaxis, xaxis);
//
//    // Create translation and rotation matrix
//    // In glm we access elements as mat[col][row] due to column-major layout
//    glm::mat4 translation = glm::mat4(1.0f); // Identity matrix by default
//    translation[3][0] = -position.x; // Third column, first row
//    translation[3][1] = -position.y;
//    translation[3][2] = -position.z;
//    glm::mat4 rotation = glm::mat4(1.0f);
//    rotation[0][0] = xaxis.x; // First column, first row
//    rotation[1][0] = xaxis.y;
//    rotation[2][0] = xaxis.z;
//    rotation[0][1] = yaxis.x; // First column, second row
//    rotation[1][1] = yaxis.y;
//    rotation[2][1] = yaxis.z;
//    rotation[0][2] = zaxis.x; // First column, third row
//    rotation[1][2] = zaxis.y;
//    rotation[2][2] = zaxis.z;
//
//    // Return lookAt matrix as combination of translation and rotation matrix
//    return rotation * translation; // Remember to read from right to left (first translation then rotation)
//}

// Don't forget to replace glm::lookAt with your own version
// view = glm::lookAt(glm::vec3(camX, 0.0f, camZ), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
// view = calculate_lookAt_matrix(glm::vec3(camX, 0.0f, camZ), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));