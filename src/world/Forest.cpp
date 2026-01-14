// THE TREE USED WAS FROM THE KENNEY HOLIDAY PACK, DETAILS IN THE ACCREDITATIONS DOCUMENT


#include "Forest.h"
#include <render/shader.h>
#include <render/TextureLoader.h>
#include <utils/TerrainUtils.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

void Forest::initialize() {
    // Use instanced shader
    programID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/static_instanced.vert", 
                                    "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/ground.frag");
    
    vpMatrixID = glGetUniformLocation(programID, "ViewProjection");
    depthMVPID = glGetUniformLocation(programID, "depthMVP");
    lightPositionID = glGetUniformLocation(programID, "lightPosition");
    lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
    ambientIntensityID = glGetUniformLocation(programID, "ambientIntensity");
    cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
    fogColorID = glGetUniformLocation(programID, "fogColor");
    fogDensityID = glGetUniformLocation(programID, "fogDensity");

    // load Kenney-pack Tree
    if(GLTFHelper::loadModel(model, "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/kenney_holiday-kit/Models/GLB format/tree-snow-a.glb")) {
            primitives = GLTFHelper::bindModel(model);
    }
    
    // create instance VBO
    glGenBuffers(1, &instanceVBO);
}

float Forest::hash(float n) { 
    return TerrainUtils::hash(n); 
}

float Forest::getGroundHeight(float x, float z) {
    return TerrainUtils::getGroundHeight(x, z);
}

void Forest::render(glm::mat4 vp, glm::vec3 camPos, GLuint textureID, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP) {
    if (primitives.empty()) return;

    // rebuild instance matrices if camera moved significantly
    float moveThreshold = 250.0f;
    if (glm::distance(camPos, lastCamPos) > moveThreshold || instanceMatrices.empty()) {
        lastCamPos = camPos;
        instanceMatrices.clear();
        
        float gridSize = 500.0f; int renderDist = 5;
        float px = floor(camPos.x / gridSize); float pz = floor(camPos.z / gridSize);
        auto getTileSeed = [&](float gx, float gz) { return gx * 12.9898f + gz * 78.233f; };
        auto isVillage = [&](float gx, float gz) { float s = gx * 12.9898f + gz * 78.233f; return (hash(s * 1.5f) > 0.80f); };

        for (int x = -renderDist; x <= renderDist; x++) {
            for (int z = -renderDist; z <= renderDist; z++) {
                float gx = px + x; float gz = pz + z;
                float seed = getTileSeed(gx, gz);
                if (hash(seed * 1.5f) > 0.80f) continue;

                int cells = 10;
                float cellSize = gridSize / cells;
                
                for(int cx=0; cx<cells; cx++) {
                    for(int cz=0; cz<cells; cz++) {
                        float r = hash(seed + cx * 3.1f + cz * 7.4f);
                        if(r > 0.8f) {
                                float ox = (cx + hash(r+1)*0.8f) * cellSize;
                                float oz = (cz + hash(r+2)*0.8f) * cellSize;
                                float tx = gx * gridSize + ox;
                                float tz = gz * gridSize + oz;
                                
                                bool clip = false;
                                for(int nx=-1; nx<=1 && !clip; nx++) {
                                    for(int nz=-1; nz<=1 && !clip; nz++) {
                                        if(isVillage(gx+nx, gz+nz)) {
                                            float vcx = (gx+nx) * gridSize + gridSize*0.5f;
                                            float vcz = (gz+nz) * gridSize + gridSize*0.5f;
                                            if(glm::distance(glm::vec2(tx, tz), glm::vec2(vcx, vcz)) < 380.0f) clip = true;
                                        }
                                    }
                                }
                                if(clip) continue;

                                float ty = getGroundHeight(tx, tz);
                                glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(tx, ty, tz));
                                m = glm::scale(m, glm::vec3(50.0f));
                                instanceMatrices.push_back(m);
                        }
                    }
                }
            }
        }
        
        // upload to GPU
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferData(GL_ARRAY_BUFFER, instanceMatrices.size() * sizeof(glm::mat4), 
                    instanceMatrices.data(), GL_DYNAMIC_DRAW);
    }

    if (instanceMatrices.empty()) return;

    glUseProgram(programID);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(glGetUniformLocation(programID, "textureSampler"), 0);

    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, shadowTex);
    glUniform1i(glGetUniformLocation(programID, "shadowMap"), 1);
    
    glUniformMatrix4fv(vpMatrixID, 1, GL_FALSE, &vp[0][0]);
    glUniformMatrix4fv(depthMVPID, 1, GL_FALSE, &depthMVP[0][0]);
    glUniform3fv(cameraPositionID, 1, &camPos[0]);
    static glm::vec3 fogColor(0.8f, 0.8f, 0.9f); glUniform3fv(fogColorID, 1, &fogColor[0]);
    glUniform1f(fogDensityID, 0.0005f);
    glUniform3fv(ambientIntensityID, 1, &ambientLight[0]);
    
    static glm::vec3 lightPos(500.0f, 400.0f, 500.0f); 
    static glm::vec3 lightInt(0.3f, 0.3f, 0.35f);
    glUniform3fv(lightPositionID, 1, &lightPos[0]); 
    glUniform3fv(lightIntensityID, 1, &lightInt[0]);

    // single instanced draw call for all trees
    GLTFHelper::drawModelInstanced(primitives, model, instanceVBO, (int)instanceMatrices.size());
}

void Forest::renderDepth(glm::mat4 depthMVP, glm::vec3 camPos) {
    static GLuint shadowProgramID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.frag");
    glUseProgram(shadowProgramID);
    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    GLuint modelMatrixID = glGetUniformLocation(shadowProgramID, "ModelMatrix");
    
    float gridSize = 500.0f; int renderDist = 3; 
    float px = floor(camPos.x / gridSize); float pz = floor(camPos.z / gridSize);
    auto getTileSeed = [&](float gx, float gz) { return gx * 12.9898f + gz * 78.233f; };
    auto isVillage = [&](float gx, float gz) { float s = gx * 12.9898f + gz * 78.233f; return (hash(s * 1.5f) > 0.80f); };

    for (int x = -renderDist; x <= renderDist; x++) {
        for (int z = -renderDist; z <= renderDist; z++) {
            float gx = px + x; float gz = pz + z;
            float seed = getTileSeed(gx, gz);
            if (hash(seed * 1.5f) > 0.80f) continue; 
            int cells = 10; float cellSize = gridSize / cells;
            for(int cx=0; cx<cells; cx++) {
                for(int cz=0; cz<cells; cz++) {
                    float r = hash(seed + cx * 3.1f + cz * 7.4f);
                    if(r > 0.8f) { 
                            float ox = (cx + hash(r+1)*0.8f) * cellSize;
                            float oz = (cz + hash(r+2)*0.8f) * cellSize;
                            float tx = gx * gridSize + ox;
                            float tz = gz * gridSize + oz;
                            bool clip = false;
                            for(int nx=-1; nx<=1; nx++) {
                                for(int nz=-1; nz<=1; nz++) {
                                    if(isVillage(gx+nx, gz+nz)) {
                                        float vcx = (gx+nx) * gridSize + gridSize*0.5f;
                                        float vcz = (gz+nz) * gridSize + gridSize*0.5f;
                                        float d = glm::distance(glm::vec2(tx, tz), glm::vec2(vcx, vcz));
                                        if(d < 380.0f) { clip = true; break; }
                                    }
                                }
                                if(clip) break;
                            }
                            if(clip) continue;
                            float ty = getGroundHeight(tx, tz);
                            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(tx, ty, tz));
                            m = glm::scale(m, glm::vec3(50.0f));
                            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &m[0][0]);
                            GLTFHelper::drawModel(primitives, model);
                    }
                }
            }
        }
    }
}

void Forest::cleanup() {
    glDeleteProgram(programID);
}
