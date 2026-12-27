#include "paths.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <filesystem>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#endif
#include "gen/vader_res.h"

namespace fs = std::filesystem;

static std::string dataRoot() {
#ifdef _WIN32
    const wchar_t *a = _wgetenv(L"APPDATA");   /* 0.11.1: UTF-8 from here on, whatever letters the user's folder has */
    if (a && *a) return fs::path(a).u8string();
    const wchar_t *u = _wgetenv(L"USERPROFILE");
    return u && *u ? (fs::path(u) / "AppData" / "Roaming").u8string() : std::string();
#else
    const char *x = getenv("XDG_DATA_HOME");
    if (x && *x) return x;
    const char *h = getenv("HOME");
    if (!h || !*h) return std::string();
#ifdef __APPLE__
    return std::string(h) + "/Library/Application Support";
#else
    return std::string(h) + "/.local/share";
#endif
#endif
}

std::string vaderShapesDir() {
    std::string root = dataRoot();
    if (root.empty()) return std::string();
    std::error_code ec;
    fs::path shapes = fs::u8path(root) / "VADER" / "Shapes";
    fs::create_directories(shapes, ec);
    if (ec) return std::string();
    fs::path mark = shapes.parent_path() / ".examples_installed";
    if (!fs::exists(mark, ec)) {   /* the examples, once: a file the user deleted later stays deleted */
        for (int i = 0; i < vg_shape_count(); i++) {
            fs::path f = shapes / vg_shape_name(i);
            if (fs::exists(f, ec)) continue;
            int n = 0;
            const unsigned char *d = vg_shape_data(i, &n);
            std::ofstream o(f, std::ios::binary);
            if (o) o.write((const char *)d, n);
        }
        std::ofstream m(mark);
        if (m) m << "1\n";
    }
    std::string s = shapes.u8string();
    for (char &c : s)
        if (c == '\\') c = '/';
    return s;
}

/* 0.11.1: the folders added in the window, one a line in folders.txt beside the Shapes folder. The files stay where they are */
static fs::path foldersFile() {
    const std::string root = dataRoot();
    return root.empty() ? fs::path() : fs::u8path(root) / "VADER" / "folders.txt";
}
std::vector<std::string> vaderFolders() {
    std::vector<std::string> out;
    const fs::path p = foldersFile();
    if (p.empty()) return out;
    std::ifstream f(p, std::ios::binary);
    std::string l;
    while (std::getline(f, l)) {
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
        if (!l.empty()) out.push_back(l);
    }
    return out;
}
bool vaderAddFolder(const std::string &dir) {
    if (dir.empty() || dir.find('|') != std::string::npos || dir.find('\n') != std::string::npos) return false;
    std::vector<std::string> v = vaderFolders();
    for (const std::string &x : v) if (x == dir) return false;
    const fs::path p = foldersFile();
    if (p.empty()) return false;
    std::ofstream f(p, std::ios::binary | std::ios::app);
    if (!f) return false;
    f << dir << "\n";
    return true;
}
std::ifstream vaderOpenIn(const std::string &p) { return std::ifstream(fs::u8path(p)); }
std::ofstream vaderOpenOut(const std::string &p) { return std::ofstream(fs::u8path(p)); }
std::string vaderFromAnsi(const std::string &p) {
#ifdef _WIN32
    wchar_t w[2048];
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p.c_str(), -1, w, 2048) > 0) return p;
    if (MultiByteToWideChar(CP_ACP, 0, p.c_str(), -1, w, 2048) > 0) return fs::path(w).u8string();
#endif
    return p;
}
