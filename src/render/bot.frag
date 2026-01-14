#version 330 core

in vec3 worldPosition;
in vec3 worldNormal; 
in vec4 Position_depth;

out vec3 finalColor;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform vec3 cameraPosition;
uniform vec3 fogColor;
uniform float fogDensity;
uniform vec3 ambientIntensity;

uniform sampler2D shadowMap;
uniform mat4 depthMVP;

float calculateShadow(vec4 fragPosLightSpace) {
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if(projCoords.z > 1.0) return 0.0;
    float currentDepth = projCoords.z;
    float bias = 0.005; 
    
    // PCF
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;        
        }    
    }
    shadow /= 9.0;
    return shadow;
}

void main()
{
	// Directional light: use normalized light position as direction
	vec3 lightDir = normalize(lightPosition);
    
    // Directional light diffuse (Toon Shading)
    float nDotL = max(dot(worldNormal, lightDir), 0.0);
    float intensity;
    if (nDotL > 0.95) intensity = 1.0;
    else if (nDotL > 0.5) intensity = 0.6;
    else if (nDotL > 0.25) intensity = 0.3;
    else intensity = 0.1;
    
	vec3 diffuse = lightIntensity * intensity;

    // ambient
    vec3 ambient = ambientIntensity; 
    
    // shadow
    float shadow = calculateShadow(Position_depth);
    
    vec3 linearColor = ambient + diffuse * (1.0 - shadow);

	// tone mapping
	linearColor = linearColor / (1.0 + linearColor);

	// gamma correction
	vec3 color = pow(linearColor, vec3(1.0 / 2.2));
    
    // fog
    float dist = distance(worldPosition, cameraPosition);
    float fogFactor = exp(-pow(dist * fogDensity, 2.0));
    fogFactor = clamp(fogFactor, 0.0, 1.0);
    finalColor = mix(fogColor, color, fogFactor);
}
