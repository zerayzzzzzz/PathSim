#include"glclass.h"

unsigned int SCR_WIDTH = 1200;
unsigned int SCR_HEIGHT = 900;
float SCR_RETIO = SCR_HEIGHT / SCR_WIDTH;

//着色器类方法实现
// 构造函数：运行时生成着色器程序
// ------------------------------------------------------------------------
Shader::Shader(const char* vertexPath, const char* geometricPath, const char* fragmentPath, bool path) {
    // 1. 从文件路径读取顶点/片段着色器源代码
    std::string vertexCode;
    std::string geometricCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream gShaderFile;
    std::ifstream fShaderFile;
    // 确保ifstream对象可以抛出异常
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    gShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try {
        // 打开文件
        vShaderFile.open(vertexPath);
        gShaderFile.open(geometricPath);
        fShaderFile.open(fragmentPath);
        std::stringstream vShaderStream, gShaderStream, fShaderStream;
        // 将文件缓冲区内容读取到字符串流
        vShaderStream << vShaderFile.rdbuf();
        gShaderStream << gShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        // 关闭文件句柄
        vShaderFile.close();
        gShaderFile.close();
        fShaderFile.close();
        // 将字符串流转换为std::string
        vertexCode = vShaderStream.str();
        geometricCode = gShaderStream.str();
        fragmentCode = fShaderStream.str();
    }
    catch (std::ifstream::failure& e) {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << e.what() << std::endl;
        ID = 0;
        return;
    }
    if (vertexCode.empty() || geometricCode.empty() || fragmentCode.empty())
    {
        std::cout << "ERROR::SHADER::FILE EMPTY" << std::endl;
        ID = 0;
        return;
    }
    const char* vShaderCode = vertexCode.c_str();
    const char* gShaderCode = geometricCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    // 2. 编译着色器
    unsigned int vertex, geometric, fragment;
    // 顶点着色器
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");
    //几何着色器
    geometric = glCreateShader(GL_GEOMETRY_SHADER);
    glShaderSource(geometric, 1, &gShaderCode, NULL);
    glCompileShader(geometric);
    checkCompileErrors(geometric, "GEOMETRY");
    // 片段着色器
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");
    // 着色器程序
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, geometric);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");
    // 着色器已经链接进程序对象，不再需要，可以删除
    glDeleteShader(vertex);
    glDeleteShader(geometric);
    glDeleteShader(fragment);
}
Shader::Shader(const char* vertexShaderSource, const char* geometricShaderSource, const char* fragmentShaderSource) {
    //顶点着色器
    unsigned int vertexShader;//创建一个着色器对象ID
    vertexShader = glCreateShader(GL_VERTEX_SHADER);//将ID赋值
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);//将着色器源码附加到着色器对象
    glCompileShader(vertexShader);//编译
    checkCompileErrors(vertexShader, "VERTEX");//检查错误
    //几何着色器
    unsigned int geometricShader;
    geometricShader = glCreateShader(GL_GEOMETRY_SHADER);
    glShaderSource(geometricShader, 1, &geometricShaderSource, NULL);
    glCompileShader(geometricShader);
    checkCompileErrors(geometricShader, "GEOMETRY");
    //片段着色器
    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    checkCompileErrors(fragmentShader, "FRAGMENT");
    //着色器程序
    ID = glCreateProgram();//创建着色器程序
    //将之前编译的着色器附加到着色器对象上
    glAttachShader(ID, vertexShader);
    glAttachShader(ID, geometricShader);
    glAttachShader(ID, fragmentShader);
    glLinkProgram(ID);//链接附加到着色器程序上的着色器对象
    checkCompileErrors(ID, "PROGRAM");//检查错误
    //删除不需要的着色器对象
    glDeleteShader(vertexShader);
    glDeleteShader(geometricShader);
    glDeleteShader(fragmentShader);
}
Shader::Shader(const char* vertexPath, const char* fragmentPath, bool path) {
    // 1. 从文件路径读取顶点/片段着色器源代码
    std::string vertexCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;
    // 确保ifstream对象可以抛出异常
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try {
        // 打开文件
        vShaderFile.open(vertexPath);
        fShaderFile.open(fragmentPath);
        std::stringstream vShaderStream, gShaderStream, fShaderStream;
        // 将文件缓冲区内容读取到字符串流
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        // 关闭文件句柄
        vShaderFile.close();
        fShaderFile.close();
        // 将字符串流转换为std::string
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
    }
    catch (std::ifstream::failure& e) {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << e.what() << std::endl;
        ID = 0;
        return;
    }
    if (vertexCode.empty() || fragmentCode.empty())
    {
        std::cout << "ERROR::SHADER::FILE EMPTY" << std::endl;
        ID = 0;
        return;
    }
    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    // 2. 编译着色器
    unsigned int vertex, fragment;
    // 顶点着色器
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");
    // 片段着色器
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");
    // 着色器程序
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");
    // 着色器已经链接进程序对象，不再需要，可以删除
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}
Shader::Shader(const char* vertexShaderSource, const char* fragmentShaderSource) {
    //顶点着色器
    unsigned int vertexShader;//创建一个着色器对象ID
    vertexShader = glCreateShader(GL_VERTEX_SHADER);//将ID赋值
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);//将着色器源码附加到着色器对象
    glCompileShader(vertexShader);//编译
    checkCompileErrors(vertexShader, "VERTEX");//检查错误
    //片段着色器
    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    checkCompileErrors(fragmentShader, "FRAGMENT");
    //着色器程序
    ID = glCreateProgram();//创建着色器程序
    //将之前编译的着色器附加到着色器对象上
    glAttachShader(ID, vertexShader);
    glAttachShader(ID, fragmentShader);
    glLinkProgram(ID);//链接附加到着色器程序上的着色器对象
    checkCompileErrors(ID, "PROGRAM");//检查错误
    //删除不需要的着色器对象
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}
// 激活着色器程序
void Shader::use() {
    if(ID) glUseProgram(ID);
}
// uniform 工具函数
void Shader::setBool(const std::string& name, const bool value) const {
    glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
}
void Shader::setInt(const std::string& name, const int value) const {
    glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
}
void Shader::setFloat(const std::string& name, const float value) const {
    glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
}
void Shader::setIvec2(const std::string& name, const glm::ivec2 vec) const {
    glUniform2i(glGetUniformLocation(ID, name.c_str()), vec.x, vec.y);
}
void Shader::setFvec2(const std::string& name, const glm::vec2 vec) const {
    glUniform2f(glGetUniformLocation(ID, name.c_str()), vec.x, vec.y);
}
void Shader::setIvec3(const std::string& name, const glm::ivec3 vec) const {
    glUniform3i(glGetUniformLocation(ID, name.c_str()), vec.x, vec.y, vec.z);
}
void Shader::setFvec3(const std::string& name, const glm::vec3 vec) const {
    glUniform3f(glGetUniformLocation(ID, name.c_str()), vec.x, vec.y, vec.z);
}
void Shader::setIvec4(const std::string& name, const glm::ivec4 vec) const {
    glUniform4i(glGetUniformLocation(ID, name.c_str()), vec.x, vec.y, vec.z, vec.w);
}
void Shader::setFvec4(const std::string& name, const float r, const float g, const float b, const float a) const {
    glUniform4f(glGetUniformLocation(ID, name.c_str()), r, g, b, a);
}
void Shader::setFvec4(const std::string& name, const glm::vec4 vec) const {
    glUniform4f(glGetUniformLocation(ID, name.c_str()), vec.x, vec.y, vec.z, vec.w);
}
void Shader::setM3fv(const std::string& name, const glm::mat3 matrix) const {
    glUniformMatrix3fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(matrix));
}
void Shader::setM4fv(const std::string& name, const glm::mat4 matrix) const {
    glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(matrix));
}

//释放着色器程序
void Shader::Delete() {
    if (ID) {
        glDeleteProgram(ID);
        ID = 0;
    }
}
// 工具函数：检查着色器编译、链接错误
void Shader::checkCompileErrors(unsigned int shader, std::string type) {
    int success;
    char infoLog[1024];
    if (type != "PROGRAM")
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
    else
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
}

//纹理类方法实现
Texture::Texture(const char* path, int sampler, int Smod, int Tmod, int MINmod, int MAGmod) {
    glGenTextures(1, &ID);//参一为生成纹理的数量
    glBindTexture(GL_TEXTURE_2D, ID);
    samplerValue = sampler;
    ////设置纹理环绕方式
    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    ////若选择GL_CLAMP_TO_BORDER(超出的坐标为用户指定的边缘颜色)需指定一个边缘颜色
    ////float borderColor[] = { 1.0f,1.0f,0.0f,1.0f };
    ////glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    ////纹理过滤_放大时使用线性过滤减少颗粒感，缩小时使用临近过滤增加清晰度
    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    ////多级渐远纹理设置_放大过滤选项设置多级渐远纹理过滤选项是多余的
    ////glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    if (Smod == 0) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    else if (Smod == 1)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    else if (Smod == 2)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    else if (Smod == 3)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    else {
        std::cout << "Failed to set tex mod" << std::endl;
        return;
    }
    if (Tmod == 0) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    else if (Tmod == 1)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    else if (Tmod == 2)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    else if (Tmod == 3)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    else {
        std::cout << "Failed to set tex mod" << std::endl;
        return;
    }
    if (MINmod == 0) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    else if (MINmod == 1)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    else if (MINmod == 2)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
    else if (MINmod == 3)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
    else if (MINmod == 2)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
    else if (MINmod == 3)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    else {
        std::cout << "Failed to set tex mod" << std::endl;
        return;
    }
    if (MAGmod == 0) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    else if (MAGmod == 1)glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    else {
        std::cout << "Failed to set tex mod" << std::endl;
        return;
    }
    unsigned char* data;
    if(TestTail(path) == "png")data = stbi_load(path, &width, &height, &nrChannels, 4);
    else data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        //std::cout << format << " " << TestTail(path) << std::endl;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        //if (TestTail(path) == "png") {
        //    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        //    glGenerateMipmap(GL_TEXTURE_2D);
        //}
        //else if (TestTail(path) == "jpg") {
        //    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        //    //参一指定纹理目标，参二给纹理指定多级渐远纹理的级别 0是基本，参三为纹理储存格式，图象只有RGB值就存为RGB
        //    //参四参五设置纹理宽高，参六固定为0，参七参八定义原图格式与数据类型 使用RGB值加载并存储为char(byte)数组
        //    //最后一参是真正的图像数据
        //    glGenerateMipmap(GL_TEXTURE_2D);//给当前绑定的纹理自动生成所有需要的多级渐远纹理
        //}
        //else if (TestTail(path) == "jpeg") {
        //    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        //    glGenerateMipmap(GL_TEXTURE_2D);
        //}
    }
    else {
        std::cout << "Failed to load texture." << std::endl;
    }
    stbi_image_free(data);
}

void Texture::use() {
    glActiveTexture(GL_TEXTURE0 + samplerValue);//绑定纹理单元_最多到GL_TEXTRUE15/(GL_TEXTRUE0+15)
    glBindTexture(GL_TEXTURE_2D, ID); // 绑定该纹理，让之后纹理指令都可配置当前绑定的纹理
}

void Texture::Delete() {
    if (ID) {
        glDeleteTextures(1, &ID);
        ID = width = height = nrChannels = samplerValue = 0;
    }
}

std::string Texture::TestTail(const char* path) {
    std::string strs = path;
    bool del = false;
    for (int i = strs.size() - 1; i >= 0; --i) {
        if (strs[i] == '.') del = true;
        if (del)strs.erase(strs.begin() + i);
    }
    for (int i = 0; i < strs.size(); ++i) {
        if (strs[i] >= 'A' && strs[i] <= 'Z')strs[i] += 32;
    }
    return strs;
}

//VBO类方法实现
VBO::VBO(float* vertices, int byte, int bufferMod) {
    glGenBuffers(1, &ID);//生成一个带缓冲ID的VBO对象
    glBindBuffer(GL_ARRAY_BUFFER, ID);//把新创建的缓冲绑定到GL_ARRAY_BUFFER目标上
    //把之前定义的顶点数据复制到缓冲的内存中
    if (bufferMod == 0)glBufferData(GL_ARRAY_BUFFER, byte, vertices, GL_STATIC_DRAW);
    else if (bufferMod == 1)glBufferData(GL_ARRAY_BUFFER, byte, vertices, GL_DYNAMIC_DRAW);
    else if (bufferMod == 2)glBufferData(GL_ARRAY_BUFFER, byte, vertices, GL_STREAM_DRAW);
    else {
        glDeleteBuffers(1, &ID);
        std::cout << "VBO CREATE FAILED" << std::endl;
        return;
    }
    bytes = byte;
}
void VBO::set(int byte, int typesize, int bufferMod) {
    glGenBuffers(1, &ID);//生成一个带缓冲ID的VBO对象
    glBindBuffer(GL_ARRAY_BUFFER, ID);//把新创建的缓冲绑定到GL_ARRAY_BUFFER目标上
    if (bufferMod == 0)glBufferData(GL_ARRAY_BUFFER, byte, nullptr, GL_STATIC_DRAW);
    else if (bufferMod == 1)glBufferData(GL_ARRAY_BUFFER, byte, nullptr, GL_DYNAMIC_DRAW);
    else if (bufferMod == 2)glBufferData(GL_ARRAY_BUFFER, byte, nullptr, GL_STREAM_DRAW);
    else {
        glDeleteBuffers(1, &ID);
        std::cout << "VBO CREATE FAILED" << std::endl;
        return;
    }
    bytes = byte;
    typeSize = typesize;
}
void VBO::use() {
    glBindBuffer(GL_ARRAY_BUFFER, ID);
}
void VBO::draw(int dmod, int begin, int pointsize) {
    glDrawArrays(dmod, begin, pointsize);
}
void VBO::Delete() {
    if (ID) {
        glDeleteBuffers(1, &ID);
        ID = 0;
        bytes = 0;
    }
}

//VAO类方法实现
void VAO::set() {
    if (!ID) glGenVertexArrays(1, &ID);
}
void VAO::use() {
    //绑定即可使用
    glBindVertexArray(ID);
}
void VAO::unuse() {
    //绘制完成后可选解绑
    glBindVertexArray(0);
}
void VAO::Delete() {
    if (ID) {
        glDeleteVertexArrays(1, &ID);
        ID = 0;
    }
}

//EBO方法实现
EBO::EBO(unsigned int* indices, int bytei, int mod) {
    glGenBuffers(1, &ID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ID);
    if (mod == 0)glBufferData(GL_ELEMENT_ARRAY_BUFFER, bytei, indices, GL_STATIC_DRAW);
    else if (mod == 1)glBufferData(GL_ELEMENT_ARRAY_BUFFER, bytei, indices, GL_DYNAMIC_DRAW);
    else if (mod == 2)glBufferData(GL_ELEMENT_ARRAY_BUFFER, bytei, indices, GL_STREAM_DRAW);
    else {
        glDeleteBuffers(1, &ID);
        std::cout << "EBO CREATE FAILED" << std::endl;
    }
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, bytei, indices, mod);
}
void EBO::use() {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ID);
}
void EBO::draw(int dmod, int pointsize, int searchmod, int offset) {
    glDrawElements(dmod, pointsize, searchmod, (void*)offset);
}
void EBO::Delete() {
    if (ID) {
        glDeleteBuffers(1, &ID);
        ID = 0;
    }
}



double SDL_GetTime() {
    Uint64 counter = SDL_GetPerformanceCounter();
    Uint64 freq = SDL_GetPerformanceFrequency();
    return static_cast<double>(counter) / static_cast<double>(freq);
}

void SetGLVersion(int main, int next) {
    // 设置OpenGL上下文属性，等价glfwWindowHint
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, main);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, next);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

}

void SetScreenRetio(float* retio, unsigned int* scrw, unsigned int* scrh) {
    // 获取主显示器尺寸
    // 用SDL3原生接口拿到主显示器ID，不要硬写0
    SDL_DisplayID displayId = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* dm = SDL_GetDesktopDisplayMode(displayId);
    if (dm) {
        *retio = ((float)dm->h / 10 * 9) / (float)dm->w;
        *scrw = dm->w / 4 * 3;
        *scrh = *scrw * *retio;
    }
    else std::cout << "获取显示器尺寸失败" << std::endl;
}
void SetScreenMax(unsigned int* scrw, unsigned int* scrh) {
    SDL_DisplayID displayId = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* dm = SDL_GetDesktopDisplayMode(displayId);
    if (*scrw > dm->w)*scrw = dm->w;
    if (*scrh > dm->h)*scrh = dm->h;
}