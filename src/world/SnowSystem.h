#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

struct SnowSystem {
    GLuint programID;
    GLuint vao;
    GLuint vbo;
    int particleCount = 1000;

    GLuint vpMatrixID;
    GLuint cameraPositionID;
    GLuint timeID;
    GLuint colorID;

    void initialize();
    void render(glm::mat4 vp, glm::vec3 camPos, float time);
    void cleanup();
};
