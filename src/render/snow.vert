#version 330 core

layout(location = 0) in vec3 initPos;

uniform mat4 VP;
uniform vec3 cameraPosition;
uniform float time;

void main() {
    float boxSize = 250.0f;
    float halfBox = boxSize / 2.0f;
    float height = 200.0f;
    
    // animate snow falling
    float fallSpeed = 20.0f;
    float yOffset = -time * fallSpeed;
    
    // calculate world position relative to camera. want the snow to "follow" the camera's general area but wrap loop
    vec3 localPos = initPos;
    localPos.y += yOffset;
    
    // relative to camera logic
    vec3 worldPos = cameraPosition + localPos;
    
    // proper modulo wrapping to keep it in a box around camera
    // we use the initial random offset (initPos) combined with cameraPos
    // the particle is at (Camera + Offset) % BoxSize
    
    // simplified loop:
    // Position = (initPos + offset) modulo Box
    // center around camera
    
    vec3 offset = vec3(0.0, yOffset, 0.0);
    vec3 p = initPos + offset; // Moving downwards

    
    vec3 relativeP = p - cameraPosition;
    vec3 wrappedRel = mod(relativeP + vec3(halfBox, height/2.0, halfBox), vec3(boxSize, height, boxSize)) - vec3(halfBox, height/2.0, halfBox);
    
    vec3 finalPos = cameraPosition + wrappedRel;

    gl_Position = VP * vec4(finalPos, 1.0);
    
    // scale point size by distance
    float dist = distance(finalPos, cameraPosition);
    gl_PointSize = 3000.0 / dist; // simple attenuation
}
