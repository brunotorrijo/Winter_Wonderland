#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec2 UV;
in vec4 Position_depth;

out vec3 finalColor;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform vec3 ambientIntensity;
uniform sampler2D textureSampler;
uniform vec3 cameraPosition;
uniform vec3 fogColor;
uniform float fogDensity;
uniform sampler2D shadowMap;

float calculateShadow(vec4 fragPosLightSpace) {
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    
    float currentDepth = projCoords.z;
    float bias = 0.002;
    
    // PCF for soft shadows
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;        
        }    
    }
    shadow /= 9.0;
    
    if(projCoords.z > 1.0) shadow = 0.0;
    return shadow;
}

void main() {
    vec3 lightDir = normalize(lightPosition);
    vec3 textureColor = texture(textureSampler, UV).rgb;
    
    float diff = max(dot(worldNormal, lightDir), 0.0);
    
    // toon shading step
    float intensity;
    if (diff > 0.95) intensity = 1.0;
    else if (diff > 0.5) intensity = 0.6;
    else if (diff > 0.25) intensity = 0.3;
    else intensity = 0.1;

    vec3 diffuse = intensity * lightIntensity * textureColor;
    vec3 ambient = ambientIntensity * textureColor;
    
    float shadow = calculateShadow(Position_depth);
    vec3 linearColor = ambient + (1.0 - shadow) * diffuse;
    
    // tone mapping + gamma correction
    linearColor = linearColor / (1.0 + linearColor);
    vec3 color = pow(linearColor, vec3(1.0 / 2.2));

    // fog
    float dist = distance(worldPosition, cameraPosition);
    float fogFactor = clamp(exp(-pow(dist * fogDensity, 2.0)), 0.0, 1.0);
    finalColor = mix(fogColor, color, fogFactor);
}
