// gpu_vk.hlsl - compute shaders for tests/gpu_vk.cpp. Compiled to SPIR-V:
//   dxc -T cs_6_0 -E hashFill  -spirv -fspv-target-env=vulkan1.3 tests\gpu_vk.hlsl -Fo build\gpu_vk_hash.spv
//   dxc -T cs_6_0 -E noiseImage -spirv -fspv-target-env=vulkan1.3 tests\gpu_vk.hlsl -Fo build\gpu_vk_noise.spv

struct Push { uint count; uint width; float scale; float pad; };
[[vk::push_constant]] Push pc;

// The forge's integer hash (forge/core/noise.h), bit for bit.
uint hsh(int x, int y, int z) {
    uint h = (uint)x * 374761393u + (uint)y * 668265263u + (uint)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; return h ^ (h >> 13);
}

[[vk::binding(0)]] RWStructuredBuffer<uint> outHash;
[numthreads(256, 1, 1)]
void hashFill(uint3 id : SV_DispatchThreadID) {
    if (id.x >= pc.count) return;
    int i = (int)id.x;
    outHash[id.x] = hsh(i % 1021, i / 1021, i * 7 - 3);
}

// The forge's gradient noise on a 2D slice, written to an RGBA32F image:
// r noise, g its hash lattice id, b u, a 1.
float fade(float t) { return t*t*t*(t*(t*6-15)+10); }
float grad(int x, int y, int z, int i, int j, int k, float fx, float fy, float fz) {
    uint h = hsh(x+i, y+j, z+k) & 15;
    float dx = fx - i, dy = fy - j, dz = fz - k;
    float a = h < 8 ? dx : dy, b = h < 4 ? dy : ((h == 12 || h == 14) ? dx : dz);
    return ((h & 1) ? -a : a) + ((h & 2) ? -b : b);
}
float noise3(float3 p) {
    int x = (int)floor(p.x), y = (int)floor(p.y), z = (int)floor(p.z);
    float fx = p.x - x, fy = p.y - y, fz = p.z - z, u = fade(fx), v = fade(fy), w = fade(fz);
    float x00 = lerp(grad(x,y,z,0,0,0,fx,fy,fz), grad(x,y,z,1,0,0,fx,fy,fz), u), x10 = lerp(grad(x,y,z,0,1,0,fx,fy,fz), grad(x,y,z,1,1,0,fx,fy,fz), u);
    float x01 = lerp(grad(x,y,z,0,0,1,fx,fy,fz), grad(x,y,z,1,0,1,fx,fy,fz), u), x11 = lerp(grad(x,y,z,0,1,1,fx,fy,fz), grad(x,y,z,1,1,1,fx,fy,fz), u);
    return lerp(lerp(x00, x10, v), lerp(x01, x11, v), w);
}
[[vk::binding(0)]] RWTexture2D<float4> outImage;
[numthreads(16, 16, 1)]
void noiseImage(uint3 id : SV_DispatchThreadID) {
    if (id.x >= pc.width || id.y >= pc.width) return;
    float3 p = float3(id.x, id.y, 0.5) * pc.scale;
    outImage[id.xy] = float4(noise3(p), 0, (float)id.x / pc.width, 1);
}
