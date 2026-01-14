#version 330 core
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 UV;
out vec4 Position_depth;

uniform mat4 MVP;
uniform mat4 ModelMatrix;
uniform mat4 ViewProjection;
uniform mat4 depthMVP;

float hash(vec2 n) { 
    return fract(sin(dot(n, vec2(12.9898, 4.1414))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 ip = floor(p);
    vec2 u = fract(p);
    u = u*u*(3.0-2.0*u);
    
    return mix(
        mix(hash(ip), hash(ip+vec2(1.0,0.0)), u.x),
        mix(hash(ip+vec2(0.0,1.0)), hash(ip+vec2(1.0,1.0)), u.x),
        u.y);
}

float getHeight(vec2 p) {
    float scale = 0.005;
    float heightScale = 60.0;
    float h = noise(p * scale) * heightScale;
    h += noise(p * scale * 2.0) * heightScale * 0.5;
    return h;
}

void main() {
    vec4 worldPos4 = ModelMatrix * vec4(vertexPosition, 1.0);
    vec3 wPos = worldPos4.xyz;
    
    wPos.y = getHeight(wPos.xz);
    worldPosition = wPos;
    
    // cañculate normal using difference
    float e = 0.1;
    float hL = getHeight(wPos.xz - vec2(e, 0.0));
    float hR = getHeight(wPos.xz + vec2(e, 0.0));
    float hD = getHeight(wPos.xz - vec2(0.0, e));
    float hU = getHeight(wPos.xz + vec2(0.0, e));
    worldNormal = normalize(vec3(hL - hR, 2.0 * e, hD - hU));

    gl_Position = ViewProjection * vec4(wPos, 1.0);
    Position_depth = depthMVP * vec4(wPos, 1.0);
    UV = vertexUV;
}
