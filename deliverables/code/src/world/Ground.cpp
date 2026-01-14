// THE SNOW TEXTURE IS AI GENERATED FROM GOOGLE GEMINI, DETAILS IN THE ACCREDITATIONS DOCUMENT
// had some issues with snow rendering so I debugged the code with AI, some code was AI generated
// the issue occurred due to the inconsistency in the hilly terrain, texture was not displaying properly


#include "Ground.h"
#include <render/shader.h>
#include <render/TextureLoader.h>
#include <vector>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

void Ground::initialize() {
    programID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/ground.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/ground.frag");
    if (programID == 0) {
        // Try relative path from project root
        programID = LoadShadersFromFile("src/render/ground.vert", "src/render/ground.frag");
    }
    
    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    vpMatrixID = glGetUniformLocation(programID, "ViewProjection");
    modelMatrixID = glGetUniformLocation(programID, "ModelMatrix");
    lightPositionID = glGetUniformLocation(programID, "lightPosition");
    lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
    ambientIntensityID = glGetUniformLocation(programID, "ambientIntensity");
    textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
    fogColorID = glGetUniformLocation(programID, "fogColor");
    fogDensityID = glGetUniformLocation(programID, "fogDensity");

    textureID = loadTexture("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/textures/snow.png");
    if (textureID == 0) {
        textureID = loadTexture("src/textures/snow.png");
    }

    // create mesh (Subdivided Grid)
    std::vector<GLfloat> vertices;
    std::vector<GLfloat> uvs;
    std::vector<GLfloat> normals;
    
    float size = 2000.0f; // total size of tile
    int segments = 100; // number of subdivisions
    float step = size / segments;
    float uvScale = 20.0f; // texture tiling factor

    for (int z = 0; z < segments; ++z) {
        for (int x = 0; x < segments; ++x) {
            float x0 = -size/2 + x * step;
            float z0 = -size/2 + z * step;
            float x1 = x0 + step;
            float z1 = z0 + step;

            float y00 = 0.0f;
            float y10 = 0.0f;
            float y01 = 0.0f;
            float y11 = 0.0f;
            
            // normals for flat plane (up)
            // shader will calculate true normals
            glm::vec3 n00(0,1,0);
            glm::vec3 n10(0,1,0);
            glm::vec3 n01(0,1,0);
            glm::vec3 n11(0,1,0);

            // calculate continuous UVs
            float u0 = (float)x / segments;
            float v0 = (float)z / segments;
            float u1 = (float)(x + 1) / segments;
            float v1 = (float)(z + 1) / segments;

            // Triangle 1 (CCW: x0,z0 -> x0,z1 -> x1,z0) -> (00 -> 01 -> 10)
            // x0,z0 (00)
            vertices.push_back(x0); vertices.push_back(y00); vertices.push_back(z0);
            uvs.push_back(u0); uvs.push_back(v0);
            normals.push_back(n00.x); normals.push_back(n00.y); normals.push_back(n00.z);

            // x0,z1 (01)
            vertices.push_back(x0); vertices.push_back(y01); vertices.push_back(z1);
            uvs.push_back(u0); uvs.push_back(v1);
            normals.push_back(n01.x); normals.push_back(n01.y); normals.push_back(n01.z);

            // x1,z0 (10)
            vertices.push_back(x1); vertices.push_back(y10); vertices.push_back(z0);
            uvs.push_back(u1); uvs.push_back(v0);
            normals.push_back(n10.x); normals.push_back(n10.y); normals.push_back(n10.z);

            // Triangle 2 (CCW: x1,z1 -> x1,z0 -> x0,z1) -> (11 -> 10 -> 01)
            // x1,z1 (11)
            vertices.push_back(x1); vertices.push_back(y11); vertices.push_back(z1);
            uvs.push_back(u1); uvs.push_back(v1);
            normals.push_back(n11.x); normals.push_back(n11.y); normals.push_back(n11.z);

            // x1,z0 (10)
            vertices.push_back(x1); vertices.push_back(y10); vertices.push_back(z0);
            uvs.push_back(u1); uvs.push_back(v0);
            normals.push_back(n10.x); normals.push_back(n10.y); normals.push_back(n10.z);

            // x0,z1 (01)
            vertices.push_back(x0); vertices.push_back(y01); vertices.push_back(z1);
            uvs.push_back(u0); uvs.push_back(v1);
            normals.push_back(n01.x); normals.push_back(n01.y); normals.push_back(n01.z);
        }
    }
    
    // Scale UVs
    for(size_t i=0; i<uvs.size(); i++) uvs[i] *= uvScale;

    vertexCount = vertices.size() / 3;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    GLuint vbo_vertex;
    glGenBuffers(1, &vbo_vertex);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_vertex);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GLfloat), vertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    GLuint vbo_normal;
    glGenBuffers(1, &vbo_normal);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(GLfloat), normals.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    GLuint vbo_uv;
    glGenBuffers(1, &vbo_uv);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_uv);
    glBufferData(GL_ARRAY_BUFFER, uvs.size() * sizeof(GLfloat), uvs.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindVertexArray(0);
}

void Ground::render(glm::mat4 vp, glm::vec3 camPos, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP) {
    glUseProgram(programID);
    
    // Shadow Map
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, shadowTex);
    glUniform1i(glGetUniformLocation(programID, "shadowMap"), 1);
    glUniformMatrix4fv(glGetUniformLocation(programID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);

    // Diffuse Texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(textureSamplerID, 0);

    // Snap plane to camera grid
    float gridSize = 2000.0f;
    float x = floor(camPos.x / gridSize) * gridSize;
    float z = floor(camPos.z / gridSize) * gridSize;
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0, z));
    
    // we render more tiles to match forest/cabin render distance
    int renderDist = 5; // was 7, but this dropped FPS way too much
    for(int i = -renderDist; i <= renderDist; i++) {
        for(int j = -renderDist; j <= renderDist; j++) {
            glm::mat4 tileModel = glm::translate(model, glm::vec3(i * gridSize, 0, j * gridSize));
            glm::mat4 mvp = vp * tileModel;
            
            glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
            glUniformMatrix4fv(vpMatrixID, 1, GL_FALSE, &vp[0][0]);
            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &tileModel[0][0]);
            
            static glm::vec3 lightPosition(500.0f, 400.0f, 500.0f);
            static glm::vec3 lightIntensity(0.3f, 0.3f, 0.35f);

            glUniform3fv(lightPositionID, 1, &lightPosition[0]);
            glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);
            glUniform3fv(ambientIntensityID, 1, &ambientLight[0]);
            glUniform3fv(cameraPositionID, 1, &camPos[0]);
            glUniform3fv(cameraPositionID, 1, &camPos[0]);
            static glm::vec3 fogColor(0.8f, 0.8f, 0.9f); // White/Blueish fog
            glUniform3fv(fogColorID, 1, &fogColor[0]);
            static float fogDensity = 0.0005f;
            glUniform1f(fogDensityID, fogDensity);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, textureID);
            glUniform1i(textureSamplerID, 0);

            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        }
    }
    glBindVertexArray(0);
}

void Ground::renderDepth(glm::mat4 depthMVP, glm::vec3 camPos) {
    static GLuint groundShadowProgramID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/ground.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.frag");
    glUseProgram(groundShadowProgramID);
    
    glUniformMatrix4fv(glGetUniformLocation(groundShadowProgramID, "ViewProjection"), 1, GL_FALSE, &depthMVP[0][0]);
    
    glUniformMatrix4fv(glGetUniformLocation(groundShadowProgramID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    
    glBindVertexArray(vao);
    
    float gridSize = 2000.0f; // Match Ground::render gridSize
    // Use camPos (was eye_center)
    float x = floor(camPos.x / gridSize) * gridSize;
    float z = floor(camPos.z / gridSize) * gridSize;
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0, z));
    
    for(int i = -1; i <= 1; i++) {
        for(int j = -1; j <= 1; j++) {
            glm::mat4 tileModel = glm::translate(model, glm::vec3(i * gridSize, 0, j * gridSize));
            glUniformMatrix4fv(glGetUniformLocation(groundShadowProgramID, "ModelMatrix"), 1, GL_FALSE, &tileModel[0][0]);
            glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        }
    }
    glBindVertexArray(0);
}

void Ground::cleanup() {
    glDeleteProgram(programID);
    glDeleteVertexArrays(1, &vao);
    glDeleteTextures(1, &textureID);
}
