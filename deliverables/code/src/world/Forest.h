#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>
#include <tiny_gltf.h>
#include "utils/GLTFHelper.h"

struct Forest {
    GLuint programID;
    GLuint vpMatrixID, depthMVPID;
    GLuint lightPositionID, lightIntensityID, ambientIntensityID;
    GLuint cameraPositionID, fogColorID, fogDensityID;
    
    tinygltf::Model model;
    std::vector<GLTFHelper::PrimitiveObject> primitives;
    
    // GPU Instancing applied
    GLuint instanceVBO = 0;
    std::vector<glm::mat4> instanceMatrices;
    glm::vec3 lastCamPos = glm::vec3(0);

    void initialize();
    void render(glm::mat4 vp, glm::vec3 camPos, GLuint textureID, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP);
    void renderDepth(glm::mat4 depthMVP, glm::vec3 camPos);
    void cleanup();
    
private:
    float hash(float n);
    float getGroundHeight(float x, float z);
};
