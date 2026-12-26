#version 330 core
out vec4 fragcolor;
in vec2 pos;
in vec4 color;

uniform vec4 side;

void main (){
	if (pos.x >= side.x && pos.x <= side.z && pos.y >= side.y && pos.y <= side.w) fragcolor = color;
	else discard;
}