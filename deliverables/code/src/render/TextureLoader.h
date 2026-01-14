#pragma once
#include <glad/gl.h>
#include <string>
#include <vector>

// helper to load texture with fallback to internal white texture
GLuint loadTexture(const std::string& path);

// helper to load Cubemap for Skybox
GLuint loadCubemap(std::vector<std::string> faces);
