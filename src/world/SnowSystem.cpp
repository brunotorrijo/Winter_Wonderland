#include "SnowSystem.h"
#include <render/shader.h>
#include <cstdlib>
#include <vector>

void SnowSystem::initialize() {
    programID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/snow.vert", 
                                    "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/snow.frag");

    vpMatrixID = glGetUniformLocation(programID, "VP");
    cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
    timeID = glGetUniformLocation(programID, "time");
    colorID = glGetUniformLocation(programID, "color");

    // generate random positions in a box
    std::vector<GLfloat> particles;
    float boxSize = 200.0f; // initial spread (will be wrapped in shader)

    for (int i = 0; i < particleCount; i++) {
        float x = (static_cast<float>(rand()) / RAND_MAX) * boxSize - boxSize/2.0f;
        float y = (static_cast<float>(rand()) / RAND_MAX) * 1000.0f; // height spread, increased because it looked too blocky
        float z = (static_cast<float>(rand()) / RAND_MAX) * boxSize - boxSize/2.0f;
        
        particles.push_back(x);
        particles.push_back(y);
        particles.push_back(z);
    }

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, particles.size() * sizeof(float), particles.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindVertexArray(0);
}

void SnowSystem::render(glm::mat4 vp, glm::vec3 camPos, float time) {
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // glDepthMask(GL_FALSE); // particles disappeared when looked at against the skybox, problem rendering wehn enabled

    glUseProgram(programID);
    
    glUniformMatrix4fv(vpMatrixID, 1, GL_FALSE, &vp[0][0]);
    glUniform3fv(cameraPositionID, 1, &camPos[0]);
    glUniform1f(timeID, time);
    static glm::vec4 snowColor(1.0f, 1.0f, 1.0f, 0.4f);
    glUniform4fv(colorID, 1, &snowColor[0]);

    glBindVertexArray(vao);
    glDrawArrays(GL_POINTS, 0, particleCount);
    glBindVertexArray(0);

    glDisable(GL_BLEND);
    // glDepthMask(GL_TRUE);
}

void SnowSystem::cleanup() {
    glDeleteProgram(programID);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}
