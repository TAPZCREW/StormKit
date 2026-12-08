// StormKit GPU example shader, written in the Slang shading language.
//
// Compile both entry points into a single SPIR-V module:
//     slangc textured_cube.slang -target spirv -profile glsl_450+spirv_1_5 \
//            -fvk-use-entrypoint-name \
//            -o textured_cube.spv
//
// `-fvk-use-entrypoint-name` keeps `vert_main`/`frag_main` as distinct SPIR-V
// entry points. No `-fvk-invert-y`: `math::perspective` already emits the
// Vulkan Y-down negation, flipping again would render upside down.
// The host uploads row-major matrices (stormkit::math stores `mat` row-major in
// memory), so the buffer members are declared `row_major`.

struct VertIn {
    [[vk::location(0)]]
    float3 position;

    [[vk::location(1)]]
    float2 uv;
};

struct VertOut {
    float4 position : SV_Position;

    [[vk::location(0)]]
    float2 uv;
};

struct ViewerData {
    row_major float4x4 proj;
    row_major float4x4 view;
    row_major float4x4 model;
};

[[vk::binding(0, 0)]]
ConstantBuffer<ViewerData, Std140DataLayout> viewer;

[[vk::binding(1, 0)]]
Sampler2D texture_sampler;

[shader("vertex")]
VertOut vert_main(VertIn input) {
    VertOut output;

    output.position = mul(mul(mul(float4(input.position, 1.), viewer.model), viewer.view), viewer.proj);
    output.uv = input.uv;

    return output;
}

struct FragOut {
    [[vk::location(0)]]
    float4 color;
};

[shader("pixel")]
FragOut frag_main(VertOut input) {
    FragOut output;

    output.color = texture_sampler.Sample(input.uv);

    return output;
}
