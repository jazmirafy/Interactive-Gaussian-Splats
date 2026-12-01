#version 330 core

in vec2 localPosition;
in vec3 color;
in float opacity;

out vec4 fragmentColor;

void main()
{
    float radiusSquared = dot(localPosition, localPosition);
    if (radiusSquared > 1.0)
    {
        discard;
    }

    float gaussianWeight = exp(-4.5 * radiusSquared);
    fragmentColor = vec4(color, opacity * gaussianWeight);
}
