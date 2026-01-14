#include "TerrainUtils.h"
#include <glm/glm.hpp>
#include <cmath>

namespace TerrainUtils {

    float hash(float n) { 
        return glm::fract(sin(n) * 43758.5453123f);
    }

    // Internal noise functions
    static float hashVec2(glm::vec2 n) { 
        return glm::fract(sin(glm::dot(n, glm::vec2(12.9898f, 4.1414f))) * 43758.5453f);
    }

    static float noise(glm::vec2 p) {
        glm::vec2 ip = glm::floor(p);
        glm::vec2 u = glm::fract(p);
        u = u*u*(3.0f-2.0f*u);
        
        float res = glm::mix(
            glm::mix(hashVec2(ip), hashVec2(ip+glm::vec2(1.0f,0.0f)), u.x),
            glm::mix(hashVec2(ip+glm::vec2(0.0f,1.0f)), hashVec2(ip+glm::vec2(1.0f,1.0f)), u.x),
            u.y);
        return res;
    }

    float getGroundHeight(float x, float z) {
        float scale = 0.005f;
        float heightScale = 60.0f;
        
        glm::vec2 p(x, z);
        float h = noise(p * scale) * heightScale;
        
        h += noise(p * scale * 2.0f) * heightScale * 0.5f;
        
        return h;
    }

    bool checkCollision(glm::vec3 pos) {
        float gridSize = 500.0f; 
        float px = floor(pos.x / gridSize); 
        float pz = floor(pos.z / gridSize);
        
        for (int x = -1; x <= 1; x++) {
            for (int z = -1; z <= 1; z++) {
                float gx = px + x; 
                float gz = pz + z;
                float seed = gx * 12.9898f + gz * 78.233f;

                // check cabin collission
                if (hash(seed * 1.5f) > 0.80f) { 
                    int houseCount = 3 + (int)(hash(seed + 0.1f) * 3.0f); 
                    for(int k=0; k<houseCount; k++) {
                        float r = hash(seed + k * 20.2f);
                        float angle = (float)k / houseCount * 6.28318f + hash(seed) * 3.0f;
                        float radius = 250.0f + hash(r)*100.0f; 
                        float ox = cos(angle) * radius; 
                        float oz = sin(angle) * radius;
                        float tx = gx * gridSize + gridSize * 0.5f + ox; 
                        float tz = gz * gridSize + gridSize * 0.5f + oz;
                        float ty = getGroundHeight(tx, tz);

                        // height check
                        if (pos.y > ty + 160.0f) continue; // flying over it

                        // collision circle for cabin
                        float dist = glm::distance(glm::vec2(pos.x, pos.z), glm::vec2(tx, tz));
                        if (dist < 80.0f) { // impact radius for cabin
                                return true;
                        }
                    }
                } else {
                    // check tree collission
                    int cells = 10;
                    float cellSize = gridSize / cells;
                    
                    for(int cx=0; cx<cells; cx++) {
                        for(int cz=0; cz<cells; cz++) {
                            float r = hash(seed + cx * 3.1f + cz * 7.4f);
                            if(r > 0.8f) { // 20% density
                                    float ox = (cx + hash(r+1)*0.8f) * cellSize;
                                    float oz = (cz + hash(r+2)*0.8f) * cellSize;
                                    float tx = gx * gridSize + ox;
                                    float tz = gz * gridSize + oz;
                                    float ty = getGroundHeight(tx, tz);
                                    
                                    // height check
                                    if (pos.y > ty + 80.0f) continue; // flying over it

                                    // collision circle for tree
                                    float dist = glm::distance(glm::vec2(pos.x, pos.z), glm::vec2(tx, tz));
                                    if (dist < 20.0f) { // impact radius for tree
                                        return true; 
                                    }
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

}
