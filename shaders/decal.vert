#version 450
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 inPosition;

#include "scene_ubo.glsl"
#include "decal_push.glsl"

layout(location = 0) out vec3 vWorldPos;

void main() {
    vec4 world = push.model * vec4(inPosition, 1.0);
    vWorldPos = world.xyz;
    gl_Position = ubo.viewProj * world;
}