#version 330 core
out vec4 fragcolor;
in vec2 drawpos;
in vec2 pointconter;
in vec4 drawcolor;

uniform vec4 side;
uniform float radius;

void main (){
	if (distance(drawpos, pointconter) > radius)discard;
	if (drawpos.x >= side.x && drawpos.x <= side.z && drawpos.y >= side.y && drawpos.y <= side.w) fragcolor = drawcolor;
	else discard;
}