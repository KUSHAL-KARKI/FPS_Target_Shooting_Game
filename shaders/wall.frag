#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform vec3 wallColor;

void main()
{
    // Create a brick pattern
    vec2 brickCoord = TexCoord * 8.0;
    vec2 brickID = floor(brickCoord);
    vec2 brickPos = fract(brickCoord);
    
    // Offset every other row
    if (mod(brickID.y, 2.0) == 1.0) {
        brickPos.x = fract(brickPos.x + 0.5);
    }
    
    // Create mortar lines
    float mortar = step(0.05, brickPos.x) * step(0.05, brickPos.y) * 
                   step(brickPos.x, 0.95) * step(brickPos.y, 0.95);
    
    vec3 brickColor = wallColor;
    vec3 mortarColor = wallColor * 0.5;
    
    vec3 finalColor = mix(mortarColor, brickColor, mortar);
    FragColor = vec4(finalColor, 1.0);
}