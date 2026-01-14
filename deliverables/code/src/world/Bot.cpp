// Bot.cpp logic was taken from lab 4, where a lot of the code was already given as part of the assignment, 
// so it was repurposed here, and then modified to fit Bird.cpp as well

#include "Bot.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "render/shader.h"
#include <algorithm>
#include "utils/TerrainUtils.h"

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

void Bot::initialize(glm::vec3 startPos) {
    this->position = startPos;
    this->yaw = 0.0f;
    this->speed = 100.0f; // Walk speed (500 was too fast)
    this->isMoving = false;

    // load model
    if (!loadModel(model, "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/model/bot/bot.gltf")) {
        if (!loadModel(model, "src/model/bot/bot.gltf")) {
            std::cerr << "Failed to load bot model!" << std::endl;
            return; 
        }
    }
    initialized = true;

    primitiveObjects = bindModel(model);

    // prepare skinning & animation
    skinObjects = prepareSkinning(model);
    animationObjects = prepareAnimation(model);

    // load shaders
    programID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/bot.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/bot.frag");
    if (programID == 0) {
        std::cerr << "Failed to load bot shaders." << std::endl;
        initialized = false;
        return;
    }

    // get uniforms
    mvpMatrixID = glGetUniformLocation(programID, "MVP");
    modelMatrixID = glGetUniformLocation(programID, "ModelMatrix");
    depthMVPID = glGetUniformLocation(programID, "depthMVP");
    shadowMapID = glGetUniformLocation(programID, "shadowMap");
    cameraPositionID = glGetUniformLocation(programID, "cameraPosition");
    ambientIntensityID = glGetUniformLocation(programID, "ambientIntensity");
    fogColorID = glGetUniformLocation(programID, "fogColor");
    fogDensityID = glGetUniformLocation(programID, "fogDensity");
    
    jointMatricesID = glGetUniformLocation(programID, "jointMatrices");
    lightPositionID = glGetUniformLocation(programID, "lightPosition");
    lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
}

void Bot::update(float deltaTime, bool moveForward, bool moveBackward, bool strafeLeft, bool strafeRight) {
    if (!initialized) return;
    static float animationTime = 0.0f;

    // movement speed
    float moveSpeed = speed * deltaTime;

    // determine movement direction vector based on yaw, makes bot move forward and strafe left/right
    glm::vec3 forwardDir(sin(glm::radians(yaw)), 0.0f, cos(glm::radians(yaw)));
    glm::vec3 rightDir(cos(glm::radians(yaw)), 0.0f, -sin(glm::radians(yaw)));

    isMoving = false;
    
    if (moveForward) {
        glm::vec3 nextPos = position + forwardDir * moveSpeed;
        if (!TerrainUtils::checkCollision(nextPos)) {
            position = nextPos;
            isMoving = true;
        }
    }
    if (moveBackward) {
        glm::vec3 nextPos = position - forwardDir * moveSpeed;
        if (!TerrainUtils::checkCollision(nextPos)) {
            position = nextPos;
            isMoving = true;
        }
    }
    if (strafeLeft) {
        glm::vec3 nextPos = position - rightDir * moveSpeed;
        if (!TerrainUtils::checkCollision(nextPos)) {
            position = nextPos;
            isMoving = true;
        }
    }
    if (strafeRight) {
        glm::vec3 nextPos = position + rightDir * moveSpeed;
        if (!TerrainUtils::checkCollision(nextPos)) {
            position = nextPos;
            isMoving = true;
        }
    }

    // ground clamping
    position.y = TerrainUtils::getGroundHeight(position.x, position.z);

    // animation logic
    if (isMoving) {
        animationTime += deltaTime;
    } else {
        // animationTime = 0.0f; // keeps it at start frame
    }

    if (model.animations.size() > 0 && animationObjects.size() > 0 && model.skins.size() > 0 && skinObjects.size() > 0) {
        const tinygltf::Animation &animation = model.animations[0];
        const AnimationObject &animationObject = animationObjects[0];
        const tinygltf::Skin &skin = model.skins[0];

        std::vector<glm::vec3> translations(model.nodes.size());
        std::vector<glm::quat> rotations(model.nodes.size());
        std::vector<glm::vec3> scales(model.nodes.size());

        for (size_t i = 0; i < model.nodes.size(); ++i) {
            const tinygltf::Node &node = model.nodes[i];
            if (node.translation.size() == 3) translations[i] = glm::make_vec3(node.translation.data()); else translations[i] = glm::vec3(0.0f);
            if (node.rotation.size() == 4) rotations[i] = glm::make_quat(node.rotation.data()); else rotations[i] = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
            if (node.scale.size() == 3) scales[i] = glm::make_vec3(node.scale.data()); else scales[i] = glm::vec3(1.0f);
        }

        updateAnimation(model, animation, animationObject, animationTime, translations, rotations, scales);

        // rebuild matrices
        std::vector<glm::mat4> nodeTransforms(model.nodes.size());
        for (size_t i = 0; i < model.nodes.size(); ++i) {
            glm::mat4 t = glm::translate(glm::mat4(1.0f), translations[i]);
            glm::mat4 r = glm::mat4_cast(rotations[i]);
            glm::mat4 s = glm::scale(glm::mat4(1.0f), scales[i]);
            nodeTransforms[i] = t * r * s;
        }

        std::vector<glm::mat4> globalTransforms(model.nodes.size());
        computeGlobalNodeTransform(model, nodeTransforms, skin.joints[0], glm::mat4(1.0f), globalTransforms);

        updateSkinning(globalTransforms);
    }
}

void Bot::render(glm::mat4 viewMatrix, glm::mat4 projectionMatrix, glm::vec3 cameraPos, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP) {
    if (!initialized) return;
    glUseProgram(programID);

    // model matrix
    glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), position + glm::vec3(0, groundOffset, 0));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(yaw), glm::vec3(0, 1, 0));
    modelMatrix = glm::scale(modelMatrix, glm::vec3(1.5f)); 

    glm::mat4 mvp = projectionMatrix * viewMatrix * modelMatrix;
    glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
    glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
    glUniformMatrix4fv(depthMVPID, 1, GL_FALSE, &depthMVP[0][0]);

    if (skinObjects.size() > 0 && !skinObjects[0].jointMatrices.empty()) {
        glUniformMatrix4fv(jointMatricesID, skinObjects[0].jointMatrices.size(), GL_FALSE, glm::value_ptr(skinObjects[0].jointMatrices[0]));
    }

    // shadow map
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadowTex);
    glUniform1i(shadowMapID, 1);

    // environment
    glUniform3fv(cameraPositionID, 1, &cameraPos[0]);
    glUniform3fv(ambientIntensityID, 1, &ambientLight[0]);
    
    static glm::vec3 fogColor(0.8f, 0.8f, 0.9f);
    glUniform3fv(fogColorID, 1, &fogColor[0]);
    static float fogDensity = 0.0005f;
    glUniform1f(fogDensityID, fogDensity);

    // lights
    static glm::vec3 lightIntensity(0.5f, 0.5f, 0.5f); // Use similar intensity to Lab4
    static glm::vec3 lightPosition(500.0f, 400.0f, 500.0f);
    glUniform3fv(lightPositionID, 1, &lightPosition[0]);
    glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);

    drawModel(primitiveObjects, model);
}

void Bot::renderDepth(glm::mat4 depthMVP) {
    if (!initialized) return;
    
    static GLuint shadowProgramID = LoadShadersFromFile("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/bot.vert", "C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/render/shadow.frag");
    // If loading fails, just return
    if (shadowProgramID == 0) return;
    
    glUseProgram(shadowProgramID);

    // model matrix
    glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), position + glm::vec3(0, groundOffset, 0));
    modelMatrix = glm::rotate(modelMatrix, glm::radians(yaw), glm::vec3(0, 1, 0));
    modelMatrix = glm::scale(modelMatrix, glm::vec3(1.5f)); 

    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "MVP"), 1, GL_FALSE, &depthMVP[0][0]); 
    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "ModelMatrix"), 1, GL_FALSE, &modelMatrix[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shadowProgramID, "depthMVP"), 1, GL_FALSE, &depthMVP[0][0]);
    
    if (skinObjects.size() > 0 && !skinObjects[0].jointMatrices.empty()) {
        const std::vector<glm::mat4> &jointMatrices = skinObjects[0].jointMatrices;
        GLuint jmID = glGetUniformLocation(shadowProgramID, "jointMatrices");
        glUniformMatrix4fv(jmID, (GLsizei)jointMatrices.size(), GL_FALSE, glm::value_ptr(jointMatrices[0]));
    }
    
    drawModel(primitiveObjects, model);
}

void Bot::cleanup() {
    if (initialized) {
        glDeleteProgram(programID);
    }
}

// Private Helpers (Copied/Adapted from Lab4)
bool Bot::loadModel(tinygltf::Model &model, const char *filename) {
    tinygltf::TinyGLTF loader;
    std::string err, warn;
    bool res = loader.LoadASCIIFromFile(&model, &err, &warn, filename); 
    
    if (!warn.empty()) std::cout << "WARN: " << warn << std::endl;
    if (!err.empty()) std::cout << "ERR: " << err << std::endl;
    return res;
}

void Bot::bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
    // Same implementation as Lab4
    std::map<int, GLuint> vbos;
    for (size_t i = 0; i < model.bufferViews.size(); ++i) {
        const tinygltf::BufferView &bufferView = model.bufferViews[i];
        if (bufferView.target == 0) continue; 
        const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(bufferView.target, vbo);
        glBufferData(bufferView.target, bufferView.byteLength, &buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);
        vbos[i] = vbo;
    }

    for (size_t i = 0; i < mesh.primitives.size(); ++i) {
        tinygltf::Primitive primitive = mesh.primitives[i];
        GLuint vao;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        for (auto &attrib : primitive.attributes) {
            tinygltf::Accessor accessor = model.accessors[attrib.second];
            int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
            glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);
            int size = 1;
            if (accessor.type != TINYGLTF_TYPE_SCALAR) size = accessor.type;
            int vaa = -1;
            if (attrib.first.compare("POSITION") == 0) vaa = 0;
            if (attrib.first.compare("NORMAL") == 0) vaa = 1;
            if (attrib.first.compare("TEXCOORD_0") == 0) vaa = 2;
            if (attrib.first.compare("JOINTS_0") == 0) vaa = 3;
            if (attrib.first.compare("WEIGHTS_0") == 0) vaa = 4;
            if (vaa > -1) {
                glEnableVertexAttribArray(vaa);
                glVertexAttribPointer(vaa, size, accessor.componentType, accessor.normalized ? GL_TRUE : GL_FALSE, byteStride, BUFFER_OFFSET(accessor.byteOffset));
            }
        }
        PrimitiveObject primitiveObject;
        primitiveObject.vao = vao;
        primitiveObject.vbos = vbos;
        primitiveObjects.push_back(primitiveObject);
        glBindVertexArray(0);
    }
}

void Bot::bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
    if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
        bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
    }
    for (size_t i = 0; i < node.children.size(); i++) {
        bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }
}

std::vector<Bot::PrimitiveObject> Bot::bindModel(tinygltf::Model &model) {
    std::vector<PrimitiveObject> primitiveObjects;
    const tinygltf::Scene &scene = model.scenes[model.defaultScene];
    for (size_t i = 0; i < scene.nodes.size(); ++i) {
        bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
    }
    return primitiveObjects;
}

void Bot::drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
    for (size_t i = 0; i < mesh.primitives.size(); ++i) {
        GLuint vao = primitiveObjects[i].vao;
        std::map<int, GLuint> vbos = primitiveObjects[i].vbos;
        glBindVertexArray(vao);
        tinygltf::Primitive primitive = mesh.primitives[i];
        tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));
        glDrawElements(primitive.mode, indexAccessor.count, indexAccessor.componentType, BUFFER_OFFSET(indexAccessor.byteOffset));
        glBindVertexArray(0);
    }
}

void Bot::drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
    if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
        drawMesh(primitiveObjects, model, model.meshes[node.mesh]);
    }
    for (size_t i = 0; i < node.children.size(); i++) {
        drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }
}

void Bot::drawModel(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model) {
    const tinygltf::Scene &scene = model.scenes[model.defaultScene];
    for (size_t i = 0; i < scene.nodes.size(); ++i) {
        drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
    }
}

glm::mat4 Bot::getNodeTransform(const tinygltf::Node& node) {
    glm::mat4 transform(1.0f);
    if (node.matrix.size() == 16) {
        transform = glm::make_mat4(node.matrix.data());
    } else {
        if (node.translation.size() == 3) transform = glm::translate(transform, glm::vec3(glm::make_vec3(node.translation.data())));
        if (node.rotation.size() == 4) transform *= glm::mat4_cast(glm::quat(glm::make_quat(node.rotation.data())));
        if (node.scale.size() == 3) transform = glm::scale(transform, glm::vec3(glm::make_vec3(node.scale.data())));
    }
    return transform;
}

void Bot::computeLocalNodeTransform(const tinygltf::Model& model, int nodeIndex, std::vector<glm::mat4> &localTransforms) {
    const tinygltf::Node& node = model.nodes[nodeIndex];
    localTransforms[nodeIndex] = getNodeTransform(node);
    for (int childIndex : node.children) {
        computeLocalNodeTransform(model, childIndex, localTransforms);
    }
}

void Bot::computeGlobalNodeTransform(const tinygltf::Model& model, const std::vector<glm::mat4> &localTransforms, int nodeIndex, const glm::mat4& parentTransform, std::vector<glm::mat4> &globalTransforms) {
    glm::mat4 currentGlobalTransform = parentTransform * localTransforms[nodeIndex];
    globalTransforms[nodeIndex] = currentGlobalTransform;
    const tinygltf::Node& node = model.nodes[nodeIndex];
    for (int childIndex : node.children) {
        computeGlobalNodeTransform(model, localTransforms, childIndex, currentGlobalTransform, globalTransforms);
    }
}

std::vector<Bot::SkinObject> Bot::prepareSkinning(const tinygltf::Model &model) {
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

std::vector<Bot::AnimationObject> Bot::prepareAnimation(const tinygltf::Model &model) {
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
                if (outputAccessor.type == TINYGLTF_TYPE_VEC3) memcpy(&samplerObject.output[i], outputPtr + i * 3 * sizeof(float), 3 * sizeof(float));
                else if (outputAccessor.type == TINYGLTF_TYPE_VEC4) memcpy(&samplerObject.output[i], outputPtr + i * 4 * sizeof(float), 4 * sizeof(float));
            }
            animationObject.samplers.push_back(samplerObject);
        }
        animationObjects.push_back(animationObject);
    }
    return animationObjects;
}

int Bot::findKeyframeIndex(const std::vector<float>& times, float animationTime) {
    if (times.empty()) return 0;
    
    int left = 0;
    int right = times.size() - 1;
    while (left <= right) {
        int mid = (left + right) / 2;
        if (mid + 1 < times.size() && times[mid] <= animationTime && animationTime < times[mid + 1]) return mid;
        else if (times[mid] > animationTime) right = mid - 1;
        else left = mid + 1;
    }
    return std::max(0, (int)times.size() - 2);
}

void Bot::updateAnimation(const tinygltf::Model &model, const tinygltf::Animation &anim, const AnimationObject &animationObject, float time, std::vector<glm::vec3> &translations, std::vector<glm::quat> &rotations, std::vector<glm::vec3> &scales) {
    for (const auto &channel : anim.channels) {
        int targetNodeIndex = channel.target_node;
        if (targetNodeIndex < 0 || targetNodeIndex >= translations.size()) continue;

        if (channel.sampler < 0 || channel.sampler >= anim.samplers.size() || channel.sampler >= animationObject.samplers.size()) continue;
        
        const auto &sampler = anim.samplers[channel.sampler];
        const std::vector<float> &times = animationObject.samplers[channel.sampler].input;
        const std::vector<glm::vec4> &outputs = animationObject.samplers[channel.sampler].output;
        
        if (times.size() < 2 || outputs.size() < 2) continue; // Need at least 2 keyframes

        float animationTime = fmod(time, times.back());
        int keyframeIndex = findKeyframeIndex(times, animationTime);
        
        int nextKeyframeIndex = keyframeIndex + 1;
        if (nextKeyframeIndex >= times.size()) nextKeyframeIndex = 0;
        
        if (keyframeIndex < 0 || keyframeIndex >= times.size() || nextKeyframeIndex < 0 || nextKeyframeIndex >= times.size()) continue;
        if (keyframeIndex >= outputs.size() || nextKeyframeIndex >= outputs.size()) continue;

        float t0 = times[keyframeIndex];
        float t1 = times[nextKeyframeIndex];
        float t = 0.0f;
        if (t1 - t0 > 0.0001f) t = (animationTime - t0) / (t1 - t0);
        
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

void Bot::updateSkinning(const std::vector<glm::mat4> &nodeTransforms) {
    for (size_t i = 0; i < skinObjects.size(); i++) {
        if (i >= model.skins.size()) break;
        const tinygltf::Skin &skin = model.skins[i];
        
        for (size_t j = 0; j < skin.joints.size(); j++) {
            if (j >= skinObjects[i].jointMatrices.size()) break;
            
            int nodeIndex = skin.joints[j];
            if (nodeIndex < 0 || nodeIndex >= nodeTransforms.size()) continue; // Safety check
            if (j >= skinObjects[i].inverseBindMatrices.size()) continue;

            glm::mat4 globalTransform = nodeTransforms[nodeIndex];
            glm::mat4 inverseBindMatrix = skinObjects[i].inverseBindMatrices[j];
            skinObjects[i].jointMatrices[j] = globalTransform * inverseBindMatrix;
        }
    }
}
