#version 330 core
layout (location = 0) in vec3 aPos;

out vec3 TexCoords;

uniform mat4 projection;
uniform mat4 view;

void main()
{
    TexCoords = aPos;
    // Remove translation from view matrix to keep skybox centered on camera
    mat4 viewNoTrans = mat4(mat3(view)); 
    vec4 pos = projection * viewNoTrans * vec4(aPos, 1.0);
    gl_Position = pos.xyww; // z = w means z/w = 1.0 (far plane)
}
