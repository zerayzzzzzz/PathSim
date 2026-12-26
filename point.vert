#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 conter;
layout (location = 2) in vec4 color;

out vec2 drawpos;
out vec4 drawcolor;
out vec2 pointconter;

uniform mat4 view;
uniform mat4 projection;

void main(){
	gl_Position = projection * view * vec4(pos,1.0f);
	pointconter = vec2(conter.x, conter.z);
	drawpos = vec2(pos.x, pos.z);
	drawcolor = color;
}