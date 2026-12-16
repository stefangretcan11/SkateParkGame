#version 410 core

layout(location = 0) in vec3 vPosition;

uniform mat4 view;
uniform mat4 projection;

out vec3 skyDirection;

void main() {
    skyDirection = vPosition;
    vec4 position = projection * view * vec4(vPosition, 1.0);
    gl_Position = position.xyww;
}