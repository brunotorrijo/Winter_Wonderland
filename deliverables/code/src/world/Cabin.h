#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>
#include <tiny_gltf.h>
#include "utils/GLTFHelper.h"

struct Cabin {
    GLuint programID;
    GLuint mvpMatrixID, modelMatrixID; 
    GLuint lightPositionID, lightIntensityID, ambientIntensityID;
    GLuint cameraPositionID, fogColorID, fogDensityID;
    
    // Procedural Cabin VAOs
    GLuint vaoWalls, vaoRoof;
    int vcWalls, vcRoof;

    // Decor (Snowman)
    tinygltf::Model snowmanModel;
    std::vector<GLTFHelper::PrimitiveObject> snowmanPrimitives;

    void initialize();
    void render(glm::mat4 vp, glm::vec3 camPos, GLuint textureWallID, GLuint textureRoofID, GLuint colormapID, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP);
    void renderDepth(glm::mat4 depthMVP, glm::vec3 camPos);
    void cleanup();

private:
    void addQuad(std::vector<GLfloat>& v, std::vector<GLfloat>& n, std::vector<GLfloat>& u, 
                 glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4, glm::vec3 norm);
    float hash(float n);
    float getGroundHeight(float x, float z);
};
