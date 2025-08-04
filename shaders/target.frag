// shaders/target.frag
#version 330 core
out vec4 FragColor;

uniform vec3 objectColor; // Color of the target

void main()
{
    FragColor = vec4(objectColor, 1.0f);
}