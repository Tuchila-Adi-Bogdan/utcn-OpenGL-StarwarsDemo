#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;

out vec3 fLocalPos;
out vec3 fNormalEye;
out vec3 fViewDir;
out float fDisp;
out vec4 fPosEye;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float uProgress;
uniform float uTime;
uniform float uSeed;

// Fast 3D hash & value noise for organic turbulent displacement
float hash31(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

float noise3D(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);

    float n000 = hash31(i + vec3(0.0, 0.0, 0.0));
    float n100 = hash31(i + vec3(1.0, 0.0, 0.0));
    float n010 = hash31(i + vec3(0.0, 1.0, 0.0));
    float n110 = hash31(i + vec3(1.0, 1.0, 0.0));
    float n001 = hash31(i + vec3(0.0, 0.0, 1.0));
    float n101 = hash31(i + vec3(1.0, 0.0, 1.0));
    float n011 = hash31(i + vec3(0.0, 1.0, 1.0));
    float n111 = hash31(i + vec3(1.0, 1.0, 1.0));

    float nx00 = mix(n000, n100, f.x);
    float nx10 = mix(n010, n110, f.x);
    float nx01 = mix(n001, n101, f.x);
    float nx11 = mix(n011, n111, f.x);

    float nxy0 = mix(nx00, nx10, f.y);
    float nxy1 = mix(nx01, nx11, f.y);

    return mix(nxy0, nxy1, f.z);
}

float fbm(vec3 p) {
    float val = 0.0;
    float amp = 0.55;
    for (int i = 0; i < 3; i++) {
        val += amp * noise3D(p);
        p = p * 2.05 + vec3(17.1, 31.7, 11.3);
        amp *= 0.5;
    }
    return val;
}

void main() {
    vec3 dir = normalize(vPosition + vec3(0.0001));
    // Animate noise outward & swirling so the fireball visibly boils
    vec3 samplePos = vPosition * 1.9 + vec3(uSeed * 7.3, uSeed * 13.1, uSeed * 5.7) - dir * (uTime * 1.6);
    float n = fbm(samplePos);

    // Stronger lobes as the explosion expands
    float dispAmount = (n - 0.35) * (0.45 + 0.75 * uProgress);
    vec3 displacedPos = vPosition + normalize(vNormal + dir * 0.5) * dispAmount;

    fLocalPos = vPosition;
    fDisp = n;

    fPosEye = view * model * vec4(displacedPos, 1.0);
    mat3 normalMat = mat3(transpose(inverse(view * model)));
    fNormalEye = normalize(normalMat * vNormal);
    fViewDir = normalize(-fPosEye.xyz);

    gl_Position = projection * fPosEye;
}
