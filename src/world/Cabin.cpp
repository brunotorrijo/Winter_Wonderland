// some of the code for the geometry of the cabin was AI generated for the sake of efficiency
// THE SNOWMAN USED WAS FROM THE KENNEY HOLIDAY PACK, DETAILS IN THE ACCREDITATIONS DOCUMENT
// THE CABIN WALLS AND ROOF TEXTURES ARE AI GENERATED FROM GOOGLE GEMINI, DETAILS IN THE ACCREDITATIONS DOCUMENT

#include "Cabin.h"
#include <render/shader.h>
#include <utils/TerrainUtils.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

void Cabin::addQuad(std::vector<GLfloat>& v, std::vector<GLfloat>& n, std::vector<GLfloat>& u, 
              glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4, glm::vec3 norm) {
    v.insert(v.end(), {p1.x,p1.y,p1.z, p2.x,p2.y,p2.z, p3.x,p3.y,p3.z, p1.x,p1.y,p1.z, p3.x,p3.y,p3.z, p4.x,p4.y,p4.z});
    for(int i=0; i<6; i++) n.insert(n.end(), {norm.x, norm.y, norm.z});
    u.insert(u.end(), {0,0, 1,0, 1,1, 0,0, 1,1, 0,1});
}

void Cabin::initialize() {
    programID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/static.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/ground.frag");

    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    modelMatrixID = glGetUniformLocation(programID, "ModelMatrix");
    lightPositionID = glGetUniformLocation(programID, "lightPosition");
    lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
    ambientIntensityID = glGetUniformLocation(programID, "ambientIntensity");
    cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
    fogColorID = glGetUniformLocation(programID, "fogColor");
    fogDensityID = glGetUniformLocation(programID, "fogDensity");

    // Generate Procedural Cabin Geometry
    // walls
    std::vector<GLfloat> vW, nW, uW;
    float w = 15.0f; float h = 15.0f; float d = 15.0f;
    glm::vec3 p0(-w,0,d), p1(w,0,d), p2(w,h,d), p3(-w,h,d); // Front
    glm::vec3 p4(w,0,-d), p5(-w,0,-d), p6(-w,h,-d), p7(w,h,-d); // Back
    addQuad(vW,nW,uW, p0,p1,p2,p3, glm::vec3(0,0,1)); // Front
    addQuad(vW,nW,uW, p4,p5,p6,p7, glm::vec3(0,0,-1)); // Back
    addQuad(vW,nW,uW, p5,p0,p3,p6, glm::vec3(-1,0,0)); // Left
    addQuad(vW,nW,uW, p1,p4,p7,p2, glm::vec3(1,0,0)); // Right
    addQuad(vW,nW,uW, p3,p2,p7,p6, glm::vec3(0,1,0)); // Top (Ceiling)

    glGenVertexArrays(1, &vaoWalls); glBindVertexArray(vaoWalls);
    GLuint vboW; glGenBuffers(1, &vboW); glBindBuffer(GL_ARRAY_BUFFER, vboW);
    glBufferData(GL_ARRAY_BUFFER, vW.size()*sizeof(float), vW.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    GLuint vbonW; glGenBuffers(1, &vbonW); glBindBuffer(GL_ARRAY_BUFFER, vbonW);
    glBufferData(GL_ARRAY_BUFFER, nW.size()*sizeof(float), nW.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    GLuint vbouW; glGenBuffers(1, &vbouW); glBindBuffer(GL_ARRAY_BUFFER, vbouW);
    glBufferData(GL_ARRAY_BUFFER, uW.size()*sizeof(float), uW.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);
    vcWalls = vW.size() / 3;

    // roof (prism)
    std::vector<GLfloat> vR, nR, uR;
    float rh = 12.0f; float rw = w + 2.0f; float rd = d + 2.0f;
    glm::vec3 r1(-rw, h, rd), r2(rw, h, rd), r3(0, h+rh, rd); // front tri
    glm::vec3 r4(rw, h, -rd), r5(-rw, h, -rd), r6(0, h+rh, -rd); // back tri
    
    vR.insert(vR.end(), {r1.x,r1.y,r1.z, r2.x,r2.y,r2.z, r3.x,r3.y,r3.z}); // front
    for(int i=0; i<3; i++) nR.insert(nR.end(), {0,0,1}); uR.insert(uR.end(), {0,0, 1,0, 0.5,1});
    vR.insert(vR.end(), {r4.x,r4.y,r4.z, r5.x,r5.y,r5.z, r6.x,r6.y,r6.z}); // back
    for(int i=0; i<3; i++) nR.insert(nR.end(), {0,0,-1}); uR.insert(uR.end(), {0,0, 1,0, 0.5,1});
    
    addQuad(vR,nR,uR, r5,r1,r3,r6, glm::normalize(glm::vec3(-1, 1, 0))); // left slope
    addQuad(vR,nR,uR, r2,r4,r6,r3, glm::normalize(glm::vec3(1, 1, 0))); // right slope

    glGenVertexArrays(1, &vaoRoof); glBindVertexArray(vaoRoof);
    GLuint vboR; glGenBuffers(1, &vboR); glBindBuffer(GL_ARRAY_BUFFER, vboR);
    glBufferData(GL_ARRAY_BUFFER, vR.size()*sizeof(float), vR.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
    GLuint vbonR; glGenBuffers(1, &vbonR); glBindBuffer(GL_ARRAY_BUFFER, vbonR);
    glBufferData(GL_ARRAY_BUFFER, nR.size()*sizeof(float), nR.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
    GLuint vbouR; glGenBuffers(1, &vbouR); glBindBuffer(GL_ARRAY_BUFFER, vbouR);
    glBufferData(GL_ARRAY_BUFFER, uR.size()*sizeof(float), uR.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);
    vcRoof = vR.size() / 3;
    
    glBindVertexArray(0);
    
    // load snowman (keep gltf)
    if(GLTFHelper::loadModel(snowmanModel, "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/kenney_holiday-kit/Models/GLB format/snowman.glb")) {
        snowmanPrimitives = GLTFHelper::bindModel(snowmanModel);
    }
}

float Cabin::hash(float n) { return TerrainUtils::hash(n); }
float Cabin::getGroundHeight(float x, float z) { return TerrainUtils::getGroundHeight(x, z); }

void Cabin::render(glm::mat4 vp, glm::vec3 camPos, GLuint textureWallID, GLuint textureRoofID, GLuint colormapID, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP) {
    glUseProgram(programID);
    // texture binding moved to draw loop
    glUniform1i(glGetUniformLocation(programID, "textureSampler"), 0);

    // Shadow Map
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, shadowTex);
    glUniform1i(glGetUniformLocation(programID, "shadowMap"), 1);
    glUniformMatrix4fv(glGetUniformLocation(programID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    
    glUniform3fv(cameraPositionID, 1, &camPos[0]);
    static glm::vec3 fogColor(0.8f, 0.8f, 0.9f); glUniform3fv(fogColorID, 1, &fogColor[0]);
    glUniform1f(fogDensityID, 0.0005f);
    glUniform3fv(ambientIntensityID, 1, &ambientLight[0]);
    
    // Directional light (direction vector, consistent with shadow camera)
    static glm::vec3 lightPos(500.0f, 400.0f, 500.0f); 
    static glm::vec3 lightInt(0.3f, 0.3f, 0.35f); // soft moonlight, before was way too bright
    glUniform3fv(lightPositionID, 1, &lightPos[0]); glUniform3fv(lightIntensityID, 1, &lightInt[0]);

    float gridSize = 500.0f; int renderDist = 5; float px = floor(camPos.x / gridSize); float pz = floor(camPos.z / gridSize); // Increased from 3 to 5
    auto getTileSeed = [&](float gx, float gz) { return gx * 12.9898f + gz * 78.233f; };

    // DRAW CABINS
    for (int x = -renderDist; x <= renderDist; x++) {
        for (int z = -renderDist; z <= renderDist; z++) {
            float gx = px + x; float gz = pz + z;
            float seed = getTileSeed(gx, gz);
            if (hash(seed * 1.5f) > 0.80f) { 
                int houseCount = 3 + (int)(hash(seed + 0.1f) * 3.0f); // sync with snowman loop
                for(int k=0; k<houseCount; k++) {
                    float r = hash(seed + k * 20.2f);
                    float angle = (float)k / houseCount * 6.28318f + hash(seed) * 3.0f;
                    float radius = 250.0f + hash(r)*100.0f; // increased radius (was 150+50) to prevent clipping with large cabins
                    float ox = cos(angle) * radius; float oz = sin(angle) * radius;
                    float tx = gx * gridSize + gridSize * 0.5f + ox; 
                    float tz = gz * gridSize + gridSize * 0.5f + oz;
                    float ty = getGroundHeight(tx, tz);
                    if (ty < 18.0f) continue; 

                    glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(tx, ty, tz));
                    float rot = hash(r + 2.0f) * 360.0f;
                    m = glm::rotate(m, glm::radians(rot), glm::vec3(0,1,0));
                    m = glm::scale(m, glm::vec3(5.0f));

                    glm::mat4 mvp = vp * m;
                    glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
                    glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &m[0][0]);
                    
                    // Draw Walls
                    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, textureWallID);
                    glBindVertexArray(vaoWalls);
                    glDrawArrays(GL_TRIANGLES, 0, vcWalls);

                    // Draw Roof
                    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, textureRoofID);
                    glBindVertexArray(vaoRoof);
                    glDrawArrays(GL_TRIANGLES, 0, vcRoof);
                }
            }
        }
    }
    glBindVertexArray(0);

    // DRAW SNOWMEN
    if (!snowmanPrimitives.empty()) {
        for (int x = -renderDist; x <= renderDist; x++) {
            for (int z = -renderDist; z <= renderDist; z++) {
                float gx = px + x; float gz = pz + z;
                float seed = getTileSeed(gx, gz);
                if (hash(seed * 1.5f) > 0.80f) { 
                    int houseCount = 3 + (int)(hash(seed + 0.1f) * 3.0f); // sync with cabin loop
                    for(int k=0; k<houseCount; k++) {
                        // re-calculate cabin pos to place snowman nearby
                        float r = hash(seed + k * 20.2f);
                        float angle = (float)k / houseCount * 6.28318f + hash(seed) * 3.0f;
                        float radius = 250.0f + hash(r)*100.0f; // sync with cabin loop
                        float ox = cos(angle) * radius; float oz = sin(angle) * radius;
                        float tx = gx * gridSize + gridSize * 0.5f + ox; 
                        float tz = gz * gridSize + gridSize * 0.5f + oz;
                        float ty = getGroundHeight(tx, tz);
                        if (ty < 18.0f) continue;

                        if (hash(r + 0.5f) > 0.7f) {
                            // place snowman 130 units away (radius ~75 for cabin + gap)
                            glm::mat4 sm = glm::translate(glm::mat4(1.0f), glm::vec3(tx + 130.0f, ty, tz + 40.0f));
                            sm = glm::scale(sm, glm::vec3(60.0f)); 
                            glm::mat4 smvp = vp * sm;
                            glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &smvp[0][0]);
                            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &sm[0][0]);
                            
                            // bind colormap for snowman
                            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, colormapID);
                            GLTFHelper::drawModel(snowmanPrimitives, snowmanModel);
                        }
                    }
                }
            }
        }
    }
}

void Cabin::renderDepth(glm::mat4 depthMVP, glm::vec3 camPos) {
    static GLuint shadowProgramID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.frag");
    glUseProgram(shadowProgramID);
    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    GLuint modelMatrixID = glGetUniformLocation(shadowProgramID, "ModelMatrix");

    float gridSize = 500.0f; int renderDist = 3; float px = floor(camPos.x / gridSize); float pz = floor(camPos.z / gridSize);
    auto getTileSeed = [&](float gx, float gz) { return gx * 12.9898f + gz * 78.233f; };

    // draw cabins
    for (int x = -renderDist; x <= renderDist; x++) {
        for (int z = -renderDist; z <= renderDist; z++) {
            float gx = px + x; float gz = pz + z;
            float seed = getTileSeed(gx, gz);
            if (hash(seed * 1.5f) > 0.80f) { 
                int houseCount = 3 + (int)(hash(seed + 0.1f) * 3.0f); 
                for(int k=0; k<houseCount; k++) {
                    float r = hash(seed + k * 20.2f);
                    float angle = (float)k / houseCount * 6.28318f + hash(seed) * 3.0f;
                    float radius = 250.0f + hash(r)*100.0f; 
                    float ox = cos(angle) * radius; float oz = sin(angle) * radius;
                    float tx = gx * gridSize + gridSize * 0.5f + ox; 
                    float tz = gz * gridSize + gridSize * 0.5f + oz;
                    float ty = getGroundHeight(tx, tz);
                    if (ty < 18.0f) continue; 

                    glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(tx, ty, tz));
                    float rot = hash(r + 2.0f) * 360.0f;
                    m = glm::rotate(m, glm::radians(rot), glm::vec3(0,1,0));
                    m = glm::scale(m, glm::vec3(5.0f));

                    glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &m[0][0]);
                    
                    glBindVertexArray(vaoWalls); glDrawArrays(GL_TRIANGLES, 0, vcWalls);
                    glBindVertexArray(vaoRoof); glDrawArrays(GL_TRIANGLES, 0, vcRoof);
                }
            }
        }
    }
    glBindVertexArray(0);

    // draw snowmen
    if (!snowmanPrimitives.empty()) {
        for (int x = -renderDist; x <= renderDist; x++) {
            for (int z = -renderDist; z <= renderDist; z++) {
                float gx = px + x; float gz = pz + z;
                float seed = getTileSeed(gx, gz);
                if (hash(seed * 1.5f) > 0.80f) { 
                    int houseCount = 3 + (int)(hash(seed + 0.1f) * 3.0f); 
                    for(int k=0; k<houseCount; k++) {
                        // re-calculate cabin pos to place snowman nearby
                        float r = hash(seed + k * 20.2f);
                        float angle = (float)k / houseCount * 6.28318f + hash(seed) * 3.0f;
                        float radius = 250.0f + hash(r)*100.0f;
                        float ox = cos(angle) * radius; float oz = sin(angle) * radius;
                        float tx = gx * gridSize + gridSize * 0.5f + ox; 
                        float tz = gz * gridSize + gridSize * 0.5f + oz;
                        float ty = getGroundHeight(tx, tz);
                        if (ty < 18.0f) continue;

                        if (hash(r + 0.5f) > 0.7f) {
                            glm::mat4 sm = glm::translate(glm::mat4(1.0f), glm::vec3(tx + 130.0f, ty, tz + 40.0f));
                            sm = glm::scale(sm, glm::vec3(60.0f)); 
                            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &sm[0][0]);
                            GLTFHelper::drawModel(snowmanPrimitives, snowmanModel);
                        }
                    }
                }
            }
        }
    }
}

void Cabin::cleanup() { glDeleteProgram(programID); }
