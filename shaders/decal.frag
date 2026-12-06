#version 450
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 vWorldPos;

#include "scene_ubo.glsl"
#include "scene_screen.glsl"
#include "decal_push.glsl"

layout(set = 0, binding = 1) uniform sampler2DArray sceneTextures;
layout(set = 0, binding = 13) uniform sampler2D sceneOpaqueColor;
layout(set = 0, binding = 14) uniform sampler2D sceneOpaqueDepth;

layout(location = 0) out vec4 outColor;

const float DECAL_SCENE_DEPTH_SKY = 0.9999;
const float DECAL_DEPTH_REJECT_METERS = 0.08;

void main() {
    vec4 local = push.projectorWorldInv * vec4(vWorldPos, 1.0);
    vec3 localPos = local.xyz;
    if (abs(localPos.x) > 0.5 || abs(localPos.y) > 0.5 || abs(localPos.z) > 0.5) {
        discard;
    }

    vec2 screenUv = sparkSceneFragmentScreenUv();
    vec2 depthUv = sparkSceneOpaqueTextureUv(screenUv);
    float sceneDepth = texture(sceneOpaqueDepth, depthUv).r;
    if (sceneDepth >= DECAL_SCENE_DEPTH_SKY) {
        discard;
    }

    vec3 surfaceWorld = sparkSceneReconstructWorld(screenUv, sceneDepth);
    vec4 surfaceLocal = push.projectorWorldInv * vec4(surfaceWorld, 1.0);
    if (abs(surfaceLocal.x) > 0.5 || abs(surfaceLocal.y) > 0.5 || abs(surfaceLocal.z) > 0.5) {
        discard;
    }
    if (abs(surfaceLocal.z - localPos.z) > DECAL_DEPTH_REJECT_METERS) {
        discard;
    }

    vec2 decalUv = localPos.xy + vec2(0.5);
    if (push.textureLayer < 0) {
        discard;
    }
    vec4 decalSample = texture(sceneTextures, vec3(decalUv, float(push.textureLayer)));
    float blend = decalSample.a * push.halfExtentsOpacity.w;
    if (blend <= 1e-4) {
        discard;
    }

    vec3 under = texelFetch(sceneOpaqueColor, sparkSceneOpaquePixel(screenUv), 0).rgb;
    vec3 decalAlbedo = decalSample.rgb;
    float roughMix = decalSample.g;
    float metalMix = decalSample.b;
    vec3 litBase = under * (1.0 - metalMix * blend * 0.35);
    vec3 tinted = mix(litBase, litBase * decalAlbedo, blend);
    tinted *= mix(1.0, 0.65 + 0.35 * roughMix, blend);
    outColor = vec4(tinted, blend);
}