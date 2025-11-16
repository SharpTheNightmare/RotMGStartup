#include <filesystem>
#include <windows.h>
#include <iostream>
#include "json.hpp"
#include <fstream>
#include <vector>

constexpr auto CREATE_DETACHED_PROCESS = 0x00000008;

static nlohmann::json readConfigFromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    nlohmann::json jsonConfig;

    if (file.is_open()) {
        file >> jsonConfig;
        file.close();
    }

    return jsonConfig;
}

static void writeConfigToFile(const std::string& filePath, const nlohmann::json& jsonConfig) {
    std::ofstream file(filePath);
    if (file.is_open()) {
        file << jsonConfig.dump(4);
        file.close();
    }
}

static nlohmann::json createDefaultConfig() {
    nlohmann::json config;
    config["tool1Path"] = "";
    config["tool1Name"] = "";
    config["useTool1Tool"] = false;
    config["tool2Path"] = "";
    config["tool2Name"] = "";
    config["useTool2Tool"] = false;
    config["tomatoPath"] = "";
    config["useTomato"] = false;
    return config;
}

static void StartProcess(const std::string& processPath) {
    PROCESS_INFORMATION pi = {};
    STARTUPINFOA si = {};
    si.cb = sizeof(si);

    if (processPath.size() >= 4 && processPath.substr(processPath.size() - 4) == ".jar") {
        std::string command = "java -jar \"" + processPath + "\"";
        ShellExecuteA(NULL, "open", "cmd.exe", ("/c " + command).c_str(), NULL, SW_HIDE);
    } else {
        std::string cmdLine = "\"" + processPath + "\"";
        std::vector<char> cmdLineBuffer(cmdLine.begin(), cmdLine.end());
        cmdLineBuffer.push_back('\0');
        BOOL success = CreateProcessA(processPath.c_str(), cmdLineBuffer.data(), NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP | CREATE_DETACHED_PROCESS, NULL, NULL, &si, &pi);
        DWORD error = GetLastError();
        if (success) {
            if (pi.hProcess) CloseHandle(pi.hProcess);
            if (pi.hThread) CloseHandle(pi.hThread);
        } else if (error == 740) {
            std::string cmdExe = "cmd.exe /c start \"\" \"" + processPath + "\"";
            std::vector<char> cmdExeBuffer(cmdExe.begin(), cmdExe.end());
            cmdExeBuffer.push_back('\0');
            CreateProcessA(NULL, cmdExeBuffer.data(), NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP | CREATE_DETACHED_PROCESS, NULL, NULL, &si, &pi);
            if (pi.hProcess) CloseHandle(pi.hProcess);
            if (pi.hThread) CloseHandle(pi.hThread);
        }
    }
}

int main(int argc, char* argv[]) {
    std::string filePath = "startup.con.r.json";
    nlohmann::json config;

    if (!std::filesystem::exists(filePath)) {
        std::cout << filePath << " does not exist! Creating..." << std::endl;
        config = createDefaultConfig();
        writeConfigToFile(filePath, config);
        std::cout << "Re-run the program to use the config." << std::endl;
        system("pause");
        return 0;
    }

    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "--config" || arg == "-c") {
            std::string command = "code " + filePath;
            system(command.c_str());
            return 0;
        }
    }

    config = readConfigFromFile(filePath);

    bool anyToolLaunched = false;

    if (config.contains("useTomato") && config["useTomato"].is_boolean() && config["useTomato"].get<bool>()) {
        if (!config.contains("tomatoPath")) {
            std::cout << "tomatoPath is missing from config" << std::endl;
        } else {
            std::string tomatoPath = config["tomatoPath"].get<std::string>();
            if (tomatoPath.empty()) {
                std::cout << "tomatoPath is empty" << std::endl;
            }
            else if (!std::filesystem::exists(tomatoPath)) {
                std::cout << "tomatoPath is not valid" << std::endl;
            }
            else {
                std::string absolutePath = std::filesystem::absolute(tomatoPath).string();
				std::cout << "Launching Tomato..." << std::endl;
                StartProcess(absolutePath);
                anyToolLaunched = true;
            }
        }
    }

    for (auto& [key, value] : config.items()) {
        if (key.find("useTool") == 0 && key.back() == 'l' && key != "useTomato") {
            std::string toolNum = key.substr(7, key.length() - 7 - 4);
            std::string pathKey = "tool" + toolNum + "Path";
            std::string nameKey = "tool" + toolNum + "Name";

            if (value.is_boolean() && value.get<bool>()) {
                if (!config.contains(pathKey) || !config.contains(nameKey)) {
                    continue;
                }

                std::string toolPath = config[pathKey].get<std::string>();
                std::string toolName = config[nameKey].get<std::string>();

                if (toolPath.empty()) {
                    std::cout << pathKey << " is empty" << std::endl;
                }
                else if (!std::filesystem::exists(toolPath)) {
                    std::cout << pathKey << " is not valid" << std::endl;
                }
                else if (toolName.empty()) {
                    std::cout << "Please set a name for " << nameKey << "." << std::endl;
                }
                else {
                    std::string absolutePath = std::filesystem::absolute(toolPath).string();
					std::cout << "Launching " << toolName << "..." << std::endl;
                    StartProcess(absolutePath);
                    anyToolLaunched = true;
                }
            }
        }
    }

    if (!anyToolLaunched) {
        std::cout << "No tools enabled. Please enable at least one tool in your config." << std::endl;
        std::cout << "Config file location: " << std::filesystem::absolute(filePath).string() << std::endl;
    }

    system("pause");
    return 0;
}
