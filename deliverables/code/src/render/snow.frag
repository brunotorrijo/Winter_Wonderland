#version 330 core

uniform vec4 color;
out vec4 finalColor;

void main() {
    // soft circle
    vec2 coord = gl_PointCoord - vec2(0.5);
    float dist = length(coord);
    
    if (dist > 0.5) discard;
    
    float alpha = 1.0 - (dist * 2.0);
    alpha = pow(alpha, 0.5); // soften edge
    
    finalColor = vec4(color.rgb, color.a * alpha);
}
