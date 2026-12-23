// forge.cpp - the forge program: one command line for looking at recipes.
//
//   forge look  <recipe> [--set k=v]... [--hi] [--nolod]   draft, sheet, checks
//   forge diff  <recipe> [--set k=v]...                    look again; was / now / difference
//   forge vary  <recipe> key=a..b [xN] [--set k=v]...      N variants on one sheet
//   forge check [<recipe>...]                              checks of every recipe (or those named)
//   forge watch <recipe> [--set k=v]... [--grab]           window that rebuilds on every save
//   forge new   <name> --from <recipe>                     copy a recipe under a new name
//   forge textures [name] [--seed N] [--size N] [--export] tileable PBR materials
//
// Every command prints one page and writes its pictures to build\forge\look\<recipe>\.
//
// A recipe is compiled here (cl and link with the Visual Studio environment,
// read once from vcvars64.bat and kept in build\forge\vcenv.txt) and run as its
// own process with -draft; this program only reads drafts. So a recipe that
// does not compile, crashes or hangs leaves the window and the last good
// picture alone, and the window shows the error instead.
#include "../core/forge.h"
#include "../lib/materials.h"
#include <charconv>
#include <windows.h>
#include <map>

static std::string ROOT, BUILD;           // project root, build\forge
static std::string VCVARS = "C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat";

// ----------------------------------------------------------------- files ---
static uint64_t mtime(const std::string& p) { WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &a)) return 0; return ((uint64_t)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime; }
static bool exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static void mkdirs(const std::string& p) { for (size_t i = 3; i <= p.size(); ++i) if (i == p.size() || p[i] == '\\') CreateDirectoryA(p.substr(0, i).c_str(), nullptr); }
static std::vector<std::string> listFiles(const std::string& dir, const char* pattern, bool dirs = false) {
    std::vector<std::string> out; WIN32_FIND_DATAA f; HANDLE h = FindFirstFileA((dir + "\\" + pattern).c_str(), &f); if (h == INVALID_HANDLE_VALUE) return out;
    do { bool isDir = (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0; if (isDir != dirs || f.cFileName[0] == '.') continue; out.push_back(dir + "\\" + f.cFileName); } while (FindNextFileA(h, &f));
    FindClose(h); std::sort(out.begin(), out.end()); return out;
}
static std::string baseName(const std::string& p) { size_t s = p.find_last_of("\\/"); std::string b = s == std::string::npos ? p : p.substr(s+1); size_t d = b.rfind('.'); return d == std::string::npos ? b : b.substr(0, d); }
static std::map<std::string, std::string> recipes() {        // name -> source
    std::map<std::string, std::string> m; for (const std::string& d : listFiles(ROOT + "\\forge\\recipes", "*", true)) for (const std::string& f : listFiles(d, "*.cpp")) m[baseName(f)] = f; return m;
}
static std::string readText(const std::string& p) { FILE* f = nullptr; if (fopen_s(&f, p.c_str(), "rb") || !f) return std::string(); std::string s; char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); return s; }
static bool writeText(const std::string& p, const std::string& s) { FILE* f = nullptr; if (fopen_s(&f, p.c_str(), "wb") || !f) return false; bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); return fclose(f) == 0 && ok; }
static std::string shortPath(std::string s) { std::string r = ROOT + "\\"; for (size_t p; (p = s.find(r)) != std::string::npos;) s.erase(p, r.size()); return s; }
// raw RGB with a small header: the renders kept for diff
static bool writeRgb(const std::string& p, const Image& im) { FILE* f = nullptr; if (fopen_s(&f, p.c_str(), "wb") || !f) return false; int32_t h[2] = { im.w, im.h }; fwrite(h, 4, 2, f); fwrite(im.px.data(), 1, im.px.size(), f); return fclose(f) == 0; }
static bool readRgb(const std::string& p, Image& im) { FILE* f = nullptr; if (fopen_s(&f, p.c_str(), "rb") || !f) return false; int32_t h[2]; bool ok = fread(h, 4, 2, f) == 2 && h[0] > 0 && h[1] > 0 && h[0] < 16384 && h[1] < 16384;
    if (ok) { im = Image(h[0], h[1], 3); ok = fread(im.px.data(), 1, im.px.size(), f) == im.px.size(); } fclose(f); return ok; }
static void removeDir(const std::string& d) { for (const std::string& f : listFiles(d, "*")) DeleteFileA(f.c_str()); RemoveDirectoryA(d.c_str()); }

// ------------------------------------------------------------- processes ---
// Set while a recipe run may be thrown away (forge watch): returns true when a
// newer save makes the run pointless. Compiles are never stopped (killing
// cmd.exe would leave cl running and writing).
static std::function<bool()> g_stop;
// Runs a command line, collects stdout and stderr, calls idle() about 60 times
// a second while it waits. Returns the exit code, or -1 if it could not start,
// -2 if it ran past the timeout and was killed, -3 if g_stop stopped it.
static int run(const std::string& cmd, const std::string& cwd, const std::vector<char>* env, std::string& out, DWORD timeoutMs, const std::function<void()>& idle, bool stoppable = false) {
    SECURITY_ATTRIBUTES sa = { sizeof sa, nullptr, TRUE }; HANDLE rd, wr; if (!CreatePipe(&rd, &wr, &sa, 0)) return -1; SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOA si = {}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = wr; si.hStdError = wr; si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi = {}; std::vector<char> c(cmd.begin(), cmd.end()); c.push_back(0);
    BOOL ok = CreateProcessA(nullptr, c.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, env ? (void*)env->data() : nullptr, cwd.empty() ? nullptr : cwd.c_str(), &si, &pi);
    CloseHandle(wr); if (!ok) { CloseHandle(rd); return -1; }
    std::string buf; std::thread reader([&] { char b[4096]; DWORD n; while (ReadFile(rd, b, sizeof b, &n, nullptr) && n) buf.append(b, n); });
    double t0 = forge::now(); int rc = 0;
    for (;;) { DWORD w = WaitForSingleObject(pi.hProcess, idle ? 16 : 200); if (w == WAIT_OBJECT_0) break;
        if ((forge::now() - t0) * 1000 > timeoutMs) { TerminateProcess(pi.hProcess, 1); WaitForSingleObject(pi.hProcess, 5000); rc = -2; break; }
        if (stoppable && g_stop && g_stop()) { TerminateProcess(pi.hProcess, 1); WaitForSingleObject(pi.hProcess, 5000); rc = -3; break; }
        if (idle) idle(); }
    DWORD code = 0; GetExitCodeProcess(pi.hProcess, &code); if (rc >= 0) rc = (int)code;
    reader.join(); CloseHandle(rd); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); out = buf; return rc;
}

// The Visual Studio environment: vcvars64 takes about a second, so it runs once
// and its result is kept (rerun when the file is missing or vcvars changed).
static std::vector<char> g_env;
static bool vcEnv(std::string& err) {
    if (!g_env.empty()) return true;
    std::string cache = BUILD + "\\vcenv.txt", text;
    if (mtime(cache) > mtime(VCVARS)) text = readText(cache);
    if (text.find("INCLUDE=") == std::string::npos) {
        std::string o; int rc = run("cmd.exe /d /s /c \"\"" + VCVARS + "\" >nul 2>nul && set\"", "", nullptr, o, 60000, nullptr);
        if (rc != 0 || o.find("INCLUDE=") == std::string::npos) { err = "cannot read the Visual Studio environment from " + VCVARS; return false; }
        text = o; writeText(cache, text);
    }
    bool vk = text.find("\nVULKAN_SDK=") != std::string::npos;
    if (!vk) { std::vector<std::string> sdk = listFiles("C:\\VulkanSDK", "*", true); if (sdk.empty()) { err = "Vulkan SDK not found (C:\\VulkanSDK)"; return false; } text += "\nVULKAN_SDK=" + sdk.back() + "\n"; }
    size_t p = 0; while (p < text.size()) { size_t e = text.find('\n', p); if (e == std::string::npos) e = text.size(); std::string l = text.substr(p, e - p); if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.find('=') != std::string::npos && l[0] != '=') { g_env.insert(g_env.end(), l.begin(), l.end()); g_env.push_back(0); } p = e + 1; }
    g_env.push_back(0); return true;
}
static std::string envVar(const char* name);
// Full path of a tool on the Visual Studio PATH (CreateProcess searches the
// parent's PATH, not the one handed to the child).
static std::string tool(const char* exe) { std::string path = envVar("PATH"); char b[MAX_PATH]; char* f = nullptr; if (SearchPathA(path.c_str(), exe, nullptr, MAX_PATH, b, &f)) return std::string("\"") + b + "\""; return exe; }
static std::string envVar(const char* name) { std::string k = std::string(name) + "="; for (size_t p = 0; p < g_env.size() && g_env[p];) { std::string l(&g_env[p]); if (_strnicmp(l.c_str(), k.c_str(), k.size()) == 0) return l.substr(k.size()); p += l.size() + 1; } return std::string(); }

// cl, link and cmd write in the console's OEM code page (866 on a Russian
// Windows); the window and this program speak UTF-8.
static std::string oemToUtf8(const std::string& s) {
    if (s.empty()) return s; int n = MultiByteToWideChar(CP_OEMCP, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, L'\0'); MultiByteToWideChar(CP_OEMCP, 0, s.data(), (int)s.size(), &w[0], n);
    int m = WideCharToMultiByte(CP_UTF8, 0, w.data(), n, nullptr, 0, nullptr, nullptr); std::string u(m, '\0'); WideCharToMultiByte(CP_UTF8, 0, w.data(), n, &u[0], m, nullptr, nullptr); return u;
}
// Compile errors, short: the first few "error" lines with the project path cut.
static std::vector<std::string> errorLines(const std::string& oem, size_t most = 8) {
    std::vector<std::string> e; size_t p = 0; std::string o = oemToUtf8(oem);
    while (p < o.size() && e.size() < most) { size_t q = o.find('\n', p); if (q == std::string::npos) q = o.size(); std::string l = o.substr(p, q - p); if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.find(" error ") != std::string::npos || l.find("fatal error") != std::string::npos || l.find(": error") != std::string::npos) e.push_back(shortPath(l)); p = q + 1; }
    if (e.empty()) { std::string t = o.size() > 600 ? o.substr(o.size() - 600) : o; e.push_back(shortPath(t)); }
    return e;
}

// --------------------------------------------------------------- recipes ---
struct Built { bool ok = false; double seconds = 0, tCl = 0, tLink = 0; bool compiled = false; std::vector<std::string> errors; };
static uint64_t newestIn(const std::string& dir, const char* pat) { uint64_t t = 0; for (const std::string& f : listFiles(dir, pat)) t = std::max(t, mtime(f)); return t; }
// Rebuilds forge_core.lib when a core or parts file is newer, then the recipe
// when its source, a core header or a library is newer than its exe.
static Built ensureBuilt(const std::string& name, const std::string& src, const std::function<void()>& idle) {
    Built b; double t0 = forge::now(); std::string err;
    if (!vcEnv(err)) { b.errors.push_back(err); return b; }
    std::string core = ROOT + "\\forge\\core", parts = ROOT + "\\forge\\lib\\parts", lib = BUILD + "\\forge_core.lib", elib = BUILD + "\\forge_engine.lib";
    uint64_t coreT = std::max(std::max(newestIn(core, "*.cpp"), newestIn(core, "*.h")), std::max(newestIn(parts, "*.cpp"), newestIn(parts, "*.h")));
    if (mtime(lib) < coreT || !exists(elib)) {
        std::string o; int rc = run("cmd.exe /d /s /c \"\"" + ROOT + "\\forge\\build.bat\" libs\"", ROOT, nullptr, o, 600000, idle);
        if (rc != 0) { b.errors.push_back("forge libraries do not build:"); for (auto& l : errorLines(o)) b.errors.push_back(l); b.seconds = forge::now() - t0; return b; }
        b.compiled = true;
    }
    std::string exe = BUILD + "\\forge_" + name + ".exe", obj = BUILD + "\\recipes\\" + name + ".obj";
    uint64_t need = std::max(std::max(mtime(src), mtime(lib)), std::max(mtime(elib), std::max(newestIn(core, "*.h"), newestIn(parts, "*.h"))));
    if (mtime(exe) < need) {
        mkdirs(BUILD + "\\recipes"); std::string vk = envVar("VULKAN_SDK"), o;
        std::string cl = tool("cl.exe") + " /nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I\"" + vk + "\\Include\" /W3 /fp:fast \"" + src + "\" /Fo\"" + obj + "\"";
        double tc = forge::now(); int rc = run(cl, ROOT, &g_env, o, 300000, idle); b.tCl = forge::now() - tc;
        if (rc != 0) { b.errors = rc == -1 ? std::vector<std::string>{"cl.exe did not start"} : errorLines(o); b.seconds = forge::now() - t0; return b; }
        std::string ln = tool("link.exe") + " /nologo /SUBSYSTEM:CONSOLE \"" + obj + "\" \"" + lib + "\" \"" + elib + "\" /OUT:\"" + exe + "\" user32.lib gdi32.lib";
        tc = forge::now(); rc = run(ln, ROOT, &g_env, o, 300000, idle); b.tLink = forge::now() - tc;
        if (rc != 0) { b.errors = errorLines(o); b.seconds = forge::now() - t0; return b; }
        b.compiled = true;
    }
    b.ok = true; b.seconds = forge::now() - t0; return b;
}
static const char* exceptionName(DWORD c) {
    switch (c) { case 0xC0000005: return "access violation"; case 0xC00000FD: return "stack overflow"; case 0xC0000094: return "integer division by zero"; case 0xC0000409: return "abort / bad bounds check (stack buffer)";
        case 0xC000001D: return "illegal instruction"; case 0xE06D7363: return "uncaught C++ exception"; case 0xC0000017: return "out of memory"; default: return nullptr; }
}
struct Ran { bool ok = false; double seconds = 0; std::vector<std::string> errors; std::string output; };
static Ran runRecipe(const std::string& name, const std::string& draftDir, const std::string& extra, const std::string& cwd, const std::function<void()>& idle) {
    Ran r; double t0 = forge::now(); mkdirs(draftDir); DeleteFileA((draftDir + "\\draft.bin").c_str());
    std::string cmd = "\"" + BUILD + "\\forge_" + name + ".exe\" -draft \"" + draftDir + "\"" + extra;
    int rc = run(cmd, cwd, nullptr, r.output, 180000, idle, true); r.seconds = forge::now() - t0;
    if (rc == 0 && exists(draftDir + "\\draft.bin")) { r.ok = true; return r; }
    char b[160]; const char* ex = exceptionName((DWORD)rc);
    if (rc == -3) { r.errors.push_back("stopped: a newer save came in"); return r; }
    if (rc == -1) snprintf(b, sizeof b, "%s did not start", name.c_str()); else if (rc == -2) snprintf(b, sizeof b, "%s ran over 180 s and was stopped", name.c_str());
    else if (ex) snprintf(b, sizeof b, "%s crashed: %s (0x%08X)", name.c_str(), ex, (unsigned)rc); else snprintf(b, sizeof b, "%s failed with exit code %d", name.c_str(), rc);
    r.errors.push_back(b);
    std::string lg = readText(cwd + "\\forge.log"); size_t keep = 5; std::vector<std::string> tail; for (const std::string* s : { &r.output, &lg }) { size_t p = s->size(); std::vector<std::string> ls;
        while (p > 0 && ls.size() < keep) { size_t q = s->rfind('\n', p - 1); std::string l = s->substr(q == std::string::npos ? 0 : q + 1, p - (q == std::string::npos ? 0 : q + 1)); while (!l.empty() && (l.back() == '\r' || l.back() == '\n')) l.pop_back(); if (!l.empty()) ls.insert(ls.begin(), "  " + shortPath(l)); if (q == std::string::npos) break; p = q; }
        tail.insert(tail.end(), ls.begin(), ls.end()); }
    r.errors.insert(r.errors.end(), tail.begin(), tail.end()); return r;
}

// ---------------------------------------------------------------- output ---
static std::string reportText(const Draft& d) {
    std::string s; for (const std::string& n : d.notes) s += "  " + n + "\n";
    for (const CheckLine& l : d.report.lines) { char b[16]; snprintf(b, sizeof b, "  %-5s ", Report::levelName(l.level)); s += b + l.name + ": " + l.text + "\n"; }
    if (!d.params.empty()) { s += "  knobs:"; char b[96]; for (const Param& p : d.params) { if (p.integer) snprintf(b, sizeof b, " %s=%d [%d..%d]%s", p.key.c_str(), (int)p.value, (int)p.lo, (int)p.hi, p.set ? "*" : ""); else snprintf(b, sizeof b, " %s=%g [%g..%g]%s", p.key.c_str(), p.value, p.lo, p.hi, p.set ? "*" : ""); s += b; } s += "\n"; }
    return s;
}
static void printErrors(const std::vector<std::string>& e) { for (const std::string& l : e) printf("  %s\n", l.c_str()); }

struct Opts { std::string recipe, extra, varyKey; float varyA = 0, varyB = 0; int varyN = 5; bool all = false, grab = false; std::vector<std::string> names; std::string from; };
static std::string outDir(const std::string& name) { std::string d = BUILD + "\\look\\" + name; mkdirs(d); return d; }

// One look: build, run, load, render, sheet, numbers. `rotate` keeps the last
// look as prev_* for diff.
struct Look { bool ok = false, stopped = false; Draft d; Image sheet; std::vector<ViewShot> shots; std::vector<Image> renders; std::vector<std::string> errors; double tBuild = 0, tCl = 0, tLink = 0, tRun = 0, tView = 0; bool compiled = false; };
static Look doLook(Viewer& v, bool& vOpen, const std::string& name, const std::string& src, const std::string& extra, bool rotate, const std::function<void()>& idle) {
    Look L; std::string od = outDir(name), dd = od + "\\draft";
    Built b = ensureBuilt(name, src, idle); L.tBuild = b.seconds; L.tCl = b.tCl; L.tLink = b.tLink; L.compiled = b.compiled; if (!b.ok) { L.errors = b.errors; return L; }
    Ran r = runRecipe(name, dd, extra, od, idle); L.tRun = r.seconds; if (!r.ok) { L.errors = r.errors; L.stopped = !r.errors.empty() && r.errors[0].rfind("stopped:", 0) == 0; return L; }
    double t0 = forge::now(); std::string err;
    if (!readDraft(dd, L.d, err)) { L.errors.push_back(err); return L; }
    if (!vOpen) { if (!v.open("forge  " + name, 1000, 1250, err)) { L.errors.push_back(err); return L; } vOpen = true; }
    if (!v.load(L.d, err)) { L.errors.push_back(err); return L; }
    char head[200]; snprintf(head, sizeof head, "%s%s  build %.2f s, run %.2f s", name.c_str(), extra.c_str(), L.tBuild, L.tRun);
    if (!renderSheet(v, L.d, { head }, L.sheet, L.shots, L.renders, err)) { L.errors.push_back(err); return L; }
    if (rotate) { DeleteFileA((od + "\\prev_sheet.png").c_str()); MoveFileA((od + "\\sheet.png").c_str(), (od + "\\prev_sheet.png").c_str());
        DeleteFileA((od + "\\prev_numbers.txt").c_str()); MoveFileA((od + "\\numbers.txt").c_str(), (od + "\\prev_numbers.txt").c_str());
        removeDir(od + "\\prev_shots"); MoveFileA((od + "\\shots").c_str(), (od + "\\prev_shots").c_str()); }
    mkdirs(od + "\\shots");
    for (size_t i = 0; i < L.renders.size(); ++i) { char f[64]; snprintf(f, sizeof f, "\\shots\\%02zu_%s.rgb", i, L.shots[i].name.c_str()); const Image& im = L.renders[i]; writeRgb(od + f, resized(im, 720, (int)(720.f*im.h/im.w))); }
    writePng(od + "\\sheet.png", L.sheet); writeText(od + "\\numbers.txt", reportText(L.d));
    L.tView = forge::now() - t0; L.ok = true; return L;
}

// ------------------------------------------------------------- commands ---
static int cmdLook(const Opts& o, const std::string& src) {
    Viewer v; bool open = false; double t0 = forge::now();
    Look L = doLook(v, open, o.recipe, src, o.extra, true, nullptr);
    if (!L.ok) { printf("%s: look failed\n", o.recipe.c_str()); printErrors(L.errors); return 1; }
    printf("%s  look  %.2f s (build %.2f, run %.2f, view %.2f)\n%s  sheet: %s\n", o.recipe.c_str(), forge::now() - t0, L.tBuild, L.tRun, L.tView, reportText(L.d).c_str(), shortPath(outDir(o.recipe) + "\\sheet.png").c_str());
    return L.d.report.worst() >= kFail ? 2 : 0;
}

static int cmdDiff(const Opts& o, const std::string& src) {
    std::string od = outDir(o.recipe);
    Viewer v; bool open = false; Look L = doLook(v, open, o.recipe, src, o.extra, true, nullptr);
    if (!L.ok) { printf("%s: diff failed\n", o.recipe.c_str()); printErrors(L.errors); return 1; }
    std::vector<std::string> prev = listFiles(od + "\\prev_shots", "*.rgb"), now = listFiles(od + "\\shots", "*.rgb");
    if (prev.empty()) { printf("%s: no earlier look to compare with; this look is the reference now.\n  sheet: %s\n", o.recipe.c_str(), shortPath(od + "\\sheet.png").c_str()); return 0; }
    Sheet sh; sh.cols = 3; sh.tileW = 360; std::string summary; double worst = 0;
    for (const std::string& f : now) {
        std::string nm = f.substr(f.find_last_of('\\') + 1); Image a, b; std::string pf = od + "\\prev_shots\\" + nm;
        if (!readRgb(f, b)) continue; bool had = readRgb(pf, a) && a.w == b.w && a.h == b.h;
        sh.tileH = (int)(360.f * b.h / b.w);
        Image d(b.w, b.h, 3, 0); double sum = 0; size_t changed = 0;
        if (had) for (size_t i = 0; i < b.px.size(); i += 3) { int m = 0; for (int c = 0; c < 3; ++c) { int x = std::abs((int)a.px[i+c] - (int)b.px[i+c]); m = std::max(m, x); d.px[i+c] = (uint8_t)std::min(255, x*4); } sum += m; changed += m > 8; }
        std::string base = nm.substr(3, nm.size() - 7);
        sh.add(had ? a : Image(b.w, b.h, 3, 40), "was " + base); sh.add(b, "now " + base); sh.add(d, "difference x4");
        double mean = had ? sum / (b.w*(double)b.h) : -1, pc = had ? 100.0 * changed / (b.w*(double)b.h) : -1; worst = std::max(worst, pc);
        char l[160]; if (had) snprintf(l, sizeof l, "%-16s mean %.2f/255, %.2f%% of pixels changed by more than 8", base.c_str(), mean, pc); else snprintf(l, sizeof l, "%-16s new shot", base.c_str()); summary += "  " + std::string(l) + "\n"; sh.notes.push_back(l); sh.noteLevel.push_back(-2);
    }
    // numbers that changed
    std::string pa = readText(od + "\\prev_numbers.txt"), pb = readText(od + "\\numbers.txt"); auto lines = [](const std::string& s) { std::vector<std::string> v; size_t p = 0; while (p < s.size()) { size_t q = s.find('\n', p); if (q == std::string::npos) q = s.size(); v.push_back(s.substr(p, q - p)); p = q + 1; } return v; };
    std::vector<std::string> la = lines(pa), lb = lines(pb); std::string nd;
    for (const std::string& l : la) if (std::find(lb.begin(), lb.end(), l) == lb.end() && l.find("times:") == std::string::npos) { nd += "  was " + l + "\n"; sh.notes.push_back("was " + l); sh.noteLevel.push_back(-1); }
    for (const std::string& l : lb) if (std::find(la.begin(), la.end(), l) == la.end() && l.find("times:") == std::string::npos) { nd += "  now " + l + "\n"; sh.notes.push_back("now " + l); sh.noteLevel.push_back(0); }
    writePng(od + "\\diff.png", sh.compose());
    printf("%s  diff against the previous look\n%s%s  diff: %s\n  sheet: %s\n", o.recipe.c_str(), summary.c_str(), nd.empty() ? "  numbers: unchanged\n" : nd.c_str(), shortPath(od + "\\diff.png").c_str(), shortPath(od + "\\sheet.png").c_str());
    return 0;
}

static int cmdVary(const Opts& o, const std::string& src) {
    std::string od = outDir(o.recipe); double t0 = forge::now();
    Built b = ensureBuilt(o.recipe, src, nullptr); if (!b.ok) { printf("%s: vary failed\n", o.recipe.c_str()); printErrors(b.errors); return 1; }
    std::vector<Draft> ds(o.varyN); std::vector<float> vals(o.varyN);
    for (int i = 0; i < o.varyN; ++i) { vals[i] = o.varyN > 1 ? o.varyA + (o.varyB - o.varyA) * i / (o.varyN - 1) : o.varyA; char s[96]; snprintf(s, sizeof s, " -nolod -set %s=%g", o.varyKey.c_str(), vals[i]);
        std::string dd = od + "\\vary\\" + std::to_string(i); Ran r = runRecipe(o.recipe, dd, o.extra + s, od, nullptr);
        std::string err; if (!r.ok || !readDraft(dd, ds[i], err)) { printf("%s %s=%g failed\n", o.recipe.c_str(), o.varyKey.c_str(), vals[i]); printErrors(r.ok ? std::vector<std::string>{err} : r.errors); return 1; } }
    bool known = false; for (const Param& p : ds[0].params) known |= p.key == o.varyKey;
    if (!known) { printf("%s has no knob '%s'. Knobs:", o.recipe.c_str(), o.varyKey.c_str()); for (const Param& p : ds[0].params) printf(" %s", p.key.c_str()); printf("\n"); return 1; }
    Viewer v; std::string err; if (!v.open("forge vary  " + o.recipe, 1000, 1250, err)) { printf("%s\n", err.c_str()); return 1; }
    Vec3 lo = ds[0].lo, hi = ds[0].hi; for (const Draft& d : ds) { lo = Vec3(std::min(lo.x, d.lo.x), std::min(lo.y, d.lo.y), std::min(lo.z, d.lo.z)); hi = Vec3(std::max(hi.x, d.hi.x), std::max(hi.y, d.hi.y), std::max(hi.z, d.hi.z)); }
    ViewShot cam = autoShots(lo, hi, (float)v.width() / v.height())[0];         // one camera for all, framed on all
    Sheet sh; sh.cols = std::min(o.varyN, 6); sh.tileW = 360; sh.tileH = (int)(360.f * v.height() / v.width()); std::string page;
    for (int i = 0; i < o.varyN; ++i) { Image im; if (!v.load(ds[i], err) || !v.shot(cam, im)) { printf("%s\n", err.c_str()); return 1; }
        char c[64]; snprintf(c, sizeof c, "%s=%g", o.varyKey.c_str(), vals[i]); sh.add(im, c);
        std::string worst = Report::levelName(ds[i].report.worst()); char l[300]; snprintf(l, sizeof l, "%s: %s; checks %s", c, ds[i].notes.empty() ? "" : ds[i].notes[0].c_str(), worst.c_str()); sh.notes.push_back(l); sh.noteLevel.push_back(ds[i].report.worst() >= kWarn ? ds[i].report.worst() : -2); page += "  " + std::string(l) + "\n"; }
    writePng(od + "\\vary.png", sh.compose());
    printf("%s  vary %s %g..%g x%d  %.2f s\n%s  sheet: %s\n", o.recipe.c_str(), o.varyKey.c_str(), o.varyA, o.varyB, o.varyN, forge::now() - t0, page.c_str(), shortPath(od + "\\vary.png").c_str());
    return 0;
}

static int cmdCheck(const Opts& o) {
    auto all = recipes(); std::vector<std::string> names = o.names; if (names.empty()) for (auto& kv : all) names.push_back(kv.first);
    int fails = 0; printf("%-14s %-6s %s\n", "recipe", "worst", "checks (warn / FAIL lines below)");
    for (const std::string& n : names) {
        auto it = all.find(n); if (it == all.end()) { printf("%-14s ?      no such recipe\n", n.c_str()); ++fails; continue; }
        Built b = ensureBuilt(n, it->second, nullptr); if (!b.ok) { printf("%-14s FAIL   does not build\n", n.c_str()); printErrors(b.errors); ++fails; continue; }
        std::string od = outDir(n), dd = od + "\\check"; Ran r = runRecipe(n, dd, o.extra, od, nullptr); Draft d; std::string err;
        if (!r.ok || !readDraft(dd, d, err)) { printf("%-14s FAIL   does not run\n", n.c_str()); printErrors(r.ok ? std::vector<std::string>{err} : r.errors); ++fails; continue; }
        int w = d.report.worst(); fails += w >= kFail; printf("%-14s %-6s %d ok, %d warn, %d FAIL, %d n/a  (%.1f s)\n", n.c_str(), Report::levelName(w), d.report.count(kOk), d.report.count(kWarn), d.report.count(kFail), d.report.count(kNA), r.seconds);
        for (const CheckLine& l : d.report.lines) if (l.level >= kWarn) printf("    %-5s %s: %s\n", Report::levelName(l.level), l.name.c_str(), l.text.c_str());
    }
    return fails ? 1 : 0;
}

static int cmdNew(const Opts& o) {
    auto all = recipes(); auto it = all.find(o.from); if (it == all.end()) { printf("no recipe called %s\n", o.from.c_str()); return 1; }
    if (all.count(o.recipe)) { printf("%s already exists: %s\n", o.recipe.c_str(), shortPath(all[o.recipe]).c_str()); return 1; }
    for (char c : o.recipe) if (!(isalnum((unsigned char)c) || c == '_')) { printf("a recipe name is letters, digits and _\n"); return 1; }
    std::string s = readText(it->second), dst = it->second.substr(0, it->second.find_last_of('\\') + 1) + o.recipe + ".cpp", out; size_t p = 0;
    auto word = [](char c) { return isalnum((unsigned char)c) || c == '_'; };
    while (p < s.size()) { size_t q = s.find(o.from, p); if (q == std::string::npos) { out += s.substr(p); break; }
        bool whole = (q == 0 || !word(s[q-1])) && (q + o.from.size() >= s.size() || !word(s[q + o.from.size()])); out += s.substr(p, q - p) + (whole ? o.recipe : o.from); p = q + o.from.size(); }
    if (!writeText(dst, out)) { printf("cannot write %s\n", dst.c_str()); return 1; }
    printf("%s: copied from %s\n  edit %s, then: forge look %s\n", o.recipe.c_str(), o.from.c_str(), shortPath(dst).c_str(), o.recipe.c_str());
    return 0;
}

// Watch: the window stays; every save of the recipe (or of the core) rebuilds,
// reruns and redraws, and writes a new sheet. Errors go on screen, the last
// good build stays in the picture. Each save gets a quick draft first (run.cpp:
// -quick), so a change of shape is on the sheet within seconds, then the full
// draft with every check; a save during either pass stops it. --grab writes
// the window, status and errors included, to window.png after each pass.
static int cmdWatch(const Opts& o, const std::string& src) {
    Viewer v; bool open = false; std::string err;
    if (!v.open("forge watch  " + o.recipe, 1000, 1250, err)) { printf("%s\n", err.c_str()); return 1; } open = true;
    std::vector<std::string> status = { "forge watch " + o.recipe + ": first build" }, errors; int key = 0;
    auto idle = [&]() { v.frame(status, errors, &key); };
    auto watched = [&]() { uint64_t t = mtime(src); for (const char* d : { "\\forge\\core", "\\forge\\lib\\parts" }) for (const char* p : { "*.cpp", "*.h" }) t = std::max(t, newestIn(ROOT + d, p)); return t; };
    uint64_t seen = 0; double lastPoll = 0; bool want = true, full = false; double changeAt = forge::now(); int grabIn = 0;
    std::vector<std::string> quickStatus;
    printf("watching %s  (window: R rebuild, Esc quit)\n", shortPath(src).c_str());
    for (;;) {
        if (want) { want = false; double t0 = changeAt; status = { o.recipe + ": building..." };
            uint64_t stamp = watched(); seen = std::max(seen, stamp);
            g_stop = [&]() { double t = forge::now(); if (t - lastPoll > .05) { lastPoll = t; uint64_t m = watched(); if (m > seen) { seen = m; want = true; changeAt = t; } } return want || key == 27; };
            Look L = doLook(v, open, o.recipe, src, o.extra + " -quick", true, idle);
            g_stop = nullptr; if (key == 27) break; if (o.grab) grabIn = 3;
            char b[240]; double total = forge::now() - t0;
            if (L.stopped) { status = { o.recipe + ": stopped, a newer save came in" }; printf("%s\n", status[0].c_str()); fflush(stdout); }
            else if (!L.ok) { errors = L.errors; snprintf(b, sizeof b, "%s: FAILED after %.2f s, showing the last good build", o.recipe.c_str(), total); status = { b };
                printf("%s\n", b); printErrors(errors); }
            else { errors.clear(); int nf = L.d.report.count(kFail), nw = L.d.report.count(kWarn);
                for (const CheckLine& l : L.d.report.lines) if (l.level == kFail) errors.push_back("FAIL " + l.name + ": " + l.text);
                snprintf(b, sizeof b, "%s: quick sheet %.2f s after the save (compile %.2f = cl %.2f + link %.2f, run %.2f, render %.2f)%s", o.recipe.c_str(), total, L.tBuild, L.tCl, L.tLink, L.tRun, L.tView, L.compiled ? "" : " [not recompiled]"); status = { b };
                char c[160]; snprintf(c, sizeof c, "checks: %d FAIL, %d warn   %s", nf, nw, L.d.notes.empty() ? "" : L.d.notes[0].c_str()); status.push_back(c);
                status.push_back("full draft with every check running..."); quickStatus = status; full = true;
                printf("%s\n  %s\n", b, c); fflush(stdout); }
        }
        else if (full) { full = false; double t0 = changeAt;
            g_stop = [&]() { double t = forge::now(); if (t - lastPoll > .05) { lastPoll = t; uint64_t m = watched(); if (m > seen) { seen = m; want = true; changeAt = t; } } return want || key == 27; };
            Look L = doLook(v, open, o.recipe, src, o.extra, false, idle);
            g_stop = nullptr; if (key == 27) break; if (o.grab) grabIn = 3;
            char b[240]; double total = forge::now() - t0;
            if (L.stopped) { status = quickStatus; status.back() = "full draft stopped: a newer save came in"; printf("%s: %s\n", o.recipe.c_str(), status.back().c_str()); fflush(stdout); }
            else if (!L.ok) { errors = L.errors; snprintf(b, sizeof b, "%s: full draft FAILED after %.2f s", o.recipe.c_str(), total); status = { b }; printf("%s\n", b); printErrors(errors); }
            else { errors.clear(); int nf = L.d.report.count(kFail), nw = L.d.report.count(kWarn);
                for (const CheckLine& l : L.d.report.lines) if (l.level == kFail) errors.push_back("FAIL " + l.name + ": " + l.text);
                snprintf(b, sizeof b, "%s: full sheet %.2f s after the save (run %.2f, render %.2f)", o.recipe.c_str(), total, L.tRun, L.tView); status = { quickStatus[0], b };
                char c[160]; snprintf(c, sizeof c, "checks: %d FAIL, %d warn   %s", nf, nw, L.d.notes.empty() ? "" : L.d.notes[0].c_str()); status.push_back(c);
                status.push_back("sheet: " + shortPath(outDir(o.recipe) + "\\sheet.png"));
                printf("%s\n  %s\n", b, c); fflush(stdout); }
        }
        if (!v.frame(status, errors, &key)) break;
        if (grabIn > 0 && --grabIn == 0) { Image im; if (v.grab(im)) writePng(outDir(o.recipe) + "\\window.png", im); printf("  window: %s\n", shortPath(outDir(o.recipe) + "\\window.png").c_str()); fflush(stdout); }
        if (key == 27) break;
        if (key == 'R' || key == 'S') { want = true; changeAt = forge::now(); }
        double t = forge::now(); if (t - lastPoll > .05) { lastPoll = t; uint64_t m = watched(); if (m > seen) { seen = m; want = true; changeAt = t; } }
    }
    return 0;
}

// Place both wrap boundaries across the centre of the preview, where a
// mismatch between the edges is easy to see. Filter once before repeating.
static Image repeatPreview(const Image& src, int side) {
    Image tile = resized(src, side / 2, side / 2);
    Image out(side, side);
    for (int y : {0, tile.h}) for (int x : {0, tile.w}) blit(out, tile, x, y);
    return out;
}

static int cmdTextures(int argc, char** argv) {
    std::string name;
    bool publish = false;
    int size = 0, seed = 1;
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--export") publish = true;
        else if (arg == "--seed" || arg == "--size") {
            const char* s = ++i < argc ? argv[i] : "";
            const char* end = s + strlen(s);
            int value = 0;
            const auto parsed = std::from_chars(s, end, value);
            const bool isSize = arg == "--size";
            if (parsed.ec != std::errc() || parsed.ptr != end ||
                (isSize ? !tileSizeValid(value) : (value < 0 || value > 65535))) {
                fprintf(stderr, "%s needs %s\n", arg.c_str(),
                        isSize ? "a power of two from 64 to 2048" : "an integer from 0 to 65535");
                return 1;
            }
            if (isSize) size = value;
            else seed = value;
        } else if (name.empty() && !arg.empty() && arg[0] != '-') name = arg;
        else {
            fprintf(stderr, "unexpected argument '%s'\n", arg.c_str());
            return 1;
        }
    }
    const auto all = materialRecipes();
    Sheet sheet;
    sheet.cols = name.empty() ? 4 : 3;
    sheet.tileW = sheet.tileH = 512;
    for (const TileRecipe& recipe : all) {
        if (!name.empty() && name != recipe.name) continue;
        const int n = size ? size : recipe.size;
        const double start = forge::now();
        TileMaps maps;
        std::string error;
        if (!bakeTile(recipe, n, seed, maps, error)) {
            fprintf(stderr, "%s: %s\n", recipe.name, error.c_str());
            return 1;
        }
        if (publish) {
            const std::string dir = ROOT + "\\assets\\materials\\" + recipe.name;
            mkdirs(dir);
            if (!maps.write(dir)) {
                fprintf(stderr, "could not write maps to %s\n", dir.c_str());
                return 1;
            }
        }
        char caption[128];
        snprintf(caption, sizeof caption, "%s  %.4g m  %d px", recipe.name, recipe.metres, n);
        printf("%-40s  seed %d  %.2fs%s\n", caption, seed, forge::now() - start, publish ? "  exported" : "");
        if (name.empty()) {
            sheet.add(repeatPreview(maps.lit, sheet.tileW), caption);
        } else {
            sheet.add(resized(maps.lit, sheet.tileW, sheet.tileH), caption);
            sheet.add(repeatPreview(maps.lit, sheet.tileW), "Repeat 2x2");
            sheet.add(resized(maps.color, sheet.tileW, sheet.tileH), "Color");
            sheet.add(resized(maps.normal, sheet.tileW, sheet.tileH), "NormalDX");
            sheet.add(resized(maps.roughness, sheet.tileW, sheet.tileH), "Roughness");
            sheet.add(resized(maps.occlusion, sheet.tileW, sheet.tileH), "Ambient occlusion");
        }
    }
    if (sheet.tiles.empty()) {
        fprintf(stderr, "no texture '%s'. Available:", name.c_str());
        for (const TileRecipe& recipe : all) fprintf(stderr, " %s", recipe.name);
        fprintf(stderr, "\n");
        return 1;
    }
    sheet.notes.push_back("Seed " + std::to_string(seed) + (name.empty() ? "   /   2x2 repeats" : ""));
    const std::string path = outDir("textures") + "\\sheet.png";
    if (!writePng(path, sheet.compose())) return 1;
    printf("sheet: %s\n", shortPath(path).c_str());
    return 0;
}

static void usage() {
    printf("forge look  <recipe> [--set k=v]... [--hi] [--nolod]   draft, sheet, checks\n"
           "forge diff  <recipe> [--set k=v]...                    look again: was / now / difference\n"
           "forge vary  <recipe> key=a..b [xN] [--set k=v]...      N variants on one sheet\n"
           "forge check [<recipe>...]                              the checks of every recipe\n"
           "forge watch <recipe> [--set k=v]... [--grab]           window that rebuilds on every save (--grab: window.png after each pass)\n"
           "forge new   <name> --from <recipe>                     copy a recipe under a new name\n"
           "forge textures [name] [--seed N] [--size N] [--export] preview one or all tiles, optionally write assets/materials\n"
           "Pictures go to build\\forge\\look\\<recipe>\\. Guide: forge\\AGENT.md\n");
}

int main(int argc, char** argv) {
    char exe[MAX_PATH]; GetModuleFileNameA(nullptr, exe, MAX_PATH); std::string e = exe; e = e.substr(0, e.find_last_of('\\'));   // build\forge
    BUILD = e; ROOT = e.substr(0, e.find_last_of('\\')); ROOT = ROOT.substr(0, ROOT.find_last_of('\\'));
    SetConsoleOutputCP(CP_UTF8);
    if (argc < 2) { usage(); return 1; }
    std::string cmd = argv[1]; Opts o;
    if (cmd == "textures") return cmdTextures(argc, argv);
    for (int i = 2; i < argc; ++i) { std::string a = argv[i];
        if (a == "--set" && i + 1 < argc) o.extra += std::string(" -set ") + argv[++i];
        else if (a == "--hi") o.extra += " -hi"; else if (a == "--nolod") o.extra += " -nolod";
        else if (a == "--from" && i + 1 < argc) o.from = argv[++i];
        else if (a == "--all") o.all = true; else if (a == "--grab") o.grab = true;
        else if (cmd == "vary" && a.find("=") != std::string::npos && a.find("..") != std::string::npos) { size_t eq = a.find('='), dd = a.find(".."); o.varyKey = a.substr(0, eq); o.varyA = strtof(a.substr(eq+1, dd-eq-1).c_str(), nullptr); o.varyB = strtof(a.substr(dd+2).c_str(), nullptr); }
        else if (cmd == "vary" && a.size() > 1 && a[0] == 'x' && isdigit((unsigned char)a[1])) o.varyN = std::max(2, std::min(12, atoi(a.c_str()+1)));
        else if (o.recipe.empty()) { o.recipe = a; o.names.push_back(a); } else o.names.push_back(a); }
    if (cmd == "check") return cmdCheck(o);
    if (cmd == "new") { if (o.recipe.empty() || o.from.empty()) { usage(); return 1; } return cmdNew(o); }
    if (o.recipe.empty()) { usage(); return 1; }
    auto all = recipes(); auto it = all.find(o.recipe);
    if (it == all.end()) { printf("no recipe called %s. Recipes:", o.recipe.c_str()); for (auto& kv : all) printf(" %s", kv.first.c_str()); printf("\n"); return 1; }
    if (cmd == "look") return cmdLook(o, it->second);
    if (cmd == "diff") return cmdDiff(o, it->second);
    if (cmd == "vary") { if (o.varyKey.empty()) { printf("vary needs key=a..b\n"); return 1; } return cmdVary(o, it->second); }
    if (cmd == "watch") return cmdWatch(o, it->second);
    usage(); return 1;
}
