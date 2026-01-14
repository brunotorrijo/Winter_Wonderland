#version 330 core
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;

uniform mat4 MVP;
uniform mat4 ModelMatrix;
uniform mat4 depthMVP;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 UV;
out vec4 Position_depth;

void main() {
    gl_Position = MVP * vec4(vertexPosition, 1.0);
    worldPosition = vec3(ModelMatrix * vec4(vertexPosition, 1.0));
    worldNormal = mat3(ModelMatrix) * vertexNormal; 
    UV = vertexUV;
    Position_depth = depthMVP * vec4(worldPosition, 1.0);
}
