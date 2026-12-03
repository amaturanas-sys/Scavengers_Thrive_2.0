#version 100
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
#define VARY varying
#define TEX texture2D
#define FRAG gl_FragColor
uniform sampler2D texture0;
uniform sampler2D texture1;
uniform vec4 colDiffuse;
uniform vec4 uPhase;
uniform vec4 uPulse;
uniform vec4 uBodies[8];
VARY vec2 vRel;
VARY vec2 vFlow;
VARY vec4 vColor;
VARY vec4 vInfo;
VARY float vGust;
void main() {
    vec2 uv = vRel / 6.0;
    vec2 fuv = vRel / 12.0;
    vec2 f = vFlow * (1.6 / 6.0);
    float blend = abs(1.0 - 2.0 * uPhase.x);
    float ra = TEX(texture0, uv - f * uPhase.x).r;
    float rb = TEX(texture0, uv - f * uPhase.y + vec2(0.37, 0.61)).r;
    float ripple = mix(ra, rb, blend);
    float r2 = TEX(texture0, uv * 0.75 + uPhase.zw).r;
    float shade = 0.5 * (ripple + r2) + vGust;
    float glint = smoothstep(0.9, 0.98, min(ripple, r2 + 0.03));
    float na = TEX(texture1, fuv - f * 0.5 * uPhase.x).r;
    float nb = TEX(texture1, fuv - f * 0.5 * uPhase.y + vec2(0.5, 0.5)).r;
    float noise = mix(na, nb, blend);
    float sea = vInfo.z;
    float ice = vInfo.w;
    float shore = vInfo.y < 0.0 ? 0.0 : 1.0 - smoothstep(0.0, mix(0.3, 1.1, sea), vInfo.x);
    float foam = shore * smoothstep(0.62 - 0.32 * shore, 0.8, noise + 0.12 * uPulse.x * (0.4 + sea));
    foam = max(foam, max(vInfo.y, 0.0) * smoothstep(0.42, 0.72, noise));
    for (int i = 0; i < 8; i++) {
        vec4 b = uBodies[i];
        float d = length(vRel - b.xy);
        float ring = 1.0 - smoothstep(0.0, 0.2, abs(d - b.z));
        float inner = 1.0 - smoothstep(0.0, b.z, d);
        foam = max(foam, b.w * max(ring, 0.6 * inner) * smoothstep(0.25, 0.55, noise + 0.2));
    }
    foam *= 1.0 - clamp(ice * 2.0, 0.0, 1.0);
    vec3 col = vColor.rgb * shade + glint * 0.16 * (1.0 - ice);
    col = mix(col, vec3(0.96, 0.98, 1.0), foam * 0.92);
    FRAG = vec4(col, mix(vColor.a, 0.96, foam)) * colDiffuse;
}
