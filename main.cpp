#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "psapi.lib")

struct ProcessInfo {
    DWORD pid;
    std::wstring name;
    SIZE_T workingSetMB;
    DWORD threads;
};

std::wstring getProcessName(DWORD pid) {
    std::wstring name = L"Desconhecido";
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!process) return name;

    wchar_t buffer[MAX_PATH] = {};
    if (GetModuleBaseNameW(process, nullptr, buffer, MAX_PATH) > 0) {
        name = buffer;
    }

    CloseHandle(process);
    return name;
}

SIZE_T getWorkingSetMB(DWORD pid) {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!process) return 0;

    PROCESS_MEMORY_COUNTERS_EX pmc{};
    SIZE_T result = 0;
    if (GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        result = static_cast<SIZE_T>(pmc.WorkingSetSize / (1024 * 1024));
    }

    CloseHandle(process);
    return result;
}

std::vector<ProcessInfo> listProcesses() {
    std::vector<ProcessInfo> processes;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return processes;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snapshot, &entry)) {
        do {
            ProcessInfo info{};
            info.pid = entry.th32ProcessID;
            info.name = entry.szExeFile;
            info.threads = entry.cntThreads;
            info.workingSetMB = getWorkingSetMB(info.pid);
            processes.push_back(info);
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    std::sort(processes.begin(), processes.end(), [](const ProcessInfo& a, const ProcessInfo& b) {
        return a.workingSetMB > b.workingSetMB;
    });
    return processes;
}

void showBanner() {
    std::wcout << L"============================================\n";
    std::wcout << L"  Otimizador de Processos\n";
    std::wcout << L"  Visao amigavel de consumo de memoria\n";
    std::wcout << L"============================================\n\n";
}

void showProcesses(const std::vector<ProcessInfo>& processes) {
    std::wcout << std::left
               << std::setw(8)  << L"PID"
               << std::setw(30) << L"Processo"
               << std::setw(14) << L"Memoria(MB)"
               << std::setw(10) << L"Threads"
               << L"Sugestao\n";
    std::wcout << L"-------------------------------------------------------------------------------\n";

    const size_t limit = std::min<size_t>(20, processes.size());
    for (size_t i = 0; i < limit; ++i) {
        const auto& p = processes[i];
        std::wstring suggestion = L"Uso normal";
        if (p.workingSetMB > 500) suggestion = L"Verificar necessidade";
        else if (p.workingSetMB > 250) suggestion = L"Monitorar";

        std::wcout << std::left
                   << std::setw(8)  << p.pid
                   << std::setw(30) << p.name.substr(0, 28)
                   << std::setw(14) << p.workingSetMB
                   << std::setw(10) << p.threads
                   << suggestion << L"\n";
    }
}

void showSummary(const std::vector<ProcessInfo>& processes) {
    SIZE_T totalMemory = 0;
    for (const auto& p : processes) totalMemory += p.workingSetMB;

    std::wcout << L"\nResumo\n";
    std::wcout << L"Total de processos analisados: " << processes.size() << L"\n";
    std::wcout << L"Memoria visivel somada: " << totalMemory << L" MB\n";

    if (!processes.empty()) {
        std::wcout << L"Maior consumo atual: " << processes.front().name
                   << L" com " << processes.front().workingSetMB << L" MB\n";
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    showBanner();

    const auto processes = listProcesses();
    if (processes.empty()) {
        std::wcout << L"Nao foi possivel obter a lista de processos.\n";
        return 1;
    }

    showProcesses(processes);
    showSummary(processes);

    std::wcout << L"\nFinalizado.\n";
    return 0;
}
