#version 330 core
out vec4 fragcolor;
in vec2 drawpos;
in vec4 drawcolor;

uniform vec4 side;

void main (){
	if (drawpos.x >= side.x && drawpos.x <= side.z && drawpos.y >= side.y && drawpos.y <= side.w) fragcolor = drawcolor;
	else discard;
}