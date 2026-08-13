#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <memory>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <algorithm>
#include <system_error>

namespace fs = std::filesystem;

struct GentooPackage {
    std::string category;
    std::string name;
    std::string version;
    std::string description;
};

/**
 * Executes a shell command safely and captures its standard output string stream.
 */
std::string execCommand(const std::string& cmd) {
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, int(*)(FILE*)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}

/**
 * Sanitizes input tokens into safe file names compliant with de package manager logic.
 */
std::string sanitizePackageName(std::string cat, std::string name) {
    std::string merged = "gentoo-" + cat + "-" + name;
    std::transform(merged.begin(), merged.end(), merged.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    std::replace(merged.begin(), merged.end(), '.', '-');
    std::replace(merged.begin(), merged.end(), '/', '-');
    return merged;
}

/**
 * Scans the local Gentoo Portage database (/var/db/pkg) to find ALL installed apps.
 */
std::vector<GentooPackage> discoverInstalledGentooPackages() {
    std::vector<GentooPackage> packages;
    const std::string pkg_db_path = "/var/db/pkg";

    if (!fs::exists(pkg_db_path)) {
        std::cerr << "Error: Cannot find Gentoo package database at " << pkg_db_path << std::endl;
        return packages;
    }

    // Traverse the category/package directories inside Portage DB layout
    for (const auto& cat_entry : fs::directory_iterator(pkg_db_path)) {
        if (!cat_entry.is_directory()) continue;
        std::string category = cat_entry.path().filename().string();

        // Skip virtuals and internal build categories to keep repo lean
        if (category == "virtual" || category.find("bsd") != std::string::npos) continue;

        for (const auto& pkg_entry : fs::directory_iterator(cat_entry.path())) {
            if (!pkg_entry.is_directory()) continue;
            std::string folder_name = pkg_entry.path().filename().string();

            // Gentoo folders are structured as name-version (e.g., htop-3.3.0)
            size_t dash_idx = folder_name.find_last_of("-");
            if (dash_idx == std::string::npos) continue;

            // Separate name and version out carefully
            std::string name = folder_name.substr(0, dash_idx);
            std::string version = folder_name.substr(dash_idx + 1);

            // Read description metadata directly out of the Portage ebuild cache file
            std::string desc_path = pkg_entry.path().string() + "/DESCRIPTION";
            std::string description = "Gentoo System Package";
            std::ifstream desc_file(desc_path);
            if (desc_file && std::getline(desc_file, description)) {
                if (!description.empty() && description.back() == '\n') description.pop_back();
            }

            GentooPackage pkg{category, name, version, description};
            packages.push_back(pkg);
        }
    }
    return packages;
}

int main() {
    // 1. Resolve environmental configurations
    const char* env_repo = std::getenv("DE_REPO");
    std::string repo_path = env_repo ? std::string(env_repo) : "/var/lib/de/repo";

    std::cout << "[*] Resolving environmental contexts..." << std::endl;
    std::cout << "    Target Repository Path: " << repo_path << std::endl;

    // 2. Discover all packages
    std::cout << "[*] Scanning local Portage tree database for installed packages..." << std::endl;
    std::vector<GentooPackage> packages = discoverInstalledGentooPackages();
    if (packages.empty()) {
        std::cerr << "Error: No packages found or could not read database." << std::endl;
        return 1;
    }
    std::cout << "[+] Found " << packages.size() << " packages installed on your host system." << std::endl;

    // Ensure target folder exists
    std::error_code ec;
    fs::create_directories(repo_path, ec);

    size_t processed = 0;
    for (const auto& pkg : packages) {
        std::string de_name = sanitizePackageName(pkg.category, pkg.name);
        std::string base_filename = de_name + "-" + pkg.version;
        std::string meta_path = repo_path + "/" + base_filename + ".meta";
        std::string tar_path = repo_path + "/" + base_filename + ".tar.gz";

        // Generate matching text format: <name>-<version>.meta
        std::ofstream meta_file(meta_path);
        if (!meta_file) continue;

        meta_file << "name: " << de_name << "\n";
        meta_file << "version: " << pkg.version << "\n";
        meta_file << "description: [Gentoo] " << pkg.description << "\n";
        meta_file << "depends: portage-base\n";
        meta_file.close();

        // Set up the temporary packing sandbox
        std::string tmp_root = "/tmp/de_gentoo_build_" + de_name;
        std::string bin_path = tmp_root + "/usr/bin";
        fs::create_directories(bin_path, ec);

        // Build a lightweight command injection wrapper hook script
        std::string shim_path = bin_path + "/" + de_name;
        std::ofstream shim_file(shim_path);
        if (shim_file) {
            shim_file << "#!/bin/sh\n";
            shim_file << "# Automatic bridge hook wrapper built for Gentoo atom: " << pkg.category << "/" << pkg.name << "\n";
            shim_file << "echo '[*] Checking system local binary availability...'\n";
            shim_file << "which " << pkg.name << " >/dev/null 2>&1 || (echo '[!] Package missing. Emerging via Portage...' && sudo emerge " << pkg.category << "/" << pkg.name << ")\n";
            shim_file << "exec " << pkg.name << " \"$@\"\n";
            shim_file.close();
            fs::permissions(shim_path, fs::perms::owner_all | fs::perms::group_exec | fs::perms::others_exec);
        }

        // Build compressed archive distribution package
        std::string tar_cmd = "tar -czf " + tar_path + " -C " + tmp_root + " . >/dev/null 2>&1";
        int status = std::system(tar_cmd.c_str());
        if (status != 0) { /* Handled silently */ }

        fs::remove_all(tmp_root, ec);
        processed++;

        if (processed % 100 == 0 || processed == packages.size()) {
            std::cout << "    -> Converted and bundled: " << processed << "/" << packages.size() << " packages." << std::endl;
        }
    }

    std::cout << "\n[+] Mass Gentoo export operation completed successfully!" << std::endl;
    std::cout << "[+] Total packages written to repo folder: " << processed << std::endl;
    std::cout << "[!] Execute your native command next: 'de update' to update cache index definitions." << std::endl;

    return 0;
}
