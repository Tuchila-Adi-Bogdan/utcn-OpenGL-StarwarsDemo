#version 410 core

in vec2 fUV;
in vec4 fColor;
in float fType;

out vec4 fColorOut;

void main() {
    float r = length(fUV);

    if (fType < 0.5) {
        // Type 0: Bright glowing spark / ember
        if (r > 1.0) discard;
        float glow = exp(-r * r * 5.2);
        vec3 col = mix(fColor.rgb, vec3(1.8, 1.65, 1.3), smoothstep(0.5, 1.0, glow));
        float alpha = glow * fColor.a;
        if (alpha < 0.01) discard;
        fColorOut = vec4(col, alpha);
    }
    else if (fType < 1.5) {
        // Type 1: Soft billowing fire / smoke puff
        if (r > 1.0) discard;
        float angle = atan(fUV.y, fUV.x);
        float wisp = 0.82 + 0.18 * sin(angle * 3.0 + fColor.a * 5.0) * cos(angle * 5.0);
        float radial = clamp(1.0 - r / wisp, 0.0, 1.0);
        float alpha = pow(radial, 1.6) * fColor.a;
        if (alpha < 0.01) discard;
        fColorOut = vec4(fColor.rgb, alpha);
    }
    else {
        // Type 2: Jagged spinning hull debris chunk with molten rim
        float angle = atan(fUV.y, fUV.x);
        float radiusLimit = 0.58 + 0.16 * sin(angle * 3.0 + 1.2) + 0.12 * cos(angle * 5.0 - 0.7);
        if (r > radiusLimit) discard;

        // Dark hull interior, subtle hot orange edge while young (encoded in fColor.a)
        float edgeHot = smoothstep(radiusLimit * 0.55, radiusLimit, r) * fColor.a;
        vec3 hullCol = fColor.rgb * (0.65 + 0.35 * (1.0 - r / radiusLimit));
        vec3 col = mix(hullCol, vec3(1.3, 0.4, 0.05), edgeHot * 0.65);
        fColorOut = vec4(col, clamp(fColor.a * 1.3, 0.0, 1.0));
    }
}
