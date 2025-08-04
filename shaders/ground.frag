#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform vec3 groundColor;

void main()
{
    // Create a simple grid pattern for the ground
    vec2 grid = fract(TexCoord * 5.0);
    float gridLine = step(0.95, grid.x) + step(0.95, grid.y);
    
    vec3 baseColor = groundColor;
    vec3 lineColor = groundColor * 0.7; // Darker lines
    
    vec3 finalColor = mix(baseColor, lineColor, gridLine);
    FragColor = vec4(finalColor, 1.0);
}