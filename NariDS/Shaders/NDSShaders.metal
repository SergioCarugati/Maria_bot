#include <metal_stdlib>
using namespace metal;

// Vertex shader for screen rendering
struct VertexIn {
    float2 position [[attribute(0)]];
    float2 texCoord [[attribute(1)]];
};

struct VertexOut {
    float4 position [[position]];
    float2 texCoord;
};

vertex VertexOut nds_vertex(
    VertexIn in [[stage_in]])
{
    VertexOut out;
    out.position = float4(in.position, 0.0, 1.0);
    out.texCoord = in.texCoord;
    return out;
}

// Nearest neighbor (no filtering)
fragment float4 nds_fragment_nearest(
    VertexOut in [[stage_in]],
    texture2d<float> tex [[texture(0)]])
{
    constexpr sampler s(filter::nearest, address::clamp_to_edge);
    return tex.sample(s, in.texCoord);
}

// Bilinear filtering
fragment float4 nds_fragment_bilinear(
    VertexOut in [[stage_in]],
    texture2d<float> tex [[texture(0)]])
{
    constexpr sampler s(filter::linear, address::clamp_to_edge);
    return tex.sample(s, in.texCoord);
}

// LCD grid effect (simulates pixel gaps)
fragment float4 nds_fragment_lcd(
    VertexOut in [[stage_in]],
    texture2d<float> tex [[texture(0)]],
    constant float2& screenSize [[buffer(0)]])
{
    constexpr sampler s(filter::linear, address::clamp_to_edge);
    float4 color = tex.sample(s, in.texCoord);

    // LCD grid pattern
    float2 pixel = in.texCoord * screenSize;
    float2 grid = fract(pixel);

    // Subpixel RGB pattern
    float subX = fract(pixel.x * 3.0);
    float3 sub = float3(
        step(0.0, subX) * step(subX, 0.33),
        step(0.33, subX) * step(subX, 0.66),
        step(0.66, subX) * step(subX, 1.0)
    );

    // Scanline effect
    float scanline = 0.85 + 0.15 * sin(pixel.y * 3.14159);

    // Grid gaps
    float gap = 1.0 - 0.1 * (step(0.92, grid.x) + step(0.92, grid.y));

    color.rgb *= scanline * gap;
    return color;
}

// CRT effect
fragment float4 nds_fragment_crt(
    VertexOut in [[stage_in]],
    texture2d<float> tex [[texture(0)]],
    constant float2& screenSize [[buffer(0)]])
{
    constexpr sampler s(filter::linear, address::clamp_to_edge);

    // Slight barrel distortion
    float2 uv = in.texCoord - 0.5;
    float r2 = dot(uv, uv);
    uv *= 1.0 + r2 * 0.1;
    uv += 0.5;

    if(uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0)
        return float4(0, 0, 0, 1);

    float4 color = tex.sample(s, uv);

    // Scanlines
    float scanline = 0.8 + 0.2 * sin(uv.y * screenSize.y * 3.14159 * 2.0);
    color.rgb *= scanline;

    // RGB chromatic aberration
    float2 offset = float2(0.002, 0);
    color.r = tex.sample(s, uv + offset).r;
    color.b = tex.sample(s, uv - offset).b;

    // Vignette
    float vignette = 1.0 - 0.5 * dot(uv - 0.5, uv - 0.5) * 4.0;
    color.rgb *= max(0.0, vignette);

    return color;
}

// Color correction (NDS color space adjustment)
fragment float4 nds_fragment_colorCorrect(
    VertexOut in [[stage_in]],
    texture2d<float> tex [[texture(0)]])
{
    constexpr sampler s(filter::linear, address::clamp_to_edge);
    float4 color = tex.sample(s, in.texCoord);

    // NDS tends to be slightly more saturated
    // Simple gamma + saturation adjustment
    float3 col = color.rgb;
    col = pow(col, float3(0.95));  // Slight gamma

    // Saturation boost
    float luma = dot(col, float3(0.299, 0.587, 0.114));
    col = mix(float3(luma), col, 1.1);

    return float4(col, color.a);
}
