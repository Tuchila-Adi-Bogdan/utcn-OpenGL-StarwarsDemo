#version 410 core

in vec3 fLocalPos;
in vec3 fNormalEye;
in vec3 fViewDir;
in float fDisp;
in vec4 fPosEye;

out vec4 fColor;

uniform float uProgress;
uniform float uTime;
uniform float uSeed;
uniform float uIntensity;
uniform int fogInit;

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
    float amp = 0.5;
    for (int i = 0; i < 4; i++) {
        val += amp * noise3D(p);
        p = p * 2.1 + vec3(13.7, 29.3, 7.1);
        amp *= 0.5;
    }
    return val;
}

float computeFog() {
    float fogDensity = 0.005;
    float fragmentDistance = length(fPosEye);
    float fogFactor = exp(-pow(fragmentDistance * fogDensity, 2.0));
    return clamp(fogFactor, 0.0, 1.0);
}

void main() {
    vec3 N = normalize(fNormalEye);
    vec3 V = normalize(fViewDir);
    float ndotv = abs(dot(N, V));

    // Detailed billowing turbulence in fragment space
    vec3 dir = normalize(fLocalPos + vec3(0.0001));
    vec3 p = fLocalPos * 3.2 + vec3(uSeed * 9.1, uSeed * 4.3, uSeed * 15.7) - dir * (uTime * 2.2);
    float turb = fbm(p);

    // Combine vertex displacement (crevices stay hotter than protruding smoke lobes)
    float coreMask = clamp(ndotv * 0.85 + 0.15, 0.0, 1.0);
    float cooling = pow(uProgress, 0.85);
    float heat = (1.15 - cooling * 1.15) * (0.45 + 0.85 * turb) * (0.65 + 0.55 * coreMask);
    // Crevices between lobes glow hotter like molten cracks in smoke
    heat += (1.0 - fDisp) * 0.35 * (1.0 - uProgress);
    heat = clamp(heat, 0.0, 1.3);

    // Blackbody fire-to-smoke color ramp (linear space for GL_FRAMEBUFFER_SRGB)
    vec3 darkSmoke  = vec3(0.035, 0.032, 0.035);
    vec3 emberRed   = vec3(0.45, 0.04, 0.005);
    vec3 fieryOrng  = vec3(1.15, 0.24, 0.015);
    vec3 brightYel  = vec3(1.45, 0.82, 0.12);
    vec3 whiteCore  = vec3(1.8, 1.65, 1.25);

    vec3 col = mix(darkSmoke, emberRed, smoothstep(0.08, 0.24, heat));
    col = mix(col, fieryOrng, smoothstep(0.24, 0.48, heat));
    col = mix(col, brightYel, smoothstep(0.48, 0.76, heat));
    col = mix(col, whiteCore, smoothstep(0.76, 1.05, heat));
    col *= uIntensity;

    // Noise-eroded alpha + soft silhouette edge so it never looks like a hard circle
    float edgeSoftness = smoothstep(0.05, 0.55, ndotv);
    float dissolveThreshold = smoothstep(0.25, 1.0, uProgress) * 0.92;
    float density = smoothstep(dissolveThreshold - 0.18, dissolveThreshold + 0.22, turb * 0.85 + coreMask * 0.35);
    float fadeOut = 1.0 - smoothstep(0.65, 1.0, uProgress);
    float alpha = density * edgeSoftness * fadeOut;

    if (alpha < 0.01) {
        discard;
    }

    vec3 finalRGB = col;
    if (fogInit == 1) {
        float fogFactor = computeFog();
        vec3 fogColor = vec3(0.5, 0.5, 0.5);
        finalRGB = mix(fogColor, finalRGB, fogFactor);
    }

    fColor = vec4(finalRGB, clamp(alpha, 0.0, 0.96));
}
