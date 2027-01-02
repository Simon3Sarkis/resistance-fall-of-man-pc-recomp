// What the program says when files of the setup are missing, empty, closed or held, wherever it was unpacked (tools_missing): second_drive_test EMPTY_FOLDER       nothing of a game is needed
#include "../src/prepare.h"
#include <cstdio>
#include <fstream>
#include <windows.h>
using namespace tmx; using namespace tmx::ui;
static int checks, failed; static void check(bool ok, const char* what, int line, const std::string& more = {}) { checks++; if (!ok) { failed++; printf("FAILED line %d: %s   %s\n", line, what, more.c_str()); } }
#define CHECK(x) check(bool(x), #x, __LINE__)
static void put(const fs::path& p, const std::string& text) { std::error_code e; fs::create_directories(p.parent_path(), e); std::ofstream(p, std::ios::binary) << text; }
int wmain(int n, wchar_t** a) {
    if (n < 2) return 2; const fs::path t = fs::absolute(a[1]);
    // ---- the files of the setup itself, unpacked somewhere (a player's second drive, 1 January 2027): what is wrong is said with every name, the whole path and the reason
    { int nth = 0; const char* const six[] = { "bin/tools/llvm/bin/clang-cl.exe", "bin/tools/llvm/bin/lld-link.exe", "bin/tools/python/python.exe", "bin/tools/ppu/ppu.exe", "bin/tools/code/split/prepare.txt", "bin/libshaderc_shared.dll" }; auto fresh = [&](const fs::path& below) { const fs::path h = t / "second" / std::to_string(nth++) / below; for (const char* n : six) put(h / n, "x"); put(h / "bin/VERSION", "1"); return h; };
      auto said = [&](const fs::path& h, std::initializer_list<std::string> all, int line, const char* never = "\x01") { const std::string s = tools_missing(tools_in(h)); bool ok = !s.empty() && s.find(never) == s.npos; for (auto& w : all) ok &= s.find(w) != s.npos; check(ok, "the message about the setup's own files", line, s); };
      for (const wchar_t* n : { L"plain", L"with a space", L"100% # & 'x' ; [1]", L"\u0414\u0430\u043D\u043D\u044B\u0435 \u30C7\u30FC\u30BF \u00FC" }) { const std::string s = tools_missing(tools_in(fresh(n))); check(s.empty(), "a complete setup is accepted in any folder", __LINE__, s); }
      { fs::path deep = L"long"; for (int i = 0; i < 4; i++) deep /= std::wstring(70, L'n'); const fs::path h = fs::path(L"\\\\?\\" + (t / "second/deep").make_preferred().wstring()) / deep; for (const char* n : six) { fs::path f = h / n; f.make_preferred(); fs::create_directories(f.parent_path()); HANDLE x = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD w; WriteFile(x, "x", 1, &w, nullptr); CloseHandle(x); } const std::string s = tools_missing(tools_in(t / "second/deep" / deep)); check(s.empty(), "and behind a path of more than 260 letters", __LINE__, s); }
      for (const char* n : six) { const fs::path h = fresh("one gone"); fs::remove(h / n); said(h, { "A file that belongs", utf8(fs::path(h / n).make_preferred()), "is not there (2)", "virus scanner", "drive " }, __LINE__, "Windows does not let"); }
      { const fs::path h = fresh("empty"); put(h / six[1], ""); said(h, { utf8(fs::path(h / six[1]).make_preferred()), "is empty (38)" }, __LINE__); } { const fs::path h = fresh("alone"); fs::remove_all(h / "bin"); said(h, { "lies here alone", "Extract All", utf8(h) }, __LINE__); } { const fs::path h = fresh("most"); fs::remove_all(h / "bin/tools"); said(h, { "5 files", utf8(fs::path(h / six[0]).make_preferred()), utf8(fs::path(h / six[4]).make_preferred()), "is not there (3)" }, __LINE__, "libshaderc"); }
      { const fs::path h = fresh("locked"), f = h / six[2]; HANDLE x = CreateFileW(f.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr); const std::string s = tools_missing(tools_in(h)); check(x != INVALID_HANDLE_VALUE && s.empty(), "a file that a scanner holds at the moment is no fault", __LINE__, s); CloseHandle(x); }
      { const fs::path h = fresh("closed"), f = fs::path(h / six[0]).make_preferred(); const std::wstring q = L"icacls \"" + f.wstring() + L"\" "; const bool ok = !_wsystem((q + L"/deny *S-1-1-0:(R) >nul").c_str()); said(h, { utf8(f), "Windows does not let this program read it (5)", "rights of the folder" }, __LINE__, "is not there"); check(ok && !_wsystem((q + L"/remove:d *S-1-1-0 >nul").c_str()), "the test could close and open a file", __LINE__); CHECK(tools_missing(tools_in(h)).empty()); } }
    printf("%d checks, %d failed\n", checks, failed); return failed != 0;
}
