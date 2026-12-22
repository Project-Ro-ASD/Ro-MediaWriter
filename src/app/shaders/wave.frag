#version 440
// SPDX-License-Identifier: GPL-2.0-or-later
// The picture behind the window. While an image is written it has its colours left of a waving edge
// and is still grey right of it. Computed here so that the wave costs hardly any processor time.
// After a change run tools/build-shaders.sh; the application loads the generated wave.frag.qsb.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float shown; // 0-1, coloured part
    float phase; // moves the wave
    float shine; // strength of the light on the coloured side
    float corner; // radius of the window's corners
    vec2 size; // of the item, in logical pixels
    vec4 edgeColor;
    vec4 greyTint; // laid over the grey side (Qt passes it premultiplied)
};
layout(binding = 1) uniform sampler2D source;

// Three bends with different lengths and speeds, soft like the dunes of the picture
float bend(float y, float offset)
{
    return 26.0 * sin(y * 0.0105 + phase * 0.9 + offset) + 13.0 * sin(y * 0.021 - phase * 1.35 + offset * 1.7)
        + 5.0 * sin(y * 0.041 + phase * 2.1 + offset * 0.6);
}

// 1 where the distance is negative, 0 where it is positive, one device pixel soft
float inside(float d, float pixel)
{
    return 1.0 - smoothstep(-0.5 * pixel, 0.5 * pixel, d);
}

void main()
{
    vec2 p = qt_TexCoord0 * size;
    float pixel = max(fwidth(p.y), 0.25);
    vec3 color = texture(source, qt_TexCoord0).rgb;

    if (shown < 0.999) {
        float amplitude = min(1.0, min(shown * 9.0, (1.0 - shown) * 9.0 + 0.12));
        float x = p.x - (shown * (size.x + 90.0) - 45.0);
        vec3 picture = color;
        vec3 grey = vec3(dot(picture, vec3(0.3, 0.59, 0.11))) * (1.0 - greyTint.a) + greyTint.rgb;

        // veils running ahead of the edge
        grey = mix(grey, edgeColor.rgb, 0.10 * inside(x - (58.0 + bend(p.y, 2.1)) * amplitude, pixel));
        grey = mix(grey, edgeColor.rgb, 0.16 * inside(x - (36.0 + bend(p.y, 1.2)) * amplitude, pixel));
        grey = mix(grey, edgeColor.rgb, 0.26 * inside(x - (17.0 + bend(p.y, 0.5)) * amplitude, pixel));

        // light on the fold behind the edge: a wide and a narrow band, measured across the line
        float fold = bend(p.y, -0.35);
        float across = 1.0 / sqrt(1.0 + pow((bend(p.y + 1.0, -0.35) - fold) * amplitude, 2.0));
        float wide = abs(x - (fold - 26.0) * amplitude) * across - 14.3;
        float narrow = abs(x - (fold - 11.0) * amplitude) * across - 6.05;
        picture = mix(picture, vec3(1.0), 0.08 * shine * inside(wide, pixel));
        picture = mix(picture, vec3(1.0), 0.16 * shine * inside(narrow, pixel));

        float edge = bend(p.y, 0.0) * amplitude;
        float slope = (bend(p.y + 1.0, 0.0) - bend(p.y, 0.0)) * amplitude;
        float d = (x - edge) / sqrt(1.0 + slope * slope);
        color = mix(grey, picture, inside(d, pixel));
        color = mix(color, edgeColor.rgb, 0.95 * inside(abs(d) - 1.25, pixel));
    }

    vec2 q = abs(p - size * 0.5) - size * 0.5 + corner;
    float outside = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - corner;
    float cover = corner > 0.0 ? inside(outside, pixel) : 1.0;
    fragColor = vec4(color, 1.0) * cover * qt_Opacity;
}
