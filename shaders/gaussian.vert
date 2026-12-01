#version 330 core

layout(location = 0) in vec2 quadPosition;
layout(location = 1) in vec2 centerNdc;
layout(location = 2) in vec2 axisNdcX;
layout(location = 3) in vec2 axisNdcY;
layout(location = 4) in vec3 gaussianColor;
layout(location = 5) in float gaussianOpacity;

out vec2 localPosition;
out vec3 color;
out float opacity;

void main()
{
    localPosition = quadPosition;
    color = gaussianColor;
    opacity = gaussianOpacity;
    vec2 offset = axisNdcX * quadPosition.x + axisNdcY * quadPosition.y;
    gl_Position = vec4(centerNdc + offset, 0.0, 1.0);
}
