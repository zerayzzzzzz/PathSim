#version 330 core
layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 color;

out vec2 vPos;
out vec2 vUv; // 传给片段 shader 的 UV
out vec4 vColor; // 传给片段 shader 的颜色

uniform mat4 view;
uniform mat4 projection;

void main() {
    // pos 已经是 NDC，直接输出；z 固定为 0
    gl_Position = projection * view * vec4(pos.x, pos.y, pos.z, 1.0);
	vPos = vec2(pos.x, pos.z); 
    vUv = uv;
    vColor = color;
}