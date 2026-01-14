#version 330 core
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;

// per-instance model matrix (uses locations 3-6, one vec4 per column)
layout(location = 3) in mat4 instanceModelMatrix;

uniform mat4 ViewProjection;
uniform mat4 depthMVP;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 UV;
out vec4 Position_depth;

void main() {
    // apply instance model matrix
    vec4 worldPos = instanceModelMatrix * vec4(vertexPosition, 1.0);
    worldPosition = worldPos.xyz;
    worldNormal = mat3(instanceModelMatrix) * vertexNormal;
    
    gl_Position = ViewProjection * worldPos;
    Position_depth = depthMVP * worldPos;
    UV = vertexUV;
}
