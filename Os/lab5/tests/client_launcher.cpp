// Test-only launcher. The server starts it as Client.exe. The launcher claims
// one scenario file, starts the real Client.exe with redirected standard
// handles and feeds the scenario with the requested delays. All input and
// output events are written to a timestamped per-client log.

#include <windows.h>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

std::mutex g_logMutex;
std::ofstream g_log;

long long nowMilliseconds() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch())
        .count();
}

void logLine(const std::string& text) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (g_log) {
        g_log << nowMilliseconds() << " " << text << '\n';
        g_log.flush();
    }
}

std::string environment(const char* name) {
    char buffer[32768];
    DWORD length = GetEnvironmentVariableA(name, buffer, sizeof(buffer));
    if (length == 0 || length >= sizeof(buffer)) {
        return std::string();
    }
    return std::string(buffer, length);
}

std::string executableDirectory() {
    std::vector<char> buffer(MAX_PATH);
    for (;;) {
        DWORD length = GetModuleFileNameA(nullptr, buffer.data(),
                                          static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return std::string();
        }
        if (length < buffer.size()) {
            break;
        }
        buffer.resize(buffer.size() * 2);
    }
    std::string path(buffer.data());
    std::size_t separator = path.find_last_of("\\/");
    return separator == std::string::npos ? std::string()
                                           : path.substr(0, separator);
}

std::string baseName(const std::string& path) {
    std::size_t separator = path.find_last_of("\\/");
    std::string file =
        separator == std::string::npos ? path : path.substr(separator + 1);
    std::size_t dot = file.find_last_of('.');
    return dot == std::string::npos ? file : file.substr(0, dot);
}

std::string claimScenario(const std::string& directory) {
    const std::string pattern = directory + "\\*.scenario";
    WIN32_FIND_DATAA data{};
    HANDLE search = FindFirstFileA(pattern.c_str(), &data);
    if (search == INVALID_HANDLE_VALUE) {
        return std::string();
    }

    std::string result;
    do {
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            continue;
        }
        const std::string path = directory + "\\" + data.cFileName;
        const std::string claimPath = path + ".claimed";
        HANDLE claim =
            CreateFileA(claimPath.c_str(), GENERIC_WRITE, 0, nullptr,
                        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (claim != INVALID_HANDLE_VALUE) {
            CloseHandle(claim);
            result = path;
            break;
        }
    } while (FindNextFileA(search, &data));

    FindClose(search);
    return result;
}

void relayOutput(HANDLE source) {
    std::vector<char> buffer(4096);
    for (;;) {
        DWORD received = 0;
        if (!ReadFile(source, buffer.data(),
                      static_cast<DWORD>(buffer.size()), &received, nullptr) ||
            received == 0) {
            break;
        }

        std::string chunk(buffer.data(), received);
        std::string escaped;
        escaped.reserve(chunk.size() + 8);
        for (char c : chunk) {
            if (c == '\r') {
                continue;
            }
            if (c == '\n') {
                escaped += "\\n";
            } else {
                escaped += c;
            }
        }
        logLine("OUT " + escaped);
    }
}

bool writeLine(HANDLE destination, const std::string& line) {
    const std::string text = line + "\r\n";
    DWORD written = 0;
    return WriteFile(destination, text.data(),
                     static_cast<DWORD>(text.size()), &written, nullptr) &&
           written == text.size();
}

}  // namespace

int main() {
    const std::string scenarioDirectory = environment("LAB5_SCENARIO_DIR");
    const std::string logDirectory = environment("LAB5_LOG_DIR");
    if (scenarioDirectory.empty() || logDirectory.empty()) {
        return 2;
    }

    const std::string scenario = claimScenario(scenarioDirectory);
    if (scenario.empty()) {
        return 3;
    }

    const std::string base = baseName(scenario);
    g_log.open(logDirectory + "\\" + base + ".log",
               std::ios::out | std::ios::trunc);
    logLine("START scenario=" + scenario + " pid=" +
            std::to_string(GetCurrentProcessId()));

    std::ifstream script(scenario);
    if (!script) {
        logLine("ERROR cannot open scenario");
        return 4;
    }

    const std::string clientPath = executableDirectory() + "\\RealClient.exe";
    logLine("CLIENT " + clientPath);

    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE stdinRead = nullptr;
    HANDLE stdinWrite = nullptr;
    HANDLE stdoutRead = nullptr;
    HANDLE stdoutWrite = nullptr;
    if (!CreatePipe(&stdinRead, &stdinWrite, &security, 0) ||
        !CreatePipe(&stdoutRead, &stdoutWrite, &security, 0)) {
        logLine("ERROR CreatePipe");
        return 5;
    }
    SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = stdinRead;
    startup.hStdOutput = stdoutWrite;
    startup.hStdError = stdoutWrite;

    PROCESS_INFORMATION process{};
    std::string commandLine = "\"" + clientPath + "\"";
    std::vector<char> mutableCommand(commandLine.begin(), commandLine.end());
    mutableCommand.push_back('\0');

    if (!CreateProcessA(clientPath.c_str(), mutableCommand.data(), nullptr,
                        nullptr, TRUE, 0, nullptr, nullptr, &startup,
                        &process)) {
        logLine("ERROR CreateProcess " + std::to_string(GetLastError()));
        return 6;
    }

    CloseHandle(stdinRead);
    CloseHandle(stdoutWrite);

    std::thread relay(relayOutput, stdoutRead);

    const std::string startFile = environment("LAB5_START_FILE");
    logLine("READY");
    if (!startFile.empty()) {
        while (GetFileAttributesA(startFile.c_str()) ==
               INVALID_FILE_ATTRIBUTES) {
            Sleep(20);
        }
    }
    logLine("GO");

    std::string line;
    while (std::getline(script, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line.rfind("@sleep ", 0) == 0) {
            try {
                Sleep(static_cast<DWORD>(std::stoul(line.substr(7))));
            } catch (const std::exception&) {
                logLine("ERROR bad sleep directive");
            }
            continue;
        }
        if (line.rfind("@mark ", 0) == 0) {
            logLine("MARK " + line.substr(6));
            continue;
        }
        if (line.rfind("@", 0) == 0) {
            logLine("ERROR unknown directive " + line);
            continue;
        }

        logLine("IN " + line);
        if (!writeLine(stdinWrite, line)) {
            logLine("ERROR write to client stdin");
            break;
        }
    }

    CloseHandle(stdinWrite);
    const DWORD waitResult = WaitForSingleObject(process.hProcess, 30000);
    DWORD exitCode = 0;
    if (waitResult == WAIT_TIMEOUT) {
        logLine("ERROR client timeout");
        TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, 5000);
    }
    GetExitCodeProcess(process.hProcess, &exitCode);
    logLine("EXIT code=" + std::to_string(exitCode));

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    // Give the relay a moment to drain the remaining output.
    Sleep(200);
    CloseHandle(stdoutRead);
    if (relay.joinable()) {
        relay.join();
    }
    logLine("END");
    return 0;
}
