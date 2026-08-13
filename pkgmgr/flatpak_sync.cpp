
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

struct DePackage {
    std::string id;
    std::string name;
    std::string version;
    std::string description;
};

std::string execCommand(const std::string& cmd) {
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) return "";
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}

std::vector<std::string> splitString(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::stringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string sanitizePackageName(std::string id) {
    std::transform(id.begin(), id.end(), id.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    std::replace(id.begin(), id.end(), '.', '-');
    return "flatpak-" + id;
}

int main() {
    const char* env_repo = std::getenv("DE_REPO");
    std::string repo_path = env_repo ? std::string(env_repo) : "/var/lib/de/repo";

    std::cout << "[*] Resolving environmental contexts..." << std::endl;
    if (execCommand("which flatpak 2>/dev/null").empty()) {
        std::cerr << "Error: 'flatpak' execution runtime missing from path." << std::endl;
        return 1;
    }

    std::error_code ec;
    fs::create_directories(repo_path, ec);

    std::string output = execCommand("flatpak remote-ls flathub --apps --columns=application,version,description,name");
    std::vector<DePackage> packages;
    std::stringstream ss(output);
    std::string line;

    while (std::getline(ss, line)) {
        if (line.empty() || line.find("Application") == 0) continue;
        std::vector<std::string> parts = splitString(line, '\t');
        if (parts.size() >= 3) {
            std::string app_id = parts[0];
            std::string version = parts[1];
            std::string description = parts[2];
            std::string display_name = (parts.size() > 3) ? parts[3] : app_id;

            if (version.empty() || version == "-") version = "1.0.0";
            if (!description.empty() && description.back() == '\n') description.pop_back();

            DePackage pkg;
            pkg.id = app_id;
            pkg.name = sanitizePackageName(app_id);
            pkg.version = version;
            pkg.description = "[Flatpak] " + display_name + " - " + description;
            packages.push_back(pkg);
        }
    }

    std::cout << "[+] Syncing " << packages.size() << " descriptors..." << std::endl;

    for (const auto& pkg : packages) {
        std::string base_filename = pkg.name + "-" + pkg.version;
        std::string meta_path = repo_path + "/" + base_filename + ".meta";
        std::string tar_path = repo_path + "/" + base_filename + ".tar.gz";

        std::ofstream meta_file(meta_path);
        if (!meta_file) continue;

        meta_file << "name: " << pkg.name << "\n";
        meta_file << "version: " << pkg.version << "\n";
        meta_file << "description: " << pkg.description << "\n";
        meta_file << "depends: flatpak-runtime\n";
        meta_file.close();

        std::string tmp_root = "/tmp/de_build_" + pkg.name;
        std::string bin_path = tmp_root + "/usr/bin";
        fs::create_directories(bin_path, ec);

        std::string shim_path = bin_path + "/" + pkg.name;
        std::ofstream shim_file(shim_path);
        if (shim_file) {
            shim_file << "#!/bin/sh\n";
            shim_file << "flatpak info " << pkg.id << " >/dev/null 2>&1 || flatpak install -y flathub " << pkg.id << "\n";
            shim_file << "exec flatpak run " << pkg.id << " \"$@\"\n";
            shim_file.close();
            fs::permissions(shim_path, fs::perms::owner_all | fs::perms::group_exec | fs::perms::others_exec);
        }

        std::system(("tar -czf " + tar_path + " -C " + tmp_root + " . >/dev/null 2>&1").c_str());
        fs::remove_all(tmp_root, ec);
    }
    std::cout << "[+] Sync completed successfully." << std::endl;
    return 0;
}
