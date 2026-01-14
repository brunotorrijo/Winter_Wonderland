#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

struct Skybox {
    GLuint vao;
    GLuint programID;
    GLuint projectionID, viewID;
    GLuint textureID;

    void initialize();
    void render(glm::mat4 view, glm::mat4 projection);
    void cleanup();
};
