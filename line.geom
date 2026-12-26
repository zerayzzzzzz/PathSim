#version 330 core
//#version 330 core后面不能有任何字符
//这是DS写的，有空学习一下geom
layout(lines) in;
layout(triangle_strip, max_vertices = 4) out;

in  vec2 drawpos[];
in  vec4 drawcolor[];

out vec2 pos;          // 与 line.frag 的 in vec2 pos 对应
out vec4 color;        // 与 line.frag 的 in vec4 color 对应

uniform float lineWidth;   // 线宽,单位:像素(视口像素)
uniform vec2  screenSize;  // 视口像素尺寸 vec2(width, height)

void main()
{
    // ---------- 1. 取两端点,透视除法 -> NDC ----------
    vec4 p0 = gl_in[0].gl_Position;
    vec4 p1 = gl_in[1].gl_Position;
    p0.xyz /= p0.w;
    p1.xyz /= p1.w;

    // ---------- 2. NDC -> 像素坐标 ----------
    vec2 halfSize = screenSize * 0.5;
    vec2 s0 = p0.xy * halfSize + halfSize;
    vec2 s1 = p1.xy * halfSize + halfSize;

    // ---------- 3. 线段方向 + 法线(像素空间) ----------
    vec2 d = s1 - s0;
    float len = length(d);
    vec2 dir = (len > 1e-6) ? d / len : vec2(1.0, 0.0);  // 防 0/0 产生 NaN
    vec2 normal = vec2(-dir.y, dir.x);

    // ---------- 4. 像素偏移 -> NDC 偏移 ----------
    vec2 ndcOffset = normal * (lineWidth * 0.5) / halfSize;

    // ---------- 5. 两端各向法线正负各偏移一个顶点 ----------
    vec4 v0 = vec4(p0.xy + ndcOffset, p0.z, 1.0);
    vec4 v1 = vec4(p0.xy - ndcOffset, p0.z, 1.0);
    vec4 v2 = vec4(p1.xy + ndcOffset, p1.z, 1.0);
    vec4 v3 = vec4(p1.xy - ndcOffset, p1.z, 1.0);

    // ---------- 6. triangle_strip:两个三角形拼成一个四边形 ----------
    gl_Position = v0;  pos = drawpos[0];  color = drawcolor[0];  EmitVertex();
    gl_Position = v1;  pos = drawpos[0];  color = drawcolor[0];  EmitVertex();
    gl_Position = v2;  pos = drawpos[1];  color = drawcolor[1];  EmitVertex();
    gl_Position = v3;  pos = drawpos[1];  color = drawcolor[1];  EmitVertex();

    EndPrimitive();
}