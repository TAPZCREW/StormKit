// StormKit entities example shader, written in the Slang shading language.
//
// Compile both entry points into a single SPIR-V module:
//     slangc gameoflife.slang -target spirv -profile glsl_450+spirv_1_5 \
//            -fvk-use-entrypoint-name -o gameoflife.spv
//
// `-fvk-use-entrypoint-name` keeps `vert_main`/`frag_main` as distinct SPIR-V
// entry points. No `-fvk-invert-y`: the Vulkan framebuffer is Y-down and the
// clip-space positions here already account for it, so the board rows map
// top-down without flipping the sampled coordinates. The board size is
// hardcoded to 100 to match `board_size` in main.cpp.

struct VertOut {
    float4 position : SV_Position;

    [[vk::location(0)]]
    float2 uv;
};

[shader("vertex")]
VertOut vert_main(uint vertex_id : SV_VertexID) {
    VertOut output;

    float2 position = float2(-1., -1.);
    float2 uv = float2(0., 0.);

    if (vertex_id == 1u) {
        position = float2(3., -1.);
        uv = float2(2., 0.);
    } else if (vertex_id == 2u) {
        position = float2(-1., 3.);
        uv = float2(0., 2.);
    }

    output.position = float4(position, 0., 1.);
    output.uv = uv;

    return output;
}

struct FragOut {
    [[vk::location(0)]]
    float4 color;
};

[[vk::binding(0, 0)]]
StructuredBuffer<uint> board;

[shader("pixel")]
FragOut frag_main(VertOut input) {
    FragOut output;

    uint2 cell = uint2(clamp(input.uv * 100., 0., 99.));
    output.color = float4(board[cell.y * 100 + cell.x].xxx, 1.);

    return output;
}
