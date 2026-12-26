#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec4 color;

out vec2 drawpos;
out vec4 drawcolor;

uniform mat4 view;
uniform mat4 projection;

void main(){
	gl_Position = projection * view * vec4(pos.x,pos.y,pos.z,1.0f);
	drawpos = vec2(pos.x, pos.z); 
	drawcolor = color;
}