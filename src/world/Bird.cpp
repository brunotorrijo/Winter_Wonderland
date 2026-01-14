// DISCLAIMER: I had some trouble transferring the bot skinning logic from lab 4 to this file, 
// so I debugged with AI and some of the code in Bird.cpp and Bird.h was AI generated or written with help from AI

#include "Bird.h"
#include <render/shader.h>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#ifndef BUFFER_OFFSET
#define BUFFER_OFFSET(i) ((char *)NULL + (i))
#endif

void Bird::initialize() {
    if (!loadModel(model, "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/model/bird.glb")) {
        // fallback relative path
        if (!loadModel(model, "src/model/bird.glb")) {
            return;
        }
    }

    // Prepare buffers for rendering, joint matrices and animation data
    primitiveObjects = bindModel(model);

    skinObjects = prepareSkinning(model);

    animationObjects = prepareAnimation(model);

    // create and compile  GLSL program from the shaders
    programID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/bot.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/bot.frag");
    
    if (programID == 0)
    {
        std::cerr << "Failed to load shaders." << std::endl;
        return;
    }

    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    modelMatrixID = glGetUniformLocation(programID, "ModelMatrix");
    jointMatricesID = glGetUniformLocation(programID, "jointMatrices");
    lightPositionID = glGetUniformLocation(programID, "lightPosition");
    lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
    ambientIntensityID = glGetUniformLocation(programID, "ambientIntensity");
    cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
    fogColorID = glGetUniformLocation(programID, "fogColor");
    fogDensityID = glGetUniformLocation(programID, "fogDensity");
}

bool Bird::loadModel(tinygltf::Model &model, const char *filename) {
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;

    bool res = loader.LoadBinaryFromFile(&model, &err, &warn, filename);
    if (!warn.empty()) {
        std::cout << "WARN: " << warn << std::endl;
    }

    if (!err.empty()) {
        std::cout << "ERR: " << err << std::endl;
    }

    if (!res)
        std::cout << "Failed to load glTF: " << filename << std::endl;
    else
        std::cout << "Loaded glTF: " << filename << std::endl;

    return res;
}

// BINDING LOGIC
void Bird::bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
    std::map<int, GLuint> vbos;
    for (size_t i = 0; i < model.bufferViews.size(); ++i) {
        const tinygltf::BufferView &bufferView = model.bufferViews[i];

        int target = bufferView.target;
        
        if (bufferView.target == 0) { 
            continue; // skip skinning weights bufferView if target is 0
        }

        const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(target, vbo);
        glBufferData(target, bufferView.byteLength,
                    &buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);
        
        vbos[i] = vbo;
    }

    for (size_t i = 0; i < mesh.primitives.size(); ++i) {
        tinygltf::Primitive primitive = mesh.primitives[i];
        tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

        GLuint vao;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        for (auto &attrib : primitive.attributes) {
            tinygltf::Accessor accessor = model.accessors[attrib.second];
            int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
            glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

            int size = 1;
            if (accessor.type != TINYGLTF_TYPE_SCALAR) {
                size = accessor.type;
            }

            int vaa = -1;
            if (attrib.first.compare("POSITION") == 0) vaa = 0;
            if (attrib.first.compare("NORMAL") == 0) vaa = 1;
            if (attrib.first.compare("TEXCOORD_0") == 0) vaa = 2;
            if (attrib.first.compare("JOINTS_0") == 0) vaa = 3;
            if (attrib.first.compare("WEIGHTS_0") == 0) vaa = 4;
            if (vaa > -1) {
                glEnableVertexAttribArray(vaa);
                glVertexAttribPointer(vaa, size, accessor.componentType,
                                    accessor.normalized ? GL_TRUE : GL_FALSE,
                                    byteStride, BUFFER_OFFSET(accessor.byteOffset));
            }
        }

        PrimitiveObject primitiveObject;
        primitiveObject.vao = vao;
        primitiveObject.vbos = vbos;
        primitiveObjects.push_back(primitiveObject);

        glBindVertexArray(0);
    }
}

void Bird::bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
    if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
        bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
    }
    for (size_t i = 0; i < node.children.size(); i++) {
        bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }
}

std::vector<Bird::PrimitiveObject> Bird::bindModel(tinygltf::Model &model) {
    std::vector<PrimitiveObject> primitiveObjects;
    const tinygltf::Scene &scene = model.scenes[model.defaultScene];
    for (size_t i = 0; i < scene.nodes.size(); ++i) {
        bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
    }
    return primitiveObjects;
}

// DRAWING LOGIC
void Bird::drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
    for (size_t i = 0; i < mesh.primitives.size(); ++i) {

        // NOTE: This assumes primitiveObjects order matches mesh hierarchy traversal.
        // It relies on primitiveObjects being global and the method being called in exact sequence.
        // For robustness, we should track index, but i use same logic used in bot.vert

        GLuint vao = primitiveObjects[i].vao;
        std::map<int, GLuint> vbos = primitiveObjects[i].vbos;

        glBindVertexArray(vao);

        tinygltf::Primitive primitive = mesh.primitives[i];
        tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));

        glDrawElements(primitive.mode, indexAccessor.count,
                    indexAccessor.componentType,
                    BUFFER_OFFSET(indexAccessor.byteOffset));

        glBindVertexArray(0);
    }
}

void Bird::drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
    if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
        drawMesh(primitiveObjects, model, model.meshes[node.mesh]);
    }
    for (size_t i = 0; i < node.children.size(); i++) {
        drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }
}

void Bird::drawModel(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model) {
    const tinygltf::Scene &scene = model.scenes[model.defaultScene];
    for (size_t i = 0; i < scene.nodes.size(); ++i) {
        drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
    }
}

// ANIMATION AND SKINNING
glm::mat4 Bird::getNodeTransform(const tinygltf::Node& node) {
    glm::mat4 transform(1.0f); 
    if (node.matrix.size() == 16) {
        transform = glm::make_mat4(node.matrix.data());
    } else {
        if (node.translation.size() == 3) {
            transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
        }
        if (node.rotation.size() == 4) {
            glm::quat q(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
            transform *= glm::mat4_cast(q);
        }
        if (node.scale.size() == 3) {
            transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
        }
    }
    return transform;
}

void Bird::computeLocalNodeTransform(const tinygltf::Model& model, int nodeIndex, std::vector<glm::mat4> &localTransforms) {
    const tinygltf::Node& node = model.nodes[nodeIndex];
    localTransforms[nodeIndex] = getNodeTransform(node);
    for (int childIndex : node.children) {
        computeLocalNodeTransform(model, childIndex, localTransforms);
    }
}

void Bird::computeGlobalNodeTransform(const tinygltf::Model& model, const std::vector<glm::mat4> &localTransforms, int nodeIndex, const glm::mat4& parentTransform, std::vector<glm::mat4> &globalTransforms) {
    glm::mat4 currentGlobalTransform = parentTransform * localTransforms[nodeIndex];
    globalTransforms[nodeIndex] = currentGlobalTransform;
    const tinygltf::Node& node = model.nodes[nodeIndex];
    for (int childIndex : node.children) {
        computeGlobalNodeTransform(model, localTransforms, childIndex, currentGlobalTransform, globalTransforms);
    }
}

std::vector<Bird::SkinObject> Bird::prepareSkinning(const tinygltf::Model &model) {
    std::vector<SkinObject> skinObjects;
    for (size_t i = 0; i < model.skins.size(); i++) {
        SkinObject skinObject;
        const tinygltf::Skin &skin = model.skins[i];
        const tinygltf::Accessor &accessor = model.accessors[skin.inverseBindMatrices];
        const tinygltf::BufferView &bufferView = model.bufferViews[accessor.bufferView];
        const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
        const float *ptr = reinterpret_cast<const float *>(buffer.data.data() + accessor.byteOffset + bufferView.byteOffset);
        
        skinObject.inverseBindMatrices.resize(accessor.count);
        for (size_t j = 0; j < accessor.count; j++) {
            float m[16];
            memcpy(m, ptr + j * 16, 16 * sizeof(float));
            skinObject.inverseBindMatrices[j] = glm::make_mat4(m);
        }

        skinObject.globalJointTransforms.resize(skin.joints.size());
        skinObject.jointMatrices.resize(skin.joints.size());
        for (size_t j = 0; j < skin.joints.size(); j++) {
            skinObject.globalJointTransforms[j] = glm::mat4(1.0f);
            skinObject.jointMatrices[j] = glm::mat4(1.0f);
        }
        skinObjects.push_back(skinObject);
    }
    return skinObjects;
}

int Bird::findKeyframeIndex(const std::vector<float>& times, float animationTime) {
    int left = 0;
    int right = (int)times.size() - 1;
    while (left <= right) {
        int mid = (left + right) / 2;
        if (mid + 1 < times.size() && times[mid] <= animationTime && animationTime < times[mid + 1]) {
            return mid;
        } else if (times[mid] > animationTime) {
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }
    return (int)times.size() - 2;
}

std::vector<Bird::AnimationObject> Bird::prepareAnimation(const tinygltf::Model &model) {
    std::vector<AnimationObject> animationObjects;
    for (const auto &anim : model.animations) {
        AnimationObject animationObject;
        for (const auto &sampler : anim.samplers) {
            SamplerObject samplerObject;
            const tinygltf::Accessor &inputAccessor = model.accessors[sampler.input];
            const tinygltf::BufferView &inputBufferView = model.bufferViews[inputAccessor.bufferView];
            const tinygltf::Buffer &inputBuffer = model.buffers[inputBufferView.buffer];
            
            samplerObject.input.resize(inputAccessor.count);
            const unsigned char *inputPtr = &inputBuffer.data[inputBufferView.byteOffset + inputAccessor.byteOffset];
            int stride = inputAccessor.ByteStride(inputBufferView);
            for (size_t i = 0; i < inputAccessor.count; ++i) {
                samplerObject.input[i] = *reinterpret_cast<const float*>(inputPtr + i * stride);
            }
            
            const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
            const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
            const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];
            const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];
            
            samplerObject.output.resize(outputAccessor.count);
            for (size_t i = 0; i < outputAccessor.count; ++i) {
                if (outputAccessor.type == TINYGLTF_TYPE_VEC3) {
                     memcpy(&samplerObject.output[i], outputPtr + i * 3 * sizeof(float), 3 * sizeof(float));
                     samplerObject.output[i].w = 0.0f; // Padding if vec3
                } else if (outputAccessor.type == TINYGLTF_TYPE_VEC4) {
                     memcpy(&samplerObject.output[i], outputPtr + i * 4 * sizeof(float), 4 * sizeof(float));
                }
            }
            animationObject.samplers.push_back(samplerObject);			
        }
        animationObjects.push_back(animationObject);
    }
    return animationObjects;
}

void Bird::updateAnimation(const tinygltf::Model &model, const tinygltf::Animation &anim, const AnimationObject &animationObject, float time, std::vector<glm::vec3> &translations, std::vector<glm::quat> &rotations, std::vector<glm::vec3> &scales) {
    for (const auto &channel : anim.channels) {
        int targetNodeIndex = channel.target_node;
        const std::vector<float> &times = animationObject.samplers[channel.sampler].input;
        const std::vector<glm::vec4> &outputs = animationObject.samplers[channel.sampler].output;
        float animationTime = fmod(time, times.back());
        int keyframeIndex = findKeyframeIndex(times, animationTime);
        int nextKeyframeIndex = (keyframeIndex + 1) >= times.size() ? 0 : keyframeIndex + 1;
        float t0 = times[keyframeIndex];
        float t1 = times[nextKeyframeIndex];
        float t = (t1 - t0 > 0.0001f) ? (animationTime - t0) / (t1 - t0) : 0.0f;
        const glm::vec4 &val0 = outputs[keyframeIndex];
        const glm::vec4 &val1 = outputs[nextKeyframeIndex];

        if (channel.target_path == "translation") {
            translations[targetNodeIndex] = glm::mix(glm::vec3(val0), glm::vec3(val1), t);
        } else if (channel.target_path == "rotation") {
            glm::quat q0(val0.w, val0.x, val0.y, val0.z);
            glm::quat q1(val1.w, val1.x, val1.y, val1.z);
            rotations[targetNodeIndex] = glm::normalize(glm::slerp(q0, q1, t));
        } else if (channel.target_path == "scale") {
            scales[targetNodeIndex] = glm::mix(glm::vec3(val0), glm::vec3(val1), t);
        }
    }
}

void Bird::updateSkinning(const std::vector<glm::mat4> &nodeTransforms) {
    for (size_t i = 0; i < skinObjects.size(); i++) {
        const tinygltf::Skin &skin = model.skins[i];
        for (size_t j = 0; j < skin.joints.size(); j++) {
            int nodeIndex = skin.joints[j];
            skinObjects[i].jointMatrices[j] = nodeTransforms[nodeIndex] * skinObjects[i].inverseBindMatrices[j];
        }
    }
}

void Bird::update(float time) {
    if (model.animations.size() > 0) {
        const tinygltf::Animation &animation = model.animations[0];
        const AnimationObject &animationObject = animationObjects[0];
        const tinygltf::Skin &skin = model.skins[0];

        std::vector<glm::vec3> translations(model.nodes.size());
        std::vector<glm::quat> rotations(model.nodes.size());
        std::vector<glm::vec3> scales(model.nodes.size());

        for (size_t i = 0; i < model.nodes.size(); ++i) {
            const tinygltf::Node &node = model.nodes[i];
            if (node.translation.size() == 3) translations[i] = glm::vec3(node.translation[0], node.translation[1], node.translation[2]);
            else translations[i] = glm::vec3(0.0f);
            if (node.rotation.size() == 4) rotations[i] = glm::quat(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
            else rotations[i] = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
            if (node.scale.size() == 3) scales[i] = glm::vec3(node.scale[0], node.scale[1], node.scale[2]);
            else scales[i] = glm::vec3(1.0f);
        }

        updateAnimation(model, animation, animationObject, time, translations, rotations, scales);

        // Fix Root Node
        int rootNodeIndex = skin.joints[0];
        const tinygltf::Node &rootNode = model.nodes[rootNodeIndex];
        translations[rootNodeIndex] = (rootNode.translation.size() == 3) ? glm::vec3(rootNode.translation[0], rootNode.translation[1], rootNode.translation[2]) : glm::vec3(0.0f);
        rotations[rootNodeIndex] = (rootNode.rotation.size() == 4) ? glm::quat(rootNode.rotation[3], rootNode.rotation[0], rootNode.rotation[1], rootNode.rotation[2]) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

        std::vector<glm::mat4> nodeTransforms(model.nodes.size());
        for (size_t i = 0; i < model.nodes.size(); ++i) {
            glm::mat4 t = glm::translate(glm::mat4(1.0f), translations[i]);
            glm::mat4 r = glm::mat4_cast(rotations[i]);
            glm::mat4 s = glm::scale(glm::mat4(1.0f), scales[i]);
            nodeTransforms[i] = t * r * s;
        }

        std::vector<glm::mat4> globalTransforms(model.nodes.size());
        computeGlobalNodeTransform(model, nodeTransforms, rootNodeIndex, glm::mat4(1.0f), globalTransforms);
        updateSkinning(globalTransforms);
    }
}

void Bird::render(glm::mat4 cameraMatrix, glm::mat4 modelMatrix, glm::vec3 camPos, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP) {
    glUseProgram(programID);
    
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, shadowTex);
    glUniform1i(glGetUniformLocation(programID, "shadowMap"), 1);
    glUniformMatrix4fv(glGetUniformLocation(programID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    
    glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &cameraMatrix[0][0]);
    glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

    if (skinObjects.size() > 0) {
        const std::vector<glm::mat4> &jointMatrices = skinObjects[0].jointMatrices;
        glUniformMatrix4fv(jointMatricesID, (GLsizei)jointMatrices.size(), GL_FALSE, glm::value_ptr(jointMatrices[0]));
    }

    static glm::vec3 lightPos(500.0f, 400.0f, 500.0f); 
    static glm::vec3 lightInt(0.3f, 0.3f, 0.35f);
    glUniform3fv(lightPositionID, 1, &lightPos[0]);
    glUniform3fv(lightIntensityID, 1, &lightInt[0]);
    glUniform3fv(ambientIntensityID, 1, &ambientLight[0]);

    glUniform3fv(cameraPositionID, 1, &camPos[0]); 
    static glm::vec3 fogColor(0.8f, 0.8f, 0.9f);
    glUniform3fv(fogColorID, 1, &fogColor[0]);
    static float fogDensity = 0.0005f;
    glUniform1f(fogDensityID, fogDensity);

    drawModel(primitiveObjects, model);
}

void Bird::renderDepth(glm::mat4 depthMVP, glm::mat4 modelMatrix) {
    static GLuint shadowProgramID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/bot.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.frag");
    glUseProgram(shadowProgramID);

    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "MVP"), 1, GL_FALSE, &depthMVP[0][0]); 
    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "ModelMatrix"), 1, GL_FALSE, &modelMatrix[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    
    if (skinObjects.size() > 0) {
        const std::vector<glm::mat4> &jointMatrices = skinObjects[0].jointMatrices;
        GLuint jmID = glGetUniformLocation(shadowProgramID, "jointMatrices");
        glUniformMatrix4fv(jmID, (GLsizei)jointMatrices.size(), GL_FALSE, glm::value_ptr(jointMatrices[0]));
    }
    
    drawModel(primitiveObjects, model);
}

void Bird::cleanup() {
    glDeleteProgram(programID);
}
