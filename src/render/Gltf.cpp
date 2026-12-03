#include "Gltf.h"
#include "Json.h"
#include <fstream>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace pm {

size_t GltfModel::triangleCount() const {
    size_t n = 0;
    for (const GltfPart& p : parts) n += p.idx.size() / 3;
    return n;
}
size_t GltfModel::vertexCount() const {
    size_t n = 0;
    for (const GltfPart& p : parts) n += p.verts.size();
    return n;
}

// ---------------------------------------------------------------------------
static bool readWholeFile(const std::string& path, std::vector<unsigned char>& out) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    const std::streamsize n = f.tellg();
    if (n < 0) return false;
    f.seekg(0, std::ios::beg);
    out.resize((size_t)n);
    if (n > 0 && !f.read((char*)out.data(), n)) return false;
    return true;
}

static std::string directoryOf(const std::string& path) {
    const size_t slash = path.find_last_of("/\\");
    return (slash == std::string::npos) ? std::string() : path.substr(0, slash + 1);
}

// A URI in a glTF is percent encoded, so a file called "red car.bin" arrives as
// "red%20car.bin" and will not open.
static std::string uriDecode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            auto hex = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            const int hi = hex(s[i + 1]), lo = hex(s[i + 2]);
            if (hi >= 0 && lo >= 0) { out.push_back((char)(hi * 16 + lo)); i += 2; continue; }
        }
        out.push_back(s[i]);
    }
    return out;
}

// ---------------------------------------------------------------------------
namespace {

struct Accessor {
    int bufferView = -1;
    size_t byteOffset = 0;
    int componentType = 0;
    size_t count = 0;
    int components = 0;     // 1 for SCALAR, 2 VEC2, 3 VEC3, 4 VEC4
    bool normalized = false;
};

struct BufferView {
    int buffer = 0;
    size_t byteOffset = 0;
    size_t byteLength = 0;
    size_t byteStride = 0;   // 0 means tightly packed
};

int componentSize(int componentType) {
    switch (componentType) {
        case 5120: case 5121: return 1;   // BYTE, UNSIGNED_BYTE
        case 5122: case 5123: return 2;   // SHORT, UNSIGNED_SHORT
        case 5125: case 5126: return 4;   // UNSIGNED_INT, FLOAT
        default: return 0;
    }
}

int typeComponents(const std::string& t) {
    if (t == "SCALAR") return 1;
    if (t == "VEC2")   return 2;
    if (t == "VEC3")   return 3;
    if (t == "VEC4")   return 4;
    if (t == "MAT4")   return 16;
    return 0;
}

Vec3 sampleNearest(const PngImage& img, float u, float v) {
    if (img.empty() || img.width <= 0 || img.height <= 0) return Vec3(1, 1, 1);
    u -= std::floor(u);
    v -= std::floor(v);
    int x = (int)(u * (float)img.width);
    int y = (int)(v * (float)img.height);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= img.width) x = img.width - 1;
    if (y >= img.height) y = img.height - 1;
    const uint8_t* p = &img.rgba[((size_t)y * (size_t)img.width + (size_t)x) * 4];
    return Vec3((float)p[0] / 255.0f, (float)p[1] / 255.0f, (float)p[2] / 255.0f);
}

struct Loader {
    Json root;
    std::vector<std::vector<unsigned char>> buffers;
    std::vector<BufferView> views;
    std::vector<Accessor>   accessors;
    std::string err;
    std::string dir;
    mutable std::vector<PngImage> imageCache;
    mutable std::vector<uint8_t>  imageState;   // 0 unseen, 1 ok, 2 fail

    bool getImage(int index, PngImage& out) const {
        out = PngImage();
        if (index < 0) return false;
        if (imageState.size() <= (size_t)index) {
            imageState.resize((size_t)index + 1, 0);
            imageCache.resize((size_t)index + 1);
        }
        if (imageState[(size_t)index] == 1) { out = imageCache[(size_t)index]; return !out.empty(); }
        if (imageState[(size_t)index] == 2) return false;

        const Json& img = root["images"][(size_t)index];
        std::vector<unsigned char> bytes;
        if (img.has("uri")) {
            const std::string uri = img["uri"].asString();
            const size_t comma = uri.find(',');
            if (uri.compare(0, 5, "data:") == 0 && comma != std::string::npos)
                base64Decode(uri.c_str() + comma + 1, uri.size() - comma - 1, bytes);
            else
                readWholeFile(dir + uriDecode(uri), bytes);
        } else if (img.has("bufferView")) {
            const int bv = img["bufferView"].asInt(-1);
            if (bv >= 0 && (size_t)bv < views.size()) {
                const BufferView& v = views[(size_t)bv];
                if (v.buffer >= 0 && (size_t)v.buffer < buffers.size()) {
                    const std::vector<unsigned char>& buf = buffers[v.buffer];
                    if (v.byteOffset + v.byteLength <= buf.size())
                        bytes.assign(buf.begin() + (ptrdiff_t)v.byteOffset,
                                     buf.begin() + (ptrdiff_t)(v.byteOffset + v.byteLength));
                }
            }
        }
        std::string ignored;
        if (bytes.empty() || !decodeImage(bytes.data(), bytes.size(), out, ignored) || out.empty()) {
            imageState[(size_t)index] = 2;
            return false;
        }
        imageCache[(size_t)index] = out;
        imageState[(size_t)index] = 1;
        return true;
    }

    bool readAccessor(int index, std::vector<float>& out, int& componentsOut) const {
        out.clear();
        componentsOut = 0;
        if (index < 0 || (size_t)index >= accessors.size()) return false;
        const Accessor& a = accessors[index];
        if (a.bufferView < 0 || (size_t)a.bufferView >= views.size()) return false;

        const BufferView& v = views[a.bufferView];
        if (v.buffer < 0 || (size_t)v.buffer >= buffers.size()) return false;
        const std::vector<unsigned char>& buf = buffers[v.buffer];

        const int csize = componentSize(a.componentType);
        if (csize == 0 || a.components == 0) return false;

        const size_t elemSize = (size_t)csize * (size_t)a.components;
        const size_t stride = v.byteStride ? v.byteStride : elemSize;
        const size_t base = v.byteOffset + a.byteOffset;

        // Bounds are checked once here rather than per element: a truncated
        // buffer is the most common way a hand written glTF goes wrong.
        if (a.count > 0 && base + stride * (a.count - 1) + elemSize > buf.size()) return false;

        componentsOut = a.components;
        out.resize(a.count * (size_t)a.components);

        for (size_t i = 0; i < a.count; ++i) {
            const unsigned char* p = buf.data() + base + stride * i;
            for (int c = 0; c < a.components; ++c) {
                const unsigned char* q = p + (size_t)c * csize;
                float value = 0.0f;
                switch (a.componentType) {
                    case 5126: { float f; memcpy(&f, q, 4); value = f; break; }
                    case 5125: { uint32_t u; memcpy(&u, q, 4); value = (float)u; break; }
                    case 5123: { uint16_t u; memcpy(&u, q, 2);
                                 value = a.normalized ? (float)u / 65535.0f : (float)u; break; }
                    case 5122: { int16_t s; memcpy(&s, q, 2);
                                 value = a.normalized ? std::max((float)s / 32767.0f, -1.0f) : (float)s; break; }
                    case 5121: { uint8_t u = *q;
                                 value = a.normalized ? (float)u / 255.0f : (float)u; break; }
                    case 5120: { int8_t s = (int8_t)*q;
                                 value = a.normalized ? std::max((float)s / 127.0f, -1.0f) : (float)s; break; }
                    default: return false;
                }
                out[i * (size_t)a.components + (size_t)c] = value;
            }
        }
        return true;
    }
};

// glTF stores node matrices column major for column vector maths. This engine
// is row major for row vector maths, which is the transpose - get it wrong and
// every translation ends up in the wrong place while rotations still look fine,
// which is a genuinely confusing way to fail.
Mat4 matrixFromArray(const Json& arr) {
    Mat4 m;
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            m.m[c][r] = arr[(size_t)(c * 4 + r)].asFloat(r == c ? 1.0f : 0.0f);
    return m;
}

Mat4 matrixFromTRS(const Json& node) {
    Vec3 t(0, 0, 0), s(1, 1, 1);
    Quat q(0, 0, 0, 1);
    if (node.has("translation")) {
        const Json& a = node["translation"];
        t = Vec3(a[(size_t)0].asFloat(), a[(size_t)1].asFloat(), a[(size_t)2].asFloat());
    }
    if (node.has("rotation")) {
        const Json& a = node["rotation"];
        q = Quat(a[(size_t)0].asFloat(), a[(size_t)1].asFloat(),
                 a[(size_t)2].asFloat(), a[(size_t)3].asFloat(1.0f));
        q = normalize(q);
    }
    if (node.has("scale")) {
        const Json& a = node["scale"];
        s = Vec3(a[(size_t)0].asFloat(1.0f), a[(size_t)1].asFloat(1.0f), a[(size_t)2].asFloat(1.0f));
    }
    return matScale(s) * matFromQuatPos(q, t);
}

// transformPoint for points comes from Math.h; directions need the same matrix
// without the translation row.
Vec3 transformDirection(const Mat4& m, const Vec3& d) {
    return Vec3(d.x * m.m[0][0] + d.y * m.m[1][0] + d.z * m.m[2][0],
                d.x * m.m[0][1] + d.y * m.m[1][1] + d.z * m.m[2][1],
                d.x * m.m[0][2] + d.y * m.m[1][2] + d.z * m.m[2][2]);
}

} // namespace

// ---------------------------------------------------------------------------
static void buildPrimitive(const Loader& ld, const Json& prim, const Mat4& world,
                           const std::string& name, GltfModel& out) {
    // Only triangles. Points and lines have no place in a lit scene, and strips
    // and fans are rare enough in exported glTF to not be worth the code.
    if (prim.has("mode") && prim["mode"].asInt(4) != 4) return;

    const Json& attrs = prim["attributes"];
    if (!attrs.has("POSITION")) return;

    std::vector<float> pos, nrm, uv, tan;
    int cpos = 0, cnrm = 0, cuv = 0, ctan = 0;
    if (!ld.readAccessor(attrs["POSITION"].asInt(-1), pos, cpos) || cpos != 3) return;

    const size_t vcount = pos.size() / 3;
    if (vcount == 0) return;

    if (attrs.has("NORMAL"))     ld.readAccessor(attrs["NORMAL"].asInt(-1), nrm, cnrm);
    if (attrs.has("TEXCOORD_0")) ld.readAccessor(attrs["TEXCOORD_0"].asInt(-1), uv, cuv);
    if (attrs.has("TANGENT"))    ld.readAccessor(attrs["TANGENT"].asInt(-1), tan, ctan);

    // ---- material ----
    GltfPart part;
    part.name = name;
    Vec3 baseColor(1, 1, 1);
    if (prim.has("material")) {
        const int mi = prim["material"].asInt(-1);
        const Json& mat = ld.root["materials"][(size_t)mi];
        const Json& pbr = mat["pbrMetallicRoughness"];
        if (pbr.has("baseColorFactor")) {
            const Json& c = pbr["baseColorFactor"];
            baseColor = Vec3(c[(size_t)0].asFloat(1.0f), c[(size_t)1].asFloat(1.0f),
                             c[(size_t)2].asFloat(1.0f));
        }
        part.material.roughness = pbr.has("roughnessFactor") ? pbr["roughnessFactor"].asFloat(1.0f) : 1.0f;
        part.material.metallic  = pbr.has("metallicFactor")  ? pbr["metallicFactor"].asFloat(1.0f)  : 1.0f;
        part.material.detail = Detail::Concrete;
        part.material.detailStrength = 0.0f;   // an imported mesh brings its own form
    }

    part.verts.resize(vcount);
    for (size_t i = 0; i < vcount; ++i) {
        SimpleVertex& v = part.verts[i];
        // Right handed to left handed: negate Z here, reverse the winding below.
        Vec3 p(pos[i * 3 + 0], pos[i * 3 + 1], -pos[i * 3 + 2]);
        v.pos = transformPoint(world, p);

        if (cnrm == 3 && nrm.size() >= (i + 1) * 3) {
            Vec3 n(nrm[i * 3 + 0], nrm[i * 3 + 1], -nrm[i * 3 + 2]);
            v.nrm = normalizeSafe(transformDirection(world, n), Vec3(0, 1, 0));
        } else {
            v.nrm = Vec3(0, 1, 0);          // replaced by the face normals below
        }

        if (cuv == 2 && uv.size() >= (i + 1) * 2) {
            v.uv[0] = uv[i * 2 + 0];
            v.uv[1] = uv[i * 2 + 1];
        }

        Vec3 t(1, 0, 0);
        float handed = 1.0f;
        if (ctan == 4 && tan.size() >= (i + 1) * 4) {
            t = Vec3(tan[i * 4 + 0], tan[i * 4 + 1], -tan[i * 4 + 2]);
            // The handedness flips with the coordinate system along with Z.
            handed = -tan[i * 4 + 3];
            t = normalizeSafe(transformDirection(world, t), Vec3(1, 0, 0));
        } else {
            // Any perpendicular will do when the file brought none: without a
            // normal map to orient, only its existence matters.
            const Vec3 up = (std::fabs(v.nrm.y) > 0.95f) ? Vec3(0, 0, 1) : Vec3(0, 1, 0);
            t = normalizeSafe(cross(up, v.nrm), Vec3(1, 0, 0));
        }
        v.tan[0] = (int8_t)clampf(t.x * 127.0f, -127.0f, 127.0f);
        v.tan[1] = (int8_t)clampf(t.y * 127.0f, -127.0f, 127.0f);
        v.tan[2] = (int8_t)clampf(t.z * 127.0f, -127.0f, 127.0f);
        v.tan[3] = (int8_t)(handed < 0.0f ? -127 : 127);

        v.col = baseColor;
    }

    // ---- indices ----
    if (prim.has("indices")) {
        std::vector<float> ind;
        int cind = 0;
        if (!ld.readAccessor(prim["indices"].asInt(-1), ind, cind) || cind != 1) return;
        part.idx.resize(ind.size());
        for (size_t i = 0; i < ind.size(); ++i) part.idx[i] = (uint32_t)ind[i];
    } else {
        part.idx.resize(vcount);
        for (size_t i = 0; i < vcount; ++i) part.idx[i] = (uint32_t)i;
    }
    if (part.idx.size() < 3) return;
    part.idx.resize(part.idx.size() / 3 * 3);

    // Reverse the winding to match the negated Z.
    for (size_t i = 0; i + 2 < part.idx.size(); i += 3)
        std::swap(part.idx[i + 1], part.idx[i + 2]);

    // Drop any triangle that indexes past the end rather than trusting the file.
    for (size_t i = 0; i + 2 < part.idx.size(); ) {
        if (part.idx[i] >= vcount || part.idx[i + 1] >= vcount || part.idx[i + 2] >= vcount)
            part.idx.erase(part.idx.begin() + i, part.idx.begin() + i + 3);
        else
            i += 3;
    }
    if (part.idx.empty()) return;

    // No normals in the file: derive them, area weighted, which is what makes a
    // shared vertex on a curved surface come out smooth.
    if (cnrm != 3) {
        std::vector<Vec3> acc(vcount, Vec3(0, 0, 0));
        for (size_t i = 0; i + 2 < part.idx.size(); i += 3) {
            const Vec3& a = part.verts[part.idx[i]].pos;
            const Vec3& b = part.verts[part.idx[i + 1]].pos;
            const Vec3& c = part.verts[part.idx[i + 2]].pos;
            const Vec3 n = cross(b - a, c - a);
            acc[part.idx[i]] += n; acc[part.idx[i + 1]] += n; acc[part.idx[i + 2]] += n;
        }
        for (size_t i = 0; i < vcount; ++i)
            part.verts[i].nrm = normalizeSafe(acc[i], Vec3(0, 1, 0));
    }

    // Kenney and most game props paint with a small atlas, not a vertex
    // colour. Sample it now so a static mesh can live on the same vertex
    // colour the rest of the renderer already draws.
    if (prim.has("material")) {
        const int mi = prim["material"].asInt(-1);
        const Json& mat = ld.root["materials"][(size_t)mi];
        const Json& pbr = mat["pbrMetallicRoughness"];
        if (pbr.has("baseColorTexture")) {
            const int ti = pbr["baseColorTexture"]["index"].asInt(-1);
            if (ti >= 0) {
                const int si = ld.root["textures"][(size_t)ti]["source"].asInt(-1);
                PngImage img;
                if (ld.getImage(si, img)) {
                    for (SimpleVertex& v : part.verts) {
                        const Vec3 texel = sampleNearest(img, v.uv[0], v.uv[1]);
                        v.col = Vec3(v.col.x * texel.x, v.col.y * texel.y, v.col.z * texel.z);
                    }
                }
            }
        }
    }

    for (const SimpleVertex& v : part.verts) {
        out.boundsMin = Vec3(std::min(out.boundsMin.x, v.pos.x),
                             std::min(out.boundsMin.y, v.pos.y),
                             std::min(out.boundsMin.z, v.pos.z));
        out.boundsMax = Vec3(std::max(out.boundsMax.x, v.pos.x),
                             std::max(out.boundsMax.y, v.pos.y),
                             std::max(out.boundsMax.z, v.pos.z));
    }
    out.parts.push_back(std::move(part));
}

static void walkNode(const Loader& ld, int nodeIndex, const Mat4& parent,
                     GltfModel& out, int depth) {
    if (depth > 64) return;
    const Json& node = ld.root["nodes"][(size_t)nodeIndex];
    if (node.isNull()) return;

    const Mat4 local = node.has("matrix") ? matrixFromArray(node["matrix"]) : matrixFromTRS(node);
    const Mat4 world = local * parent;

    if (node.has("mesh")) {
        const int mi = node["mesh"].asInt(-1);
        const Json& mesh = ld.root["meshes"][(size_t)mi];
        const std::string name = mesh["name"].asString(node["name"].asString("mesh"));
        const Json& prims = mesh["primitives"];
        for (size_t i = 0; i < prims.size(); ++i)
            buildPrimitive(ld, prims[i], world, name, out);
    }

    const Json& kids = node["children"];
    for (size_t i = 0; i < kids.size(); ++i)
        walkNode(ld, kids[i].asInt(-1), world, out, depth + 1);
}

// ---------------------------------------------------------------------------
// Opening a glTF - the file, the .glb chunking, the buffers, the views and
// the accessors - is the same work whether what follows is a prop or a
// character, so both loaders start here.
static bool openGltfDocument(const std::string& path, Loader& ld,
                             std::vector<unsigned char>& glbBin, std::string& error) {
    std::vector<unsigned char> file;
    if (!readWholeFile(path, file)) { error = "cannot open " + path; return false; }
    ld.dir = directoryOf(path);


    // ---- .glb: a 12 byte header then length/type chunks ----
    if (file.size() >= 12 && memcmp(file.data(), "glTF", 4) == 0) {
        size_t off = 12;
        std::string json;
        while (off + 8 <= file.size()) {
            uint32_t len = 0, kind = 0;
            memcpy(&len, file.data() + off, 4);
            memcpy(&kind, file.data() + off + 4, 4);
            off += 8;
            if (off + len > file.size()) { error = "glb chunk runs past the end"; return false; }
            if (kind == 0x4E4F534Au)      json.assign((const char*)file.data() + off, len);
            else if (kind == 0x004E4942u) glbBin.assign(file.data() + off, file.data() + off + len);
            off += len;
            off = (off + 3) & ~size_t(3);
        }
        if (json.empty()) { error = "glb has no JSON chunk"; return false; }
        ld.root = Json::parse(json);
    } else {
        ld.root = Json::parse((const char*)file.data(), file.size());
    }

    if (!ld.root.isObject()) { error = "not valid glTF JSON"; return false; }

    // ---- buffers ----
    const std::string dir = directoryOf(path);
    const Json& bufs = ld.root["buffers"];
    ld.buffers.resize(bufs.size());
    for (size_t i = 0; i < bufs.size(); ++i) {
        const std::string uri = bufs[i]["uri"].asString();
        if (uri.empty()) {
            // No URI means the binary chunk of a .glb, which is always buffer 0.
            if (i == 0 && !glbBin.empty()) { ld.buffers[i] = glbBin; continue; }
            error = "buffer has no uri and there is no glb chunk"; return false;
        }
        const size_t comma = uri.find(',');
        if (uri.compare(0, 5, "data:") == 0 && comma != std::string::npos) {
            if (!base64Decode(uri.c_str() + comma + 1, uri.size() - comma - 1, ld.buffers[i])) {
                error = "bad base64 in embedded buffer"; return false;
            }
        } else if (!readWholeFile(dir + uriDecode(uri), ld.buffers[i])) {
            error = "cannot open buffer " + uri; return false;
        }
    }

    // ---- buffer views and accessors ----
    const Json& jviews = ld.root["bufferViews"];
    ld.views.resize(jviews.size());
    for (size_t i = 0; i < jviews.size(); ++i) {
        ld.views[i].buffer     = jviews[i]["buffer"].asInt(0);
        ld.views[i].byteOffset = jviews[i]["byteOffset"].asSize(0);
        ld.views[i].byteLength = jviews[i]["byteLength"].asSize(0);
        ld.views[i].byteStride = jviews[i]["byteStride"].asSize(0);
    }

    const Json& jacc = ld.root["accessors"];
    ld.accessors.resize(jacc.size());
    for (size_t i = 0; i < jacc.size(); ++i) {
        ld.accessors[i].bufferView    = jacc[i]["bufferView"].asInt(-1);
        ld.accessors[i].byteOffset    = jacc[i]["byteOffset"].asSize(0);
        ld.accessors[i].componentType = jacc[i]["componentType"].asInt(0);
        ld.accessors[i].count         = jacc[i]["count"].asSize(0);
        ld.accessors[i].components    = typeComponents(jacc[i]["type"].asString());
        ld.accessors[i].normalized    = jacc[i]["normalized"].asBool(false);
    }

    return true;
}

bool loadGltf(const std::string& path, GltfModel& out, std::string& error) {
    out = GltfModel();
    error.clear();

    Loader ld;
    std::vector<unsigned char> glbBin;
    if (!openGltfDocument(path, ld, glbBin, error)) return false;

    out.boundsMin = Vec3( 1e9f,  1e9f,  1e9f);
    out.boundsMax = Vec3(-1e9f, -1e9f, -1e9f);

    // ---- walk the default scene, or every mesh if there is no scene ----
    const int sceneIndex = ld.root["scene"].asInt(0);
    const Json& scene = ld.root["scenes"][(size_t)sceneIndex];
    if (scene.isObject() && scene["nodes"].size() > 0) {
        const Json& roots = scene["nodes"];
        for (size_t i = 0; i < roots.size(); ++i)
            walkNode(ld, roots[i].asInt(-1), Mat4::identity(), out, 0);
    } else {
        const Json& meshes = ld.root["meshes"];
        for (size_t m = 0; m < meshes.size(); ++m) {
            const Json& prims = meshes[m]["primitives"];
            const std::string name = meshes[m]["name"].asString("mesh");
            for (size_t i = 0; i < prims.size(); ++i)
                buildPrimitive(ld, prims[i], Mat4::identity(), name, out);
        }
    }

    if (out.parts.empty()) {
        out.boundsMin = out.boundsMax = Vec3(0, 0, 0);
        error = "no triangle geometry found";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
bool saveGltf(const std::string& path, const std::vector<SimpleVertex>& verts,
              const std::vector<uint32_t>& idx, std::string& error) {
    error.clear();
    if (verts.empty() || idx.size() < 3) { error = "nothing to write"; return false; }

    const std::string binName = [&]{
        const size_t slash = path.find_last_of("/\\");
        const std::string file = (slash == std::string::npos) ? path : path.substr(slash + 1);
        const size_t dot = file.find_last_of('.');
        return (dot == std::string::npos ? file : file.substr(0, dot)) + ".bin";
    }();

    // positions, then normals, then indices - each tightly packed.
    std::vector<unsigned char> bin;
    Vec3 mn( 1e9f,  1e9f,  1e9f), mx(-1e9f, -1e9f, -1e9f);
    auto putFloat = [&](float f) {
        unsigned char b[4]; memcpy(b, &f, 4);
        bin.insert(bin.end(), b, b + 4);
    };
    for (const SimpleVertex& v : verts) {
        // Back to right handed on the way out, the mirror of the import.
        putFloat(v.pos.x); putFloat(v.pos.y); putFloat(-v.pos.z);
        mn = Vec3(std::min(mn.x, v.pos.x), std::min(mn.y, v.pos.y), std::min(mn.z, -v.pos.z));
        mx = Vec3(std::max(mx.x, v.pos.x), std::max(mx.y, v.pos.y), std::max(mx.z, -v.pos.z));
    }
    const size_t posBytes = bin.size();
    for (const SimpleVertex& v : verts) { putFloat(v.nrm.x); putFloat(v.nrm.y); putFloat(-v.nrm.z); }
    const size_t nrmBytes = bin.size() - posBytes;

    const size_t idxOffset = bin.size();
    for (size_t i = 0; i + 2 < idx.size(); i += 3) {
        const uint32_t tri[3] = { idx[i], idx[i + 2], idx[i + 1] };   // winding back
        for (int k = 0; k < 3; ++k) {
            unsigned char b[4]; memcpy(b, &tri[k], 4);
            bin.insert(bin.end(), b, b + 4);
        }
    }
    const size_t idxCount = idx.size() / 3 * 3;
    const size_t idxBytes = bin.size() - idxOffset;

    {
        std::ofstream f(directoryOf(path) + binName, std::ios::binary);
        if (!f) { error = "cannot write " + binName; return false; }
        f.write((const char*)bin.data(), (std::streamsize)bin.size());
    }

    char buf[2048];
    snprintf(buf, sizeof(buf),
        "{\"asset\":{\"version\":\"2.0\",\"generator\":\"person\"},"
        "\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
        "\"meshes\":[{\"name\":\"mesh\",\"primitives\":[{\"attributes\":"
        "{\"POSITION\":0,\"NORMAL\":1},\"indices\":2,\"mode\":4}]}],"
        "\"buffers\":[{\"uri\":\"%s\",\"byteLength\":%zu}],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":%zu},"
        "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu},"
        "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\","
        "\"min\":[%.6f,%.6f,%.6f],\"max\":[%.6f,%.6f,%.6f]},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\"},"
        "{\"bufferView\":2,\"componentType\":5125,\"count\":%zu,\"type\":\"SCALAR\"}]}",
        binName.c_str(), bin.size(),
        posBytes, posBytes, nrmBytes, idxOffset, idxBytes,
        verts.size(), mn.x, mn.y, mn.z, mx.x, mx.y, mx.z,
        verts.size(), idxCount);

    std::ofstream f(path);
    if (!f) { error = "cannot write " + path; return false; }
    f << buf;
    return true;
}

bool saveGltf(const std::string& path, const std::vector<GltfPart>& parts,
              std::string& error) {
    error.clear();
    if (parts.empty()) { error = "nothing to write"; return false; }

    const std::string binName = [&]{
        const size_t slash = path.find_last_of("/\\");
        const std::string file = (slash == std::string::npos) ? path : path.substr(slash + 1);
        const size_t dot = file.find_last_of('.');
        return (dot == std::string::npos ? file : file.substr(0, dot)) + ".bin";
    }();

    std::vector<unsigned char> bin;
    auto putFloat = [&](float v) {
        unsigned char b[4]; memcpy(b, &v, 4);
        bin.insert(bin.end(), b, b + 4);
    };
    auto putU32 = [&](uint32_t v) {
        unsigned char b[4]; memcpy(b, &v, 4);
        bin.insert(bin.end(), b, b + 4);
    };

    // Every part gets three views of its own - position, normal, index - rather
    // than one shared buffer with offsets. It is a few more bytes of JSON and it
    // makes the file readable by hand, which for a fixture is worth more than
    // the bytes.
    struct View { size_t offset, length; };
    std::vector<View> views;
    struct Acc { size_t count; Vec3 mn, mx; };
    std::vector<Acc> bounds;

    std::string prims, mats;
    for (size_t p = 0; p < parts.size(); ++p) {
        const GltfPart& gp = parts[p];
        if (gp.verts.empty() || gp.idx.size() < 3) { error = "empty part"; return false; }

        Vec3 mn( 1e9f,  1e9f,  1e9f), mx(-1e9f, -1e9f, -1e9f);
        const size_t posOff = bin.size();
        for (const SimpleVertex& v : gp.verts) {
            // Back to right handed on the way out, the mirror of the import.
            putFloat(v.pos.x); putFloat(v.pos.y); putFloat(-v.pos.z);
            mn = Vec3(std::min(mn.x, v.pos.x), std::min(mn.y, v.pos.y), std::min(mn.z, -v.pos.z));
            mx = Vec3(std::max(mx.x, v.pos.x), std::max(mx.y, v.pos.y), std::max(mx.z, -v.pos.z));
        }
        views.push_back({ posOff, bin.size() - posOff });
        bounds.push_back({ gp.verts.size(), mn, mx });

        const size_t nrmOff = bin.size();
        for (const SimpleVertex& v : gp.verts) { putFloat(v.nrm.x); putFloat(v.nrm.y); putFloat(-v.nrm.z); }
        views.push_back({ nrmOff, bin.size() - nrmOff });

        const size_t idxOff = bin.size();
        for (size_t i = 0; i + 2 < gp.idx.size(); i += 3) {
            putU32(gp.idx[i]); putU32(gp.idx[i + 2]); putU32(gp.idx[i + 1]);   // winding back
        }
        views.push_back({ idxOff, bin.size() - idxOff });

        char b[512];
        snprintf(b, sizeof(b),
            "%s{\"attributes\":{\"POSITION\":%zu,\"NORMAL\":%zu},\"indices\":%zu,"
            "\"material\":%zu,\"mode\":4}",
            p ? "," : "", p * 3, p * 3 + 1, p * 3 + 2, p);
        prims += b;

        const Vec3 c = gp.verts[0].col;
        snprintf(b, sizeof(b),
            "%s{\"name\":\"%s\",\"pbrMetallicRoughness\":{"
            "\"baseColorFactor\":[%.5f,%.5f,%.5f,1.0],"
            "\"metallicFactor\":%.5f,\"roughnessFactor\":%.5f}}",
            p ? "," : "", gp.name.empty() ? "part" : gp.name.c_str(),
            c.x, c.y, c.z, gp.material.metallic, gp.material.roughness);
        mats += b;
    }

    {
        std::ofstream f(directoryOf(path) + binName, std::ios::binary);
        if (!f) { error = "cannot write " + binName; return false; }
        f.write((const char*)bin.data(), (std::streamsize)bin.size());
    }

    std::string views_s, acc_s;
    for (size_t i = 0; i < views.size(); ++i) {
        char b[192];
        snprintf(b, sizeof(b), "%s{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}",
                 i ? "," : "", views[i].offset, views[i].length);
        views_s += b;
    }
    for (size_t p = 0; p < parts.size(); ++p) {
        const Acc& a = bounds[p];
        const size_t tris = parts[p].idx.size() / 3 * 3;
        char b[512];
        snprintf(b, sizeof(b),
            "%s{\"bufferView\":%zu,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\","
            "\"min\":[%.6f,%.6f,%.6f],\"max\":[%.6f,%.6f,%.6f]},"
            "{\"bufferView\":%zu,\"componentType\":5126,\"count\":%zu,\"type\":\"VEC3\"},"
            "{\"bufferView\":%zu,\"componentType\":5125,\"count\":%zu,\"type\":\"SCALAR\"}",
            p ? "," : "", p * 3, a.count, a.mn.x, a.mn.y, a.mn.z, a.mx.x, a.mx.y, a.mx.z,
            p * 3 + 1, a.count, p * 3 + 2, tris);
        acc_s += b;
    }

    std::ofstream f(path);
    if (!f) { error = "cannot write " + path; return false; }
    f << "{\"asset\":{\"version\":\"2.0\",\"generator\":\"person\"},"
      << "\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
      << "\"meshes\":[{\"name\":\"mesh\",\"primitives\":[" << prims << "]}],"
      << "\"materials\":[" << mats << "],"
      << "\"buffers\":[{\"uri\":\"" << binName << "\",\"byteLength\":" << bin.size() << "}],"
      << "\"bufferViews\":[" << views_s << "],"
      << "\"accessors\":[" << acc_s << "]}";
    return true;
}


// ---------------------------------------------------------------------------
namespace {

// Right handed to left handed for a TRANSFORM, as opposed to for a point. The
// conversion for a point is "negate z"; for a matrix it is conjugation by the
// same reflection, S * M * S with S = diag(1,1,-1), which works out as negating
// exactly those entries with one index equal to 2. Doing the points and
// forgetting the matrices gives a model that is posed correctly and mirrored,
// which reads as an animation bug and is not one.
Mat4 flipHandedness(const Mat4& m) {
    Mat4 r = m;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            if ((i == 2) != (j == 2)) r.m[i][j] = -m.m[i][j];
    return r;
}

// A general affine inverse. Math.h only has the rigid one, and a glTF node is
// perfectly entitled to carry a scale.
Mat4 invertAffine(const Mat4& m) {
    const float a = m.m[0][0], b = m.m[0][1], c = m.m[0][2];
    const float d = m.m[1][0], e = m.m[1][1], f = m.m[1][2];
    const float g = m.m[2][0], h = m.m[2][1], i = m.m[2][2];

    const float A =  (e * i - f * h);
    const float B = -(d * i - f * g);
    const float C =  (d * h - e * g);
    float det = a * A + b * B + c * C;
    if (std::fabs(det) < 1e-12f) det = (det < 0.0f) ? -1e-12f : 1e-12f;
    const float inv = 1.0f / det;

    Mat4 r;
    r.m[0][0] = A * inv;
    r.m[0][1] = -(b * i - c * h) * inv;
    r.m[0][2] =  (b * f - c * e) * inv;
    r.m[0][3] = 0.0f;
    r.m[1][0] = B * inv;
    r.m[1][1] =  (a * i - c * g) * inv;
    r.m[1][2] = -(a * f - c * d) * inv;
    r.m[1][3] = 0.0f;
    r.m[2][0] = C * inv;
    r.m[2][1] = -(a * h - b * g) * inv;
    r.m[2][2] =  (a * e - b * d) * inv;
    r.m[2][3] = 0.0f;

    // Row vector convention, so the translation lives in row 3 and is undone by
    // pushing it through the inverted basis.
    const Vec3 t(m.m[3][0], m.m[3][1], m.m[3][2]);
    r.m[3][0] = -(t.x * r.m[0][0] + t.y * r.m[1][0] + t.z * r.m[2][0]);
    r.m[3][1] = -(t.x * r.m[0][1] + t.y * r.m[1][1] + t.z * r.m[2][1]);
    r.m[3][2] = -(t.x * r.m[0][2] + t.y * r.m[1][2] + t.z * r.m[2][2]);
    r.m[3][3] = 1.0f;
    return r;
}

Mat4 nodeLocal(const Json& node) {
    if (node.has("matrix")) return matrixFromArray(node["matrix"]);
    return matrixFromTRS(node);
}

} // namespace

bool loadGltfSkinned(const std::string& path, GltfSkinnedModel& out, std::string& error) {
    out = GltfSkinnedModel();
    error.clear();

    Loader ld;
    std::vector<unsigned char> glbBin;
    if (!openGltfDocument(path, ld, glbBin, error)) return false;

    const Json& jnodes = ld.root["nodes"];
    const Json& jskins = ld.root["skins"];
    if (jskins.size() == 0) {
        error = "no skin in " + path + " - this file has no skeleton, load it with loadGltf instead";
        return false;
    }

    // ---- node hierarchy: glTF gives children, skinning wants parents --------
    const size_t nodeCount = jnodes.size();
    std::vector<int>  parentOf(nodeCount, -1);
    std::vector<Mat4> localOf(nodeCount);
    for (size_t i = 0; i < nodeCount; ++i) {
        localOf[i] = nodeLocal(jnodes[i]);
        const Json& kids = jnodes[i]["children"];
        for (size_t k = 0; k < kids.size(); ++k) {
            const int c = kids[k].asInt(-1);
            if (c >= 0 && (size_t)c < nodeCount) parentOf[(size_t)c] = (int)i;
        }
    }

    // Global transforms, resolved by walking up to the root each time. The
    // hierarchy is a handful of nodes deep, so this is cheaper than it looks and
    // does not care what order the file lists them in.
    std::vector<Mat4> globalOf(nodeCount);
    for (size_t i = 0; i < nodeCount; ++i) {
        Mat4 m = localOf[i];
        for (int p = parentOf[i]; p >= 0; p = parentOf[(size_t)p])
            m = m * localOf[(size_t)p];
        globalOf[i] = m;
    }

    // ---- find the node that carries a skinned mesh -------------------------
    int meshNode = -1;
    for (size_t i = 0; i < nodeCount && meshNode < 0; ++i)
        if (jnodes[i].has("mesh") && jnodes[i].has("skin")) meshNode = (int)i;
    if (meshNode < 0) { error = "no node references both a mesh and a skin"; return false; }

    const int meshIndex = jnodes[(size_t)meshNode]["mesh"].asInt(-1);
    const int skinIndex = jnodes[(size_t)meshNode]["skin"].asInt(-1);
    const Json& skin = jskins[(size_t)skinIndex];
    const Json& jjoints = skin["joints"];
    const size_t jointCount = jjoints.size();
    if (jointCount == 0) { error = "the skin has no joints"; return false; }
    if (jointCount > (size_t)kMaxBones) {
        error = "the skeleton has " + std::to_string(jointCount) + " joints and the engine holds " +
                std::to_string(kMaxBones);
        return false;
    }

    // ---- inverse bind matrices ---------------------------------------------
    std::vector<float> ibm;
    int comps = 0;
    if (skin.has("inverseBindMatrices") &&
        !ld.readAccessor(skin["inverseBindMatrices"].asInt(-1), ibm, comps)) {
        error = "cannot read the inverse bind matrices";
        return false;
    }
    const bool haveIbm = (comps == 16 && ibm.size() >= jointCount * 16);

    // ---- the joints --------------------------------------------------------
    std::vector<int> jointOfNode(nodeCount, -1);
    for (size_t k = 0; k < jointCount; ++k) {
        const int n = jjoints[k].asInt(-1);
        if (n >= 0 && (size_t)n < nodeCount) jointOfNode[(size_t)n] = (int)k;
    }

    out.joints.resize(jointCount);
    for (size_t k = 0; k < jointCount; ++k) {
        const int n = jjoints[k].asInt(-1);
        GltfJoint& J = out.joints[k];
        if (n < 0 || (size_t)n >= nodeCount) { error = "a joint points at a node that is not there"; return false; }

        J.name = jnodes[(size_t)n]["name"].asString();
        J.bindWorld = flipHandedness(globalOf[(size_t)n]);

        if (haveIbm) {
            Mat4 m;
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    m.m[c][r] = ibm[k * 16 + (size_t)(c * 4 + r)];   // column major, as ever
            J.inverseBind = flipHandedness(m);
        } else {
            J.inverseBind = invertAffine(J.bindWorld);
        }

        // The parent is the nearest ancestor that is also a joint. Anything
        // above that - an "Armature" node, a Z up correction - is already baked
        // into bindWorld and must not be applied twice.
        int p = parentOf[(size_t)n];
        while (p >= 0 && jointOfNode[(size_t)p] < 0) p = parentOf[(size_t)p];
        J.parent = (p >= 0) ? jointOfNode[(size_t)p] : -1;
    }
    for (size_t k = 0; k < jointCount; ++k) {
        GltfJoint& J = out.joints[k];
        J.bindLocal = (J.parent >= 0)
                    ? J.bindWorld * invertAffine(out.joints[(size_t)J.parent].bindWorld)
                    : J.bindWorld;
    }

    // ---- the geometry ------------------------------------------------------
    const Json& prims = ld.root["meshes"][(size_t)meshIndex]["primitives"];
    out.boundsMin = Vec3( 1e9f,  1e9f,  1e9f);
    out.boundsMax = Vec3(-1e9f, -1e9f, -1e9f);
    int materialIndex = -1;

    for (size_t pi = 0; pi < prims.size(); ++pi) {
        const Json& prim = prims[pi];
        if (prim["mode"].asInt(4) != 4) continue;           // triangles only
        const Json& attr = prim["attributes"];
        if (materialIndex < 0) materialIndex = prim["material"].asInt(-1);

        std::vector<float> pos, nrm, uv, joints, weights;
        int cp = 0, cn = 0, cu = 0, cj = 0, cw = 0;
        if (!ld.readAccessor(attr["POSITION"].asInt(-1), pos, cp) || cp != 3) {
            error = "a primitive has no positions"; return false;
        }
        ld.readAccessor(attr["NORMAL"].asInt(-1), nrm, cn);
        ld.readAccessor(attr["TEXCOORD_0"].asInt(-1), uv, cu);
        const bool haveSkinAttrs =
            ld.readAccessor(attr["JOINTS_0"].asInt(-1), joints, cj) &&
            ld.readAccessor(attr["WEIGHTS_0"].asInt(-1), weights, cw) &&
            cj == 4 && cw == 4;
        if (!haveSkinAttrs) { error = "a primitive has no JOINTS_0/WEIGHTS_0"; return false; }

        const size_t base = out.verts.size();
        const size_t n = pos.size() / 3;
        for (size_t v = 0; v < n; ++v) {
            SkinVertex sv;
            sv.pos = Vec3(pos[v * 3], pos[v * 3 + 1], -pos[v * 3 + 2]);
            if (cn == 3 && nrm.size() >= (v + 1) * 3)
                sv.nrm = Vec3(nrm[v * 3], nrm[v * 3 + 1], -nrm[v * 3 + 2]);
            else
                sv.nrm = Vec3(0, 1, 0);
            sv.col = Vec3(1, 1, 1);
            if (cu == 2 && uv.size() >= (v + 1) * 2) {
                sv.uv[0] = uv[v * 2];
                sv.uv[1] = uv[v * 2 + 1];
            }

            // Weights are renormalised: an exporter that has quantised them to
            // bytes often leaves them summing to slightly less than one, and the
            // result is a mesh that quietly shrinks towards the origin.
            float w[4] = { weights[v * 4], weights[v * 4 + 1], weights[v * 4 + 2], weights[v * 4 + 3] };
            float sum = w[0] + w[1] + w[2] + w[3];
            if (sum < 1e-5f) { w[0] = 1.0f; sum = 1.0f; }
            for (int c = 0; c < 4; ++c) {
                const int ji = (int)(joints[v * 4 + (size_t)c] + 0.5f);
                sv.bone[c] = (uint8_t)((ji >= 0 && (size_t)ji < jointCount) ? ji : 0);
                sv.weight[c] = (uint8_t)clampf(w[c] / sum * 255.0f + 0.5f, 0.0f, 255.0f);
            }
            // An imported character is skin as far as the shading is concerned:
            // it brings its own colour map, and the procedural detail slices are
            // for the body this engine builds itself.
            sv.mat[0] = 180; sv.mat[1] = 0; sv.mat[2] = 255; sv.mat[3] = 0;

            out.boundsMin = Vec3(std::min(out.boundsMin.x, sv.pos.x), std::min(out.boundsMin.y, sv.pos.y),
                                 std::min(out.boundsMin.z, sv.pos.z));
            out.boundsMax = Vec3(std::max(out.boundsMax.x, sv.pos.x), std::max(out.boundsMax.y, sv.pos.y),
                                 std::max(out.boundsMax.z, sv.pos.z));
            out.verts.push_back(sv);
        }

        std::vector<float> ind;
        int ci = 0;
        if (prim.has("indices") && ld.readAccessor(prim["indices"].asInt(-1), ind, ci) && ci == 1) {
            for (size_t i = 0; i + 2 < ind.size(); i += 3) {
                // Winding reversed along with the z flip. One without the other
                // turns the model inside out.
                out.idx.push_back((uint32_t)(base + (size_t)ind[i]));
                out.idx.push_back((uint32_t)(base + (size_t)ind[i + 2]));
                out.idx.push_back((uint32_t)(base + (size_t)ind[i + 1]));
            }
        } else {
            for (size_t i = 0; i + 2 < n; i += 3) {
                out.idx.push_back((uint32_t)(base + i));
                out.idx.push_back((uint32_t)(base + i + 2));
                out.idx.push_back((uint32_t)(base + i + 1));
            }
        }
    }

    if (out.verts.empty()) { error = "the skinned mesh has no triangles"; return false; }

    // ---- put the mesh and the skeleton in the SAME space -------------------
    //
    // glTF does not require them to start there. A vertex lives in the mesh's
    // own space and an inverse bind matrix is what carries it into a joint, so
    // `inverseBind * bindWorld` is the mesh-to-world transform - and it is the
    // SAME matrix for every joint, which is exactly what makes it checkable.
    // CesiumMan puts it to work: its mesh is authored Z up and its skeleton
    // carries a node that stands the whole thing upright, so the two disagree
    // by ninety degrees until this runs.
    //
    // Baking it into the vertices here means everything downstream - bounds,
    // retargeting, the skinning matrices - works in one space, and the engine
    // never has to know this was ever a question.
    {
        const Mat4 meshToWorld = out.joints[0].inverseBind * out.joints[0].bindWorld;
        float worst = 0.0f;
        for (size_t k = 1; k < out.joints.size(); ++k) {
            const Mat4 m = out.joints[k].inverseBind * out.joints[k].bindWorld;
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j)
                    worst = std::max(worst, std::fabs(m.m[i][j] - meshToWorld.m[i][j]));
        }
        if (worst > 1e-3f) {
            error = "the inverse bind matrices disagree about where the mesh is";
            return false;
        }

        out.boundsMin = Vec3( 1e9f,  1e9f,  1e9f);
        out.boundsMax = Vec3(-1e9f, -1e9f, -1e9f);
        for (SkinVertex& v : out.verts) {
            v.pos = transformPoint(meshToWorld, v.pos);
            v.nrm = normalizeSafe(transformDirection(meshToWorld, v.nrm), Vec3(0, 1, 0));
            out.boundsMin = Vec3(std::min(out.boundsMin.x, v.pos.x), std::min(out.boundsMin.y, v.pos.y),
                                 std::min(out.boundsMin.z, v.pos.z));
            out.boundsMax = Vec3(std::max(out.boundsMax.x, v.pos.x), std::max(out.boundsMax.y, v.pos.y),
                                 std::max(out.boundsMax.z, v.pos.z));
        }
        // The vertices are in world space now, so the inverse bind matrix is
        // simply the inverse of where the joint stands.
        for (GltfJoint& j : out.joints) j.inverseBind = invertAffine(j.bindWorld);
    }

    // ---- material and its images -------------------------------------------
    out.material.roughness = 0.65f;
    out.material.metallic  = 0.0f;
    out.material.detailStrength = 0.0f;
    if (materialIndex >= 0) {
        const Json& mat = ld.root["materials"][(size_t)materialIndex];
        const Json& pbr = mat["pbrMetallicRoughness"];
        if (pbr.has("roughnessFactor")) out.material.roughness = pbr["roughnessFactor"].asFloat(0.65f);
        if (pbr.has("metallicFactor"))  out.material.metallic  = pbr["metallicFactor"].asFloat(0.0f);

        auto loadImageFor = [&](const Json& texRef, PngImage& dst) {
            if (!texRef.has("index")) return;
            const int ti = texRef["index"].asInt(-1);
            if (ti < 0) return;
            const int si = ld.root["textures"][(size_t)ti]["source"].asInt(-1);
            if (si < 0) return;
            const Json& img = ld.root["images"][(size_t)si];

            std::vector<unsigned char> bytes;
            if (img.has("uri")) {
                const std::string uri = img["uri"].asString();
                const size_t comma = uri.find(',');
                if (uri.compare(0, 5, "data:") == 0 && comma != std::string::npos)
                    base64Decode(uri.c_str() + comma + 1, uri.size() - comma - 1, bytes);
                else
                    readWholeFile(directoryOf(path) + uriDecode(uri), bytes);
            } else if (img.has("bufferView")) {
                const int bv = img["bufferView"].asInt(-1);
                if (bv >= 0 && (size_t)bv < ld.views.size()) {
                    const BufferView& v = ld.views[(size_t)bv];
                    if (v.buffer >= 0 && (size_t)v.buffer < ld.buffers.size()) {
                        const std::vector<unsigned char>& buf = ld.buffers[(size_t)v.buffer];
                        if (v.byteOffset + v.byteLength <= buf.size())
                            bytes.assign(buf.begin() + (ptrdiff_t)v.byteOffset,
                                         buf.begin() + (ptrdiff_t)(v.byteOffset + v.byteLength));
                    }
                }
            }
            if (bytes.empty()) return;
            std::string ignored;
            decodeImage(bytes.data(), bytes.size(), dst, ignored);   // silent: a
            // texture we cannot read is a model that still loads, untextured,
            // which is far more useful than refusing the whole file.
        };

        loadImageFor(pbr["baseColorTexture"], out.baseColor);
        loadImageFor(mat["normalTexture"], out.normalMap);
        loadImageFor(pbr["metallicRoughnessTexture"], out.ormMap);
    }
    return true;
}

} // namespace pm


