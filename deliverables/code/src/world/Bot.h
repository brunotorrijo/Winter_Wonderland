#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <map>
#include <string>
#include <tiny_gltf.h>
#include "utils/GLTFHelper.h"

struct Bot {
    // Shader variable IDs
    GLuint mvpMatrixID;
    GLuint modelMatrixID; 
    GLuint depthMVPID;    
    GLuint shadowMapID;   
    GLuint cameraPositionID; 
    GLuint ambientIntensityID; 
    GLuint fogColorID; 
    GLuint fogDensityID;
    
    GLuint jointMatricesID;
    GLuint lightPositionID;
    GLuint lightIntensityID;
    GLuint programID;

    tinygltf::Model model;

    using PrimitiveObject = GLTFHelper::PrimitiveObject;
    std::vector<PrimitiveObject> primitiveObjects;

    // Skinning 
    struct SkinObject {
        std::vector<glm::mat4> inverseBindMatrices;  
        std::vector<glm::mat4> globalJointTransforms;
        std::vector<glm::mat4> jointMatrices;
    };
    std::vector<SkinObject> skinObjects;

    // Animation 
    struct SamplerObject {
        std::vector<float> input;
        std::vector<glm::vec4> output;
        int interpolation;
    };
    struct AnnotationObject { 
        int dummy; 
    };
    struct AnimationObject {
        std::vector<SamplerObject> samplers;
    };
    std::vector<AnimationObject> animationObjects;
    
    // State
    glm::vec3 position;
    float yaw;
    float speed;
    float groundOffset = -1.5f; // increased from -3.5f to reduce clipping, even though it did not help much
    bool isMoving;
    bool initialized = false;

    void initialize(glm::vec3 startPos);
    void update(float deltaTime, bool moveForward, bool moveBackward, bool strafeLeft, bool strafeRight);
    
    // updated render signature to accept environment data
    void render(glm::mat4 viewMatrix, glm::mat4 projectionMatrix, glm::vec3 cameraPos, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP);
    
    // added renderDepth for shadow casting
    void renderDepth(glm::mat4 depthMVP);

    void cleanup();

private:
    bool loadModel(tinygltf::Model &model, const char *filename);
    
    // Binding helpers 
    void bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh);
    void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    std::vector<PrimitiveObject> bindModel(tinygltf::Model &model);

    // Drawing helpers
    void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh);
    void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    void drawModel(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model);

    // Animation/Skinning helpers
    glm::mat4 getNodeTransform(const tinygltf::Node& node);
    void computeLocalNodeTransform(const tinygltf::Model& model, int nodeIndex, std::vector<glm::mat4> &localTransforms);
    void computeGlobalNodeTransform(const tinygltf::Model& model, const std::vector<glm::mat4> &localTransforms, int nodeIndex, const glm::mat4& parentTransform, std::vector<glm::mat4> &globalTransforms);
    std::vector<SkinObject> prepareSkinning(const tinygltf::Model &model);
    std::vector<AnimationObject> prepareAnimation(const tinygltf::Model &model);
    int findKeyframeIndex(const std::vector<float>& times, float animationTime);
    void updateAnimation(const tinygltf::Model &model, const tinygltf::Animation &anim, const AnimationObject &animationObject, float time, std::vector<glm::vec3> &translations, std::vector<glm::quat> &rotations, std::vector<glm::vec3> &scales);
    void updateSkinning(const std::vector<glm::mat4> &nodeTransforms);
};
