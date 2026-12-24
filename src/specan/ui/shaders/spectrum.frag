#version 440

const int TRACES = 4;
const int LIVE = 0;

const float DB_PER_ROW = 1.0;

layout(location = 0) in vec2 position;
layout(location = 0) out vec4 fragment;

layout(std140, binding = 1) uniform Spectrum {
    vec4 background;
    vec4 colors[TRACES]; // an alpha of zero hides the trace
    vec2 size;           // in pixels
    float bottom_db;
    float top_db;
    float line_width;
    float fill;
    int columns;
    int density_columns; // zero hides it
};

// One row per trace with the level of each column.
layout(binding = 2) uniform sampler2D levels;

// How often each level occurs in each column. The first row is full scale.
layout(binding = 3) uniform sampler2D density;
layout(binding = 4) uniform sampler2D palette;

float height_of(int column, int trace) {
    float level = texelFetch(levels, ivec2(clamp(column, 0, columns - 1), trace), 0).r;
    return (level - bottom_db) / (top_db - bottom_db) * size.y;
}

vec3 paint_density(vec3 below) {
    int column = clamp(int(position.x * float(density_columns)), 0, density_columns - 1);
    int row = int(floor(-mix(bottom_db, top_db, position.y) / DB_PER_ROW));
    if (row < 0 || row >= textureSize(density, 0).y) {
        return below;
    }
    float shade = texelFetch(density, ivec2(column, row), 0).r;
    float palette_size = float(textureSize(palette, 0).x);
    float texel = (shade * (palette_size - 1.0) + 0.5) / palette_size;
    return mix(below, texture(palette, vec2(texel, 0.5)).rgb, smoothstep(0.0, 0.25, shade));
}

void main() {
    int column = clamp(int(position.x * float(columns)), 0, columns - 1);
    float y = position.y * size.y;
    vec3 color = background.rgb;
    if (density_columns > 0) {
        color = paint_density(color);
    }

    for (int trace = TRACES - 1; trace >= 0; --trace) {
        if (colors[trace].a == 0.0) {
            continue;
        }
        // The line runs halfway to the neighbors, where their columns take over.
        float middle = height_of(column, trace);
        float left = 0.5 * (middle + height_of(column - 1, trace));
        float right = 0.5 * (middle + height_of(column + 1, trace));
        float low = min(middle, min(left, right));
        float high = max(middle, max(left, right));

        if (trace == LIVE && y < middle && density_columns == 0) {
            color = mix(color, colors[trace].rgb, fill * y / middle);
        }
        float distance = max(max(low - y, y - high), 0.0);
        float coverage = clamp(0.5 * (line_width + 1.0) - distance, 0.0, 1.0);
        color = mix(color, colors[trace].rgb, colors[trace].a * coverage);
    }
    fragment = vec4(color, 1.0);
}
