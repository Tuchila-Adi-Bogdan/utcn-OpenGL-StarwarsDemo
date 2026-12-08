#version 410 core

layout(location = 0) in vec2 vQuadPos;   // [-0.5, 0.5] billboard corner
layout(location = 1) in vec3 iPos;       // Instance world position
layout(location = 2) in float iSize;     // Instance billboard size
layout(location = 3) in vec4 iColor;     // Instance RGBA color
layout(location = 4) in float iType;     // 0 = spark, 1 = fire/smoke puff, 2 = hull debris
layout(location = 5) in float iRotation; // Instance 2D spin angle

out vec2 fUV;
out vec4 fColor;
out float fType;

uniform mat4 view;
uniform mat4 projection;

void main() {
    // Extract camera right & up vectors from view matrix for true billboards
    vec3 camRight = vec3(view[0][0], view[1][0], view[2][0]);
    vec3 camUp    = vec3(view[0][1], view[1][1], view[2][1]);

    float c = cos(iRotation);
    float s = sin(iRotation);
    vec2 rotated = vec2(
        vQuadPos.x * c - vQuadPos.y * s,
        vQuadPos.x * s + vQuadPos.y * c
    );

    vec3 worldPos = iPos + (camRight * rotated.x + camUp * rotated.y) * iSize;

    fUV = vQuadPos * 2.0; // [-1, 1]
    fColor = iColor;
    fType = iType;

    gl_Position = projection * view * vec4(worldPos, 1.0);
}
