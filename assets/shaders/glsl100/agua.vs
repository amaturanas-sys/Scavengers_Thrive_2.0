#version 100
precision highp float;
#define ATTR attribute
#define VARY varying
ATTR vec3 vertexPosition;
ATTR vec2 vertexTexCoord;
ATTR vec2 vertexTexCoord2;
ATTR vec3 vertexNormal;
ATTR vec4 vertexColor;
uniform mat4 mvp;
uniform vec4 uOrigin;
VARY vec2 vRel;
VARY vec2 vFlow;
VARY vec4 vColor;
VARY vec4 vInfo;
VARY float vGust;
const float K1 = 0.1308997;
const float W1 = 0.0523599;
void main() {
    vec3 p = vertexPosition;
    vec2 rel = p.xz - uOrigin.xz;
    float t = uOrigin.w;
    float sea = step(1.5, vertexNormal.x);
    float river = step(0.5, vertexNormal.x) - sea;
    float calm = 1.0 - clamp(vertexNormal.y * 2.0, 0.0, 1.0);
    float depth = vertexTexCoord.x;
    float bob = 0.035 * sin(t * W1 * 22.0 + rel.x * K1 * 2.0 + rel.y * K1) * (1.0 - river);
    float swell = 0.12 * sin(t * W1 * 12.0 + rel.x * K1 - rel.y * K1) * smoothstep(1.0, 6.0, depth);
    float surge = 0.28 * sin(t * W1 * 16.0 + depth * 1.4 + 0.6 * sin(rel.x * K1 + rel.y * K1 * 2.0))
                * (1.0 - smoothstep(0.5, 3.5, depth));
    float lift = (bob + sea * (swell + surge)) * calm;
    p.y += lift;
    vRel = rel;
    vFlow = vertexTexCoord2;
    vColor = vertexColor;
    vInfo = vec4(depth + lift, vertexTexCoord.y, sea, vertexNormal.y);
    vGust = 0.07 * sin(rel.x * K1 * 2.0 + rel.y * K1 - t * W1 * 8.0) * (1.0 - river) * calm;
    gl_Position = mvp * vec4(p, 1.0);
}
