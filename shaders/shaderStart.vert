#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;

out vec4 fragPosLightSpace;
uniform mat4 lightSpaceTrMatrix;

uniform bool windOn;
uniform float windTime;

vec3 applyWind(vec3 position, vec2 texCoords) {

    ivec2 tile = ivec2(texCoords * 8.0);
    int materialIndex = tile.x + (7 - tile.y) * 8;

  if (windOn && materialIndex >= 21 && materialIndex <= 25) {
        float height = smoothstep(2.2, 5.0, position.y);
        float sway = sin(windTime * 1.8 + position.x * 0.35);
        position.x += sway * height * 0.18;
    }

    return position;
}

void main() {
    vec4 position = vec4(applyWind(vPosition, vTexCoords), 1.0);

    fragPosLightSpace = lightSpaceTrMatrix * model * position;
    fPosEye = view * model * position;
    fNormal = normalize(normalMatrix * vNormal);
    fTexCoords = vTexCoords;

    gl_Position = projection * fPosEye;
}