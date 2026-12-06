#ifndef SPARK_DECAL_PUSH_GLSL
#define SPARK_DECAL_PUSH_GLSL

layout(push_constant) uniform DecalPush {
    mat4 model;
    mat4 projectorWorldInv;
    vec4 halfExtentsOpacity;
    int textureLayer;
} push;

#endif