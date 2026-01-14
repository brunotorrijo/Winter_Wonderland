#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;

layout(location = 3) in vec4 jointIndices; 
layout(location = 4) in vec4 jointWeights;

// output data
out vec3 worldPosition;
out vec3 worldNormal;
out vec4 Position_depth;

// uniforms
uniform mat4 MVP;
uniform mat4 ModelMatrix;
uniform mat4 depthMVP;
// 25 matches the number of joints in this specific bot
uniform mat4 jointMatrices[25]; 

void main() {
    // LINEAR BLEND SKINNING
    // calculate a "Skin Matrix" by blending the matrices of the 4 joints that influence this vertex, using their respective weights.
    
    mat4 skinMatrix = 
        jointWeights.x * jointMatrices[int(jointIndices.x)] +
        jointWeights.y * jointMatrices[int(jointIndices.y)] +
        jointWeights.z * jointMatrices[int(jointIndices.z)] +
        jointWeights.w * jointMatrices[int(jointIndices.w)];

    // apply the skin matrix to the original position, this moves the vertex from T-Pose to the current animation pose
    vec4 skinnedPosition = skinMatrix * vec4(vertexPosition, 1.0);
    
    // apply the skin matrix to the normal (ignoring translation)
    vec4 skinnedNormal = skinMatrix * vec4(vertexNormal, 0.0);

    // transform the skinned position to clip space
    gl_Position =  MVP * skinnedPosition;

    // pass the skinned world data to the fragment shader for lighting
    worldPosition = (ModelMatrix * skinnedPosition).xyz;
    worldNormal = normalize((ModelMatrix * skinnedNormal).xyz);
    
    Position_depth = depthMVP * vec4(worldPosition, 1.0);
}