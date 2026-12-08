#version 410 core

in vec2 fUV;
in vec4 fPosEye;

out vec4 fColor;

uniform float uProgress;
uniform float uSeed;

void main() {
    float r = length(fUV);
    if (r > 1.0) {
        discard;
    }

    float angle = atan(fUV.y, fUV.x);
    // Subtle angular plasma filaments so the ring feels organic
    float filament = 0.82
        + 0.12 * sin(angle * 7.0 + uSeed * 6.0 + uProgress * 4.0)
        + 0.08 * sin(angle * 15.0 - uSeed * 11.0 - uProgress * 6.0)
        + 0.06 * cos(angle * 23.0 + uProgress * 9.0);

    // Sharp leading wavefront + softer glowing wake behind it
    float ringCenter = 0.86;
    float outerEdge = 1.0 - smoothstep(ringCenter, 0.99, r);
    float innerEdge = smoothstep(ringCenter - 0.30, ringCenter, r);
    float mainRing = outerEdge * innerEdge;

    // Bright thin leading crest
    float crest = exp(-pow((r - ringCenter) / 0.045, 2.0));

    // Brief central energy flash right at detonation
    float coreFlash = exp(-r * r * 6.0) * pow(max(0.0, 1.0 - uProgress * 3.0), 2.0);

    float intensity = (mainRing * 0.75 + crest * 1.2) * filament + coreFlash * 1.4;
    float fade = pow(clamp(1.0 - uProgress, 0.0, 1.0), 1.45);
    float alpha = clamp(intensity * fade, 0.0, 1.0);

    if (alpha < 0.008) {
        discard;
    }

    // Shift from blazing white-gold to fiery orange as the shockwave expands
    vec3 hotCol = vec3(1.6, 1.35, 0.95);
    vec3 midCol = vec3(1.3, 0.55, 0.12);
    vec3 coolCol = vec3(0.85, 0.20, 0.04);
    vec3 col = mix(hotCol, midCol, smoothstep(0.0, 0.45, uProgress));
    col = mix(col, coolCol, smoothstep(0.45, 1.0, uProgress));
    col += vec3(0.4, 0.35, 0.25) * crest * (1.0 - uProgress);

    fColor = vec4(col, alpha);
}
