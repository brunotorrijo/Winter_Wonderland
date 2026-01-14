#pragma once
#include <glm/glm.hpp>

namespace TerrainUtils {
    float getGroundHeight(float x, float z);
    float hash(float n);
    bool checkCollision(glm::vec3 pos);
}
