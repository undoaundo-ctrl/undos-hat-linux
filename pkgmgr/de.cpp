// de.cpp — the "De" package manager for Undo's Hat Linux
//
// A small, dependency-free package manager written in C++17.
// Packages live in a repo directory as <name>-<version>.tar.gz plus a
// matching <name>-<version>.meta file (simple key: value text).
//
// Commands:
//   de install   <pkg>       install a package (extracts into DE_ROOT)
//   de remove    <pkg>       remove an installed package (best-effort)
//   de list                  list installed packages
//   de search    <term>      search the repo index for a package
//   de info      <pkg>       show metadata for a package
//   de update                rebuild the local repo index cache
//
// Config (env vars, all optional):
//   DE_REPO   - path to the package repo (default /var/lib/de/repo)
//   DE_ROOT   - install root, i.e. where packages get extracted (default /)
//   DE_DB     - installed-package database file (default /var/lib/de/installed.db)

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct Config {
    fs::path repo = "/var/lib/de/repo";
    fs::path root = "/";
    fs::path db   = "/var/lib/de/installed.db";
};

static Config load_config() {
    Config c;
    if (const char* v = std::getenv("DE_REPO")) c.repo = v;
    if (const char* v = std::getenv("DE_ROOT")) c.root = v;
    if (const char* v = std::getenv("DE_DB"))   c.db   = v;
    return c;
}

struct PackageMeta {
    std::string name;
    std::string version;
    std::string description;
    std::string depends; // comma separated, informational only for now
    fs::path archive;    // path to the .tar.gz
    fs::path meta_path;
};

static std::map<std::string, std::string> parse_kv(const fs::path& p) {
    std::map<std::string, std::string> kv;
    std::ifstream in(p);
    std::string line;
    while (std::getline(in, line)) {
        auto pos = line.find(':');
        if (pos == std::string::npos) continue;
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);
        auto trim = [](std::string& s) {
            size_t a = s.find_first_not_of(" \t");
            size_t b = s.find_last_not_of(" \t\r\n");
            if (a == std::string::npos) { s.clear(); return; }
            s = s.substr(a, b - a + 1);
        };
        trim(key); trim(val);
        kv[key] = val;
    }
    return kv;
}

// Scan the repo directory for <name>-<version>.meta files.
static std::vector<PackageMeta> scan_repo(const Config& cfg) {
    std::vector<PackageMeta> pkgs;
    if (!fs::exists(cfg.repo)) return pkgs;
    for (auto& entry : fs::directory_iterator(cfg.repo)) {
        if (entry.path().extension() != ".meta") continue;
        auto kv = parse_kv(entry.path());
        PackageMeta pm;
        pm.name        = kv.count("name") ? kv["name"] : entry.path().stem().string();
        pm.version     = kv.count("version") ? kv["version"] : "0";
        pm.description = kv.count("description") ? kv["description"] : "";
        pm.depends     = kv.count("depends") ? kv["depends"] : "";
        pm.meta_path   = entry.path();
        fs::path archive = entry.path();
        archive.replace_extension(".tar.gz");
        pm.archive = archive;
        pkgs.push_back(pm);
    }
    return pkgs;
}

static bool find_pkg(const Config& cfg, const std::string& name, PackageMeta& out) {
    for (auto& p : scan_repo(cfg)) {
        if (p.name == name) { out = p; return true; }
    }
    return false;
}

static std::vector<std::string> load_installed(const Config& cfg) {
    std::vector<std::string> installed;
    std::ifstream in(cfg.db);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) installed.push_back(line);
    }
    return installed;
}

static void record_installed(const Config& cfg, const std::string& name, const std::string& version) {
    fs::create_directories(cfg.db.parent_path());
    std::ofstream out(cfg.db, std::ios::app);
    out << name << " " << version << "\n";
}

static void remove_from_db(const Config& cfg, const std::string& name) {
    auto lines = load_installed(cfg);
    std::ofstream out(cfg.db, std::ios::trunc);
    for (auto& l : lines) {
        std::istringstream iss(l);
        std::string n;
        iss >> n;
        if (n != name) out << l << "\n";
    }
}

static int cmd_install(const Config& cfg, const std::string& name) {
    PackageMeta pm;
    if (!find_pkg(cfg, name, pm)) {
        std::cerr << "de: package not found in repo: " << name << "\n";
        return 1;
    }
    if (!fs::exists(pm.archive)) {
        std::cerr << "de: archive missing for " << name << ": " << pm.archive << "\n";
        return 1;
    }
    fs::create_directories(cfg.root);
    std::string cmd = "tar -xzf \"" + pm.archive.string() + "\" -C \"" + cfg.root.string() + "\"";
    std::cout << "de: installing " << pm.name << "-" << pm.version << "\n";
    int rc = std::system(cmd.c_str());
    if (rc != 0) {
        std::cerr << "de: extraction failed for " << name << "\n";
        return 1;
    }
    record_installed(cfg, pm.name, pm.version);
    std::cout << "de: installed " << pm.name << "-" << pm.version << "\n";
    return 0;
}

static int cmd_remove(const Config& cfg, const std::string& name) {
    auto installed = load_installed(cfg);
    bool found = false;
    for (auto& l : installed) {
        std::istringstream iss(l);
        std::string n; iss >> n;
        if (n == name) { found = true; break; }
    }
    if (!found) {
        std::cerr << "de: package not installed: " << name << "\n";
        return 1;
    }
    // Best-effort removal: we don't track a file manifest yet, so we just
    // drop it from the DB and warn. A real manifest-based uninstall is a
    // natural next step for this project.
    remove_from_db(cfg, name);
    std::cout << "de: removed " << name << " from the installed database.\n";
    std::cout << "de: note: file-level uninstall requires a manifest (see README) — not yet implemented.\n";
    return 0;
}

static int cmd_list(const Config& cfg) {
    auto installed = load_installed(cfg);
    if (installed.empty()) {
        std::cout << "de: no packages installed.\n";
        return 0;
    }
    std::sort(installed.begin(), installed.end());
    for (auto& l : installed) std::cout << l << "\n";
    return 0;
}

static int cmd_search(const Config& cfg, const std::string& term) {
    auto pkgs = scan_repo(cfg);
    bool any = false;
    for (auto& p : pkgs) {
        if (p.name.find(term) != std::string::npos ||
            p.description.find(term) != std::string::npos) {
            std::cout << p.name << "-" << p.version << "  " << p.description << "\n";
            any = true;
        }
    }
    if (!any) std::cout << "de: no matches for '" << term << "'\n";
    return 0;
}

static int cmd_info(const Config& cfg, const std::string& name) {
    PackageMeta pm;
    if (!find_pkg(cfg, name, pm)) {
        std::cerr << "de: package not found: " << name << "\n";
        return 1;
    }
    std::cout << "Name:        " << pm.name << "\n"
              << "Version:     " << pm.version << "\n"
              << "Description: " << pm.description << "\n"
              << "Depends:     " << (pm.depends.empty() ? "(none)" : pm.depends) << "\n"
              << "Archive:     " << pm.archive.string() << "\n";
    return 0;
}

static int cmd_update(const Config& cfg) {
    auto pkgs = scan_repo(cfg);
    std::cout << "de: repo index rebuilt — " << pkgs.size() << " package(s) available.\n";
    return 0;
}

static void usage() {
    std::cout <<
        "de - the Undo's Hat Linux package manager\n\n"
        "Usage:\n"
        "  de install <pkg>\n"
        "  de remove  <pkg>\n"
        "  de list\n"
        "  de search  <term>\n"
        "  de info    <pkg>\n"
        "  de update\n";
}

int main(int argc, char** argv) {
    Config cfg = load_config();
    if (argc < 2) { usage(); return 1; }
    std::string cmd = argv[1];

    if (cmd == "install" && argc >= 3) return cmd_install(cfg, argv[2]);
    if (cmd == "remove"  && argc >= 3) return cmd_remove(cfg, argv[2]);
    if (cmd == "list")                 return cmd_list(cfg);
    if (cmd == "search"  && argc >= 3) return cmd_search(cfg, argv[2]);
    if (cmd == "info"    && argc >= 3) return cmd_info(cfg, argv[2]);
    if (cmd == "update")               return cmd_update(cfg);

    usage();
    return 1;
}
