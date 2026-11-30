#version 450
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec4 inTangent;
layout(location = 4) in vec4 inJointsPacked;
layout(location = 5) in vec4 inWeights;

#include "mesh_instance.glsl"

layout(push_constant) uniform ShadowPush {
    mat4 model;
    mat4 lightViewProj;
    int useSkinning;
    int jointCount;
    int instanceBase;
    int _sp1;
} sp;

void main() {
    const uint base = uint(max(sp.instanceBase, 0));
    mat4 instanceModel = rigidMeshInstances.instances[base + uint(gl_InstanceIndex)].model;
    vec4 wp = instanceModel * vec4(inPosition, 1.0);
    gl_Position = sp.lightViewProj * vec4(wp.xyz, 1.0);
}