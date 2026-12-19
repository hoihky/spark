#ifndef AFIRE_MESH_INSTANCE_GLSL
#define AFIRE_MESH_INSTANCE_GLSL

struct RigidMeshInstanceGpu {
    mat4 model;
};

layout(std430, set = 0, binding = 16) readonly buffer RigidMeshInstanceBuffer {
    RigidMeshInstanceGpu instances[];
} rigidMeshInstances;

#endif