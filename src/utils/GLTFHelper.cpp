#include "GLTFHelper.h"
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

#ifndef BUFFER_OFFSET
#define BUFFER_OFFSET(i) ((char *)NULL + (i))
#endif

std::vector<GLTFHelper::PrimitiveObject> GLTFHelper::bindModel(tinygltf::Model &model) {
    std::vector<PrimitiveObject> primitiveObjects;

    // create VBOs for all buffer views
    std::map<int, GLuint> vbos;
    for (size_t i = 0; i < model.bufferViews.size(); ++i) {
        const tinygltf::BufferView &bufferView = model.bufferViews[i];
        if (bufferView.target == 0) continue; // Skip unsupported targets

        const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(bufferView.target, vbo);
        glBufferData(bufferView.target, bufferView.byteLength,
                        &buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);
        vbos[i] = vbo;
    }

    // iterate meshes and primitives to create VAOs
    for(const auto& mesh : model.meshes) {
        for (const auto& primitive : mesh.primitives) {
                GLuint vao;
                glGenVertexArrays(1, &vao);
                glBindVertexArray(vao);

                tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

                for (auto &attrib : primitive.attributes) {
                    tinygltf::Accessor accessor = model.accessors[attrib.second];
                    int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
                    glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

                    int size = 1;
                    if (accessor.type != TINYGLTF_TYPE_SCALAR) size = accessor.type;

                    int vaa = -1;
                    if (attrib.first == "POSITION") vaa = 0;
                    if (attrib.first == "NORMAL") vaa = 1;
                    if (attrib.first == "TEXCOORD_0") vaa = 2;
                    
                    if (vaa > -1) {
                        glEnableVertexAttribArray(vaa);
                        glVertexAttribPointer(vaa, size, accessor.componentType,
                                            accessor.normalized ? GL_TRUE : GL_FALSE,
                                            byteStride, BUFFER_OFFSET(accessor.byteOffset));
                    }
                }
                
    
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos[indexAccessor.bufferView]);

                PrimitiveObject primObj;
                primObj.vao = vao;
                primObj.vbos = vbos; 
                primitiveObjects.push_back(primObj);
                
                glBindVertexArray(0);
        }
    }
    return primitiveObjects;
}

void GLTFHelper::drawModel(const std::vector<PrimitiveObject>& primitives, tinygltf::Model& model) {
    int primIndex = 0;
    for(const auto& mesh : model.meshes) {
        for(const auto& primitive : mesh.primitives) {
            if (primIndex >= primitives.size()) break;

            glBindVertexArray(primitives[primIndex].vao);
            
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
            glDrawElements(primitive.mode, indexAccessor.count,
                            indexAccessor.componentType,
                            BUFFER_OFFSET(indexAccessor.byteOffset));
            
            glBindVertexArray(0);
            primIndex++;
        }
    }
}

void GLTFHelper::drawModelInstanced(const std::vector<PrimitiveObject>& primitives, tinygltf::Model& model, 
                                GLuint instanceVBO, int instanceCount) {
    int primIndex = 0;
    for(const auto& mesh : model.meshes) {
        for(const auto& primitive : mesh.primitives) {
            if (primIndex >= primitives.size()) break;

            glBindVertexArray(primitives[primIndex].vao);
            
            // bind instance buffer and setup per-instance model matrix attribute (mat4 = 4 vec4s)
            glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
            for (int i = 0; i < 4; i++) {
                GLuint loc = 3 + i; // locations 3, 4, 5, 6
                glEnableVertexAttribArray(loc);
                glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), 
                                        (void*)(i * sizeof(glm::vec4)));
                glVertexAttribDivisor(loc, 1); // One per instance
            }
            
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
            glDrawElementsInstanced(primitive.mode, indexAccessor.count,
                                    indexAccessor.componentType,
                                    BUFFER_OFFSET(indexAccessor.byteOffset),
                                    instanceCount);
            
            glBindVertexArray(0);
            primIndex++;
        }
    }
}

bool GLTFHelper::loadModel(tinygltf::Model &model, const std::string &filename) {
    tinygltf::TinyGLTF loader;
    std::string err, warn;
    bool res = loader.LoadBinaryFromFile(&model, &err, &warn, filename); // kenney assets are .glb (binary)
    if (!warn.empty()) std::cout << "WARN: " << warn << std::endl;
    if (!err.empty()) std::cout << "ERR: " << err << std::endl;
    if (!res) std::cout << "Failed to load glTF: " << filename << std::endl;
    return res;
}
