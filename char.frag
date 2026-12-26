#version 330 core
out vec4 fragColor;

in vec2 vPos;
in vec2 vUv;
in vec4 vColor;

// 字体图集纹理
uniform sampler2D fontAtlas;
uniform vec4 side;

void main() {
    // 图集是单通道 GL_R8，采样值在 .r 里
    float alpha = texture(fontAtlas, vUv).r;
    // 用字形灰度作为透明度，叠加上文字颜色
    if (vPos.x >= side.x && vPos.x <= side.z && vPos.y >= side.y && vPos.y <= side.w) fragColor = vec4(vColor.rgb, vColor.a * alpha);
	else discard;
    //fragColor = vec4(vColor.rgb, vColor.a * alpha);
}