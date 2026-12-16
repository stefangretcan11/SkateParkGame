#version 410 core

in vec3 skyDirection;
out vec4 color;

uniform samplerCube skybox;

void main() {
    color = texture(skybox, skyDirection);
}