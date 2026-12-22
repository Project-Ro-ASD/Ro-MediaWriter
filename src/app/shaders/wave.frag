#version 440
// SPDX-License-Identifier: GPL-2.0-or-later
// The backdrop while an image is written: left of a waving edge the picture has its colours,
// right of it the picture is still grey. Computed here so that the wave costs no processor time.
// After a change run tools/build-shaders.sh; the application loads the generated wave.frag.qsb.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float shown; // 0-1, coloured part
    float phase; // moves the wave
    float shine; // strength of the light on the coloured side
    vec2 size; // of the item, in logical pixels
    vec4 edgeColor;
    vec4 greyTint; // colour and strength laid over the grey side (Qt passes it premultiplied)
};
layout(binding = 1) uniform sampler2D source;

// Three bends with different lengths and speeds, soft like the dunes of the picture
float bend(float y, float offset)
{
    return 26.0 * sin(y * 0.0105 + phase * 0.9 + offset) + 13.0 * sin(y * 0.021 - phase * 1.35 + offset * 1.7)
        + 5.0 * sin(y * 0.041 + phase * 2.1 + offset * 0.6);
}

// 1 left of an edge at distance d, 0 right of it, one pixel soft
float leftOf(float d)
{
    return 1.0 - smoothstep(-0.7, 0.7, d);
}

void main()
{
    vec2 p = qt_TexCoord0 * size;
    float amplitude = min(1.0, min(shown * 9.0, (1.0 - shown) * 9.0 + 0.12));
    float x = p.x - (shown * (size.x + 90.0) - 45.0);

    vec3 picture = texture(source, qt_TexCoord0).rgb;
    vec3 grey = vec3(dot(picture, vec3(0.299, 0.587, 0.114))) * (1.0 - greyTint.a) + greyTint.rgb;

    // veils running ahead of the edge
    grey = mix(grey, edgeColor.rgb, 0.10 * leftOf(x - (58.0 + bend(p.y, 2.1)) * amplitude));
    grey = mix(grey, edgeColor.rgb, 0.16 * leftOf(x - (36.0 + bend(p.y, 1.2)) * amplitude));
    grey = mix(grey, edgeColor.rgb, 0.26 * leftOf(x - (17.0 + bend(p.y, 0.5)) * amplitude));

    // light on the fold behind the edge
    float fold = (x - (bend(p.y, -0.35) - 16.0) * amplitude) / 15.0;
    picture = mix(picture, vec3(1.0), shine * exp(-fold * fold) * amplitude);

    // distance to the edge, measured across the line rather than along x
    float edge = bend(p.y, 0.0) * amplitude;
    float slope = (bend(p.y + 1.0, 0.0) - bend(p.y, 0.0)) * amplitude;
    float d = (x - edge) / sqrt(1.0 + slope * slope);
    vec3 color = mix(grey, picture, leftOf(d));
    color = mix(color, edgeColor.rgb, 1.0 - smoothstep(0.7, 1.9, abs(d)));

    fragColor = vec4(color, 1.0) * qt_Opacity;
}
