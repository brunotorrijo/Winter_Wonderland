#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <map>
#include <string>
#include <tiny_gltf.h>
#include "utils/GLTFHelper.h"

struct Bird {
    // shader variable IDs
    GLuint mvpMatrixID;
    GLuint modelMatrixID;
    GLuint jointMatricesID;
    GLuint lightPositionID;
    GLuint lightIntensityID;
    GLuint ambientIntensityID;
    GLuint cameraPositionID;
    GLuint fogColorID;
    GLuint fogDensityID;
    GLuint programID;

    tinygltf::Model model;

    using PrimitiveObject = GLTFHelper::PrimitiveObject;
    std::vector<PrimitiveObject> primitiveObjects;

    // skinning 
    struct SkinObject {
        std::vector<glm::mat4> inverseBindMatrices;  
        std::vector<glm::mat4> globalJointTransforms;
        std::vector<glm::mat4> jointMatrices;
    };
    std::vector<SkinObject> skinObjects;

    // animation 
    struct SamplerObject {
        std::vector<float> input;
        std::vector<glm::vec4> output;
        int interpolation;
    };
    struct AnimationObject {
        std::vector<SamplerObject> samplers;
    };
    std::vector<AnimationObject> animationObjects;

    void initialize();
    void update(float time);
    void render(glm::mat4 cameraMatrix, glm::mat4 modelMatrix, glm::vec3 camPos, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP);
    void renderDepth(glm::mat4 depthMVP, glm::mat4 modelMatrix);
    void cleanup();

private:
    bool loadModel(tinygltf::Model &model, const char *filename);
    
    // binding helpers (kept distinct as Bird supports skinning attributes)
    void bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh);
    void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    std::vector<PrimitiveObject> bindModel(tinygltf::Model &model);

    // drawing helpers
    void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh);
    void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    void drawModel(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model);

    // animation/skinning helpers
    glm::mat4 getNodeTransform(const tinygltf::Node& node);
    void computeLocalNodeTransform(const tinygltf::Model& model, int nodeIndex, std::vector<glm::mat4> &localTransforms);
    void computeGlobalNodeTransform(const tinygltf::Model& model, const std::vector<glm::mat4> &localTransforms, int nodeIndex, const glm::mat4& parentTransform, std::vector<glm::mat4> &globalTransforms);
    std::vector<SkinObject> prepareSkinning(const tinygltf::Model &model);
    std::vector<AnimationObject> prepareAnimation(const tinygltf::Model &model);
    int findKeyframeIndex(const std::vector<float>& times, float animationTime);
    void updateAnimation(const tinygltf::Model &model, const tinygltf::Animation &anim, const AnimationObject &animationObject, float time, std::vector<glm::vec3> &translations, std::vector<glm::quat> &rotations, std::vector<glm::vec3> &scales);
    void updateSkinning(const std::vector<glm::mat4> &nodeTransforms);
};
