#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

struct Ground {
	GLuint vao;
	GLuint programID;
	GLuint textureID;
	GLuint mvpMatrixID;
    GLuint vpMatrixID;
	GLuint modelMatrixID;
	GLuint lightPositionID;
	GLuint lightIntensityID;
	GLuint ambientIntensityID;
	GLuint textureSamplerID;
	GLuint cameraPositionID;
	GLuint fogColorID;
	GLuint fogDensityID;
    
    int vertexCount;

	void initialize();
	void render(glm::mat4 vp, glm::vec3 camPos, glm::vec3 ambientLight, GLuint shadowTex, glm::mat4 depthMVP);
	void renderDepth(glm::mat4 depthMVP, glm::vec3 camPos);
	void cleanup();
};
