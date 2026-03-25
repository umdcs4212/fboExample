#version 330 core

layout(location=0) out vec4 fragmentColor;

in vec3 color;

void main(void)
{
  fragmentColor = vec4(color, 1.0);
}
