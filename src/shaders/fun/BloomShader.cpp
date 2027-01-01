#include "BloomShader.hpp"

#include "../PostProcessShaders.hpp"

/*
 * High-precision 17-tap Gaussian bloom kernel with anti-aliased prefilter
 */

namespace bv::shaders::bloom {

    constexpr char kPrefilterSource[] = R"glsl(
uniform sampler2D u_texture;
uniform vec2 u_invResolution;
uniform float u_threshold;
varying vec2 v_texCoord;

vec3 brightPass(vec3 color) {
    float brightness = max(color.r, max(color.g, color.b));
    float knee = max(0.5 * (1.0 - u_threshold), 0.001);
    float soft = brightness - u_threshold + knee;
    soft = clamp(soft, 0.0, 2.0 * knee);
    soft = (soft * soft) / (4.0 * knee + 0.00001);
    float contribution = max(soft, brightness - u_threshold);
    contribution /= max(brightness, 0.00001);
    return color * clamp(contribution, 0.0, 1.0);
}

void main() {
    vec2 halfTexel = u_invResolution * 0.5;
    vec3 c0 = brightPass(texture2D(u_texture, v_texCoord).rgb) * 0.4;
    vec3 c1 = brightPass(texture2D(u_texture, v_texCoord + vec2(-halfTexel.x, -halfTexel.y)).rgb) * 0.15;
    vec3 c2 = brightPass(texture2D(u_texture, v_texCoord + vec2( halfTexel.x, -halfTexel.y)).rgb) * 0.15;
    vec3 c3 = brightPass(texture2D(u_texture, v_texCoord + vec2(-halfTexel.x,  halfTexel.y)).rgb) * 0.15;
    vec3 c4 = brightPass(texture2D(u_texture, v_texCoord + vec2( halfTexel.x,  halfTexel.y)).rgb) * 0.15;
    gl_FragColor = vec4(c0 + c1 + c2 + c3 + c4, 1.0);
}
)glsl";

    constexpr char kBlurSource[] = R"glsl(
uniform sampler2D u_texture;
uniform vec2 u_texelStep;
varying vec2 v_texCoord;

void main() {
    vec3 bloom = texture2D(u_texture, v_texCoord).rgb * 0.105263;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 0.75).rgb * 0.102105;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 0.75).rgb * 0.102105;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 1.50).rgb * 0.093158;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 1.50).rgb * 0.093158;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 2.25).rgb * 0.080000;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 2.25).rgb * 0.080000;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 3.00).rgb * 0.064737;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 3.00).rgb * 0.064737;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 3.75).rgb * 0.049474;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 3.75).rgb * 0.049474;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 4.50).rgb * 0.035263;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 4.50).rgb * 0.035263;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 5.25).rgb * 0.023684;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 5.25).rgb * 0.023684;
    bloom += texture2D(u_texture, v_texCoord - u_texelStep * 6.00).rgb * 0.014947;
    bloom += texture2D(u_texture, v_texCoord + u_texelStep * 6.00).rgb * 0.014947;
    gl_FragColor = vec4(bloom, 1.0);
}
)glsl";

    constexpr char kCompositeSource[] = R"glsl(
uniform sampler2D u_source;
uniform sampler2D u_bloom;
uniform float u_intensity;
uniform float u_adaptive;
varying vec2 v_texCoord;

void main() {
    vec4 source = texture2D(u_source, v_texCoord);
    vec3 bloom = texture2D(u_bloom, v_texCoord).rgb;
    float bloomLuminance = dot(bloom, vec3(0.299, 0.587, 0.114));
    float lightResponse = mix(1.0, mix(0.35, 1.0, smoothstep(0.01, 0.35, bloomLuminance)), u_adaptive);
    gl_FragColor = vec4(clamp(source.rgb + bloom * u_intensity * lightResponse, 0.0, 1.0), source.a);
}
)glsl";

} // namespace bv::shaders::bloom

namespace bv::shaders {

    BloomShaderSet const kBloomShaderSet{
        kFullscreenVertexSource,
        bloom::kPrefilterSource,
        bloom::kBlurSource,
        bloom::kCompositeSource,
    };

} // namespace bv::shaders
