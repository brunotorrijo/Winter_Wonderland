#version 330 core
layout(location = 0) in vec3 vertexPosition_modelspace;

uniform mat4 depthMVP;
uniform mat4 ModelMatrix;

void main(){
    gl_Position =  depthMVP * ModelMatrix * vec4(vertexPosition_modelspace,1);
}
