// StormKit GPU example shader, written in the Slang shading language.
//
// Compile both entry points into a single SPIR-V module:
//     slangc triangle.slang -target spirv -profile glsl_450+spirv_1_5 \
//            -fvk-use-entrypoint-name -o triangle.spv
//
// `-fvk-use-entrypoint-name` keeps `vert_main`/`frag_main` as distinct SPIR-V
// entry points. No `-fvk-invert-y`: the Vulkan framebuffer is Y-down and the
// clip-space positions here already account for it.

struct VertIn {
    uint vertex_id : SV_VertexID;
};

struct VertOut {
    float4 position : SV_Position;

    [[vk::location(0)]]
    float3 color;
};

[shader("vertex")]
VertOut vert_main(VertIn input) {
    VertOut output;

    float2 position = float2(0., 0.);
    float3 color = float3(0., 0., 0.);

    if (input.vertex_id == 0u) {
        position = float2(1., 1.);
        color = float3(1., 0., 0.);
    } else if (input.vertex_id == 1u) {
        position = float2(0., -1.);
        color = float3(0., 0., 1.);
    } else if (input.vertex_id == 2u) {
        position = float2(-1., 1.);
        color = float3(0., 1., 0.);
    }

    output.position = float4(position, 0., 1.);
    output.color = color;

    return output;
}

struct FragOut {
    [[vk::location(0)]]
    float4 color;
};

[shader("pixel")]
FragOut frag_main(VertOut input) {
    FragOut output;

    output.color = float4(input.color, 1.);

    return output;
}
