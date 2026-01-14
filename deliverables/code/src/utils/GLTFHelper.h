#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <tiny_gltf.h>
#include <vector>
#include <map>
#include <string>

// Shared Helper for GLTF Rendering
struct GLTFHelper {
    struct PrimitiveObject {
        GLuint vao;
        std::map<int, GLuint> vbos;
    };

    static std::vector<PrimitiveObject> bindModel(tinygltf::Model &model);
    static void drawModel(const std::vector<PrimitiveObject>& primitives, tinygltf::Model& model);
    static void drawModelInstanced(const std::vector<PrimitiveObject>& primitives, tinygltf::Model& model, 
                                   GLuint instanceVBO, int instanceCount);
    static bool loadModel(tinygltf::Model &model, const std::string &filename);
};
