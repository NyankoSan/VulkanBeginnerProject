#version 450 core

layout (location = 0) out vec3 vertexColor;

layout (push_constant) uniform GlobalData {
	float uTime;
};

vec2 positions[3] = vec2[](
	vec2(-0.5, -0.5),
	vec2(0.5, -0.5),
	vec2(0.0,  0.5)
);

vec3 colors[3] = vec3[](
	vec3(sin(uTime) * 0.5 + 0.5, 0.0, 0.0),
	vec3(0.0, sin(uTime + 3.14) * 0.5 + 0.5, 0.0),
	vec3(0.0, 0.0, sin(uTime + 3.14 * 0.5) * 0.5 + 0.5)
);

void main() {
	gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
	vertexColor = colors[gl_VertexIndex];
}