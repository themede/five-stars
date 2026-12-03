// =============================================================================
//  png_decode.cpp - proves the PNG decoder against a decoder nobody here wrote.
//
//  A decoder can only really be tested against an independent one. This writes
//  the decoded RGBA out raw; the accompanying PowerShell in docs/README.md
//  decodes the same files with System.Drawing and compares pixel for pixel. A
//  self-consistent test would happily agree with its own inflate bug.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /O2 tests\png_decode.cpp src\render\Png.cpp
//       /Fobuild\tobj\ /Fe:build\png_decode.exe
//  Run from the project root:
//    build\png_decode.exe assets\asphalt031\*.png
// =============================================================================
#include "../src/render/Png.h"
#include <fstream>
#include <vector>
#include <cstdio>
#include <string>
#include <vector>

using namespace pm;

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("usage: png_decode <file.png> [more.png ...]\n");
        return 2;
    }

    int failed = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string path = argv[i];
        PngImage img;
        std::string err;
        std::vector<uint8_t> raw;
        {
            std::ifstream in(path, std::ios::binary | std::ios::ate);
            if (in) { const std::streamsize n = in.tellg(); in.seekg(0); raw.resize((size_t)n); in.read((char*)raw.data(), n); }
        }
        // decodeImage, not loadPng: the point of this test is now both formats,
        // chosen by their magic bytes exactly as a .glb forces us to.
        if (raw.empty() || !decodeImage(raw.data(), raw.size(), img, err)) {
            printf("FAILED %s: %s\n", path.c_str(), err.c_str());
            ++failed;
            continue;
        }

        // A cheap fingerprint, so a mismatch against the reference can be
        // spotted without diffing sixteen megabytes by eye.
        uint64_t sum = 0;
        uint32_t fnv = 2166136261u;
        for (uint8_t b : img.rgba) {
            sum += b;
            fnv = (fnv ^ b) * 16777619u;
        }
        const double mean = (double)sum / (double)img.rgba.size();

        printf("%-56s %4dx%-4d src %d ch %2d bit%s  mean %6.2f  fnv %08x\n",
               path.c_str(), img.width, img.height,
               img.srcChannels, img.srcBits, img.hasAlpha ? " +a" : "   ",
               mean, fnv);

        // The raw dump the reference is compared against.
        const std::string out = path + ".rgba";
        FILE* f = nullptr;
        if (fopen_s(&f, out.c_str(), "wb") == 0 && f) {
            fwrite(img.rgba.data(), 1, img.rgba.size(), f);
            fclose(f);
        } else {
            printf("  (could not write %s)\n", out.c_str());
            ++failed;
        }
    }
    return failed == 0 ? 0 : 1;
}
