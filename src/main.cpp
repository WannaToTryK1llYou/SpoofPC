#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <d3d11.h>
#include <dxgi.h>
#include <tchar.h>

#include <atomic>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include "spoofer.h"
#include "usermode.h"
#include "cleaner_parity.hpp"
#include "enhancements.hpp"
#include "profile_store.hpp"
#include "ui_theme.hpp"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

ID3D11Device*           g_pd3dDevice = nullptr;
ID3D11DeviceContext*    g_pd3dDeviceContext = nullptr;
IDXGISwapChain*         g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
UINT                    g_ResizeWidth = 0;
UINT                    g_ResizeHeight = 0;

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    if (SUCCEEDED(g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer))) && pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel{};
    const D3D_FEATURE_LEVEL featureLevelArray[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
        &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (FAILED(res)) {
        res = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
            featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
            &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    }
    if (res != S_OK) return false;
    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) return 0;
        g_ResizeWidth = LOWORD(lParam);
        g_ResizeHeight = HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

std::string Narrow(const std::wstring& w) {
    if (w.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (sz <= 0) return {};
    std::string out(static_cast<size_t>(sz), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), sz, nullptr, nullptr);
    return out;
}

struct AppState {
    int active_tab = 0; // 0: Dashboard, 1: Spoofer, 2: Cleaner, 3: Activity Log, 4: Leak Scanner
    bool elevated = false;
    std::atomic<bool> busy{false};
    std::mutex mtx;
    std::string status_banner = "Ready";
    bool last_ok = true;
    std::vector<spoofpc::spoofer::HwidCheckEntry> hwids;
    std::vector<spoofpc::spoofer::BanAuditEntry> audit_entries;
    std::vector<std::string> logs;
    std::vector<std::string> surface_report;

    static std::wstring DebugLogPath() {
        wchar_t la[MAX_PATH]{};
        DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH);
        std::wstring dir = (len > 0 && len < MAX_PATH) ? std::wstring(la) : L".";
        dir += L"\\SpoofPC";
        CreateDirectoryW(dir.c_str(), nullptr);
        return dir + L"\\spoof_debug.log";
    }

    void AddLog(const std::string& line, bool reset_file = false) {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        char ts[32]{};
        std::snprintf(ts, sizeof(ts), "[%02u:%02u:%02u.%03u] ",
                      st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
        const std::string stamped = std::string(ts) + line;
        {
            std::lock_guard<std::mutex> lock(mtx);
            if (reset_file) logs.clear();
            if (logs.size() >= 4000) {
                logs.erase(logs.begin(), logs.begin() + 500);
            }
            logs.push_back(stamped);
        }
        HANDLE h = CreateFileW(
            DebugLogPath().c_str(),
            GENERIC_WRITE,
            FILE_SHARE_READ,
            nullptr,
            reset_file ? CREATE_ALWAYS : OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            if (!reset_file) SetFilePointer(h, 0, nullptr, FILE_END);
            std::string disk_line = stamped + "\r\n";
            DWORD written = 0;
            WriteFile(h, disk_line.data(), static_cast<DWORD>(disk_line.size()), &written, nullptr);
            FlushFileBuffers(h);
            CloseHandle(h);
        }
    }

    void LoadPreviousDebugLog() {
        std::ifstream in(DebugLogPath(), std::ios::in);
        if (!in.is_open()) return;
        std::vector<std::string> prev;
        std::string line;
        bool finished = false;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) {
                prev.push_back(line);
                if (line.find("Starting full spoof") != std::string::npos ||
                    line.find("Stopping EAC/Steam/EOS") != std::string::npos ||
                    line.find("Starting trace cleanup") != std::string::npos) {
                    finished = false;
                }
                if (line.find("Spoof completed") != std::string::npos ||
                    line.find("Spoof failed") != std::string::npos ||
                    line.find("Spoofer successful") != std::string::npos ||
                    line.find("Spoofer failure") != std::string::npos ||
                    line.find("Deep Clean completed") != std::string::npos ||
                    line.find("Deep Clean failed") != std::string::npos ||
                    line.find("Trace cleanup completed") != std::string::npos ||
                    line.find("Trace cleanup failed") != std::string::npos) {
                    finished = true;
                }
            }
        }
        if (!prev.empty()) {
            std::lock_guard<std::mutex> lock(mtx);
            logs.push_back("--- Previous session log (spoof_debug.log) ---");
            for (const auto& l : prev) logs.push_back(l);
            if (!finished) {
                active_tab = 3; // Activity Log
                last_ok = false;
                status_banner = "Previous run crashed mid-spoof - see Activity Log";
            }
        }
    }
};
void ApplyTheme() {
    ui::ApplyStyle(ImGui::GetStyle());
}

void StartRefreshHwids(AppState& state) {
    if (state.busy.exchange(true)) return;
    {
        std::lock_guard<std::mutex> lock(state.mtx);
        state.status_banner = "Scanning hardware identifiers...";
    }
    std::thread([&state]() {
        auto snap = spoofpc::spoofer::snapshot_current_hwids();
        std::vector<std::wstring> wlines;
        SurfacesAudit(wlines);
        std::vector<std::string> lines;
        lines.reserve(wlines.size());
        for (const auto& wl : wlines) {
            lines.push_back(Narrow(wl));
        }
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            state.hwids = std::move(snap);
            state.surface_report = std::move(lines);
            state.status_banner = "Hardware snapshot updated";
            state.last_ok = true;
        }
        state.busy = false;
    }).detach();
}

void StartAuditScan(AppState& state) {
    if (state.busy.exchange(true)) return;
    {
        std::lock_guard<std::mutex> lock(state.mtx);
        state.status_banner = "Scanning ROB RUN / EAC probes and leftover tracks...";
    }
    std::thread([&state]() {
        auto entries = spoofpc::spoofer::audit_ban_vectors();
        int leaks = 0;
        for (const auto& e : entries) {
            if (e.status == "LEAK" || e.status == "WARN") ++leaks;
        }
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            state.audit_entries = std::move(entries);
            state.status_banner = leaks == 0
                ? "Leak Scan: All checks clean (0 leaks/mismatches)"
                : ("Leak Scan: Found " + std::to_string(leaks) + " leak/mismatch item(s)");
            state.last_ok = (leaks == 0);
        }
        state.busy = false;
    }).detach();
}

void StartFullSpoof(AppState& state, const spoofpc::spoofer::SpoofOptions& opts) {
    if (state.busy.exchange(true)) return;
    state.AddLog("[*] Starting full spoof...", true);
    {
        std::lock_guard<std::mutex> lock(state.mtx);
        state.status_banner = "Running full spoof...";
        state.last_ok = true;
    }
    std::thread([&state, opts]() {
        try {
            auto res = spoofpc::spoofer::run_full_spoof(opts, [&state](const std::string& msg) {
                state.AddLog(msg);
            });
            if (opts.spoof_gpu_edid || opts.clean_forensics_net) {
                state.AddLog("--- v2 enhancements ---");
                enhancements::run_all(
                    [&state](const std::string& m){ state.AddLog(m); },
                    opts.spoof_gpu_edid,
                    opts.clean_forensics_net,
                    opts.clean_forensics_net);
            }
            auto audit = spoofpc::spoofer::audit_ban_vectors();
            {
                std::lock_guard<std::mutex> lock(state.mtx);
                if (!res.checks.empty()) {
                    state.hwids = std::move(res.checks);
                }
                state.audit_entries = std::move(audit);
                state.last_ok = res.ok;
                state.status_banner = res.summary.empty() ? (res.ok ? "Spoof completed" : "Spoof failed") : res.summary;
            }
            if (!res.error_detail.empty()) {
                state.AddLog("[!] Detail: " + res.error_detail);
            }
        } catch (const std::exception& e) {
            {
                std::lock_guard<std::mutex> lock(state.mtx);
                state.last_ok = false;
                state.status_banner = "Spoof failed with exception";
            }
            state.AddLog(std::string("[!] Exception: ") + e.what());
        } catch (...) {
            {
                std::lock_guard<std::mutex> lock(state.mtx);
                state.last_ok = false;
                state.status_banner = "Spoof failed with unknown exception";
            }
            state.AddLog("[!] Unknown exception during spoof");
        }
        state.busy = false;
    }).detach();
}

void RotateProfileWinId(SPOOF_PROFILE& profile) {
    GUID g{};
    if (CoCreateGuid(&g) == S_OK) {
        wchar_t gbuf[64]{};
        swprintf_s(gbuf, L"%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
                   g.Data1, g.Data2, g.Data3,
                   g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3],
                   g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
        wcsncpy_s(profile.MachineGuid, gbuf, _TRUNCATE);
    }
    uint32_t rnd[4]{};
    if (BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(rnd), sizeof(rnd), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
        rnd[0] = static_cast<uint32_t>(GetTickCount64());
        rnd[1] = rnd[0] ^ 0x9E3779B9u;
        rnd[2] = rnd[1] ^ 0x85EBCA6Bu;
        rnd[3] = rnd[2] ^ 0xC2B2AE35u;
    }
    wchar_t pid[40]{};
    swprintf_s(pid, L"%05u-%05u-%05u-AA%03u",
               rnd[0] % 100000u, rnd[1] % 100000u, rnd[2] % 100000u, rnd[3] % 1000u);
    wcsncpy_s(profile.ProductId, pid, _TRUNCATE);
}

bool ApplyCleanerProfileOptions(AppState& state, bool clean_tpm, bool clean_winid, bool clean_wmi, bool evict_eac_tpm) {
    if (!clean_tpm && !clean_winid && !clean_wmi && !evict_eac_tpm)
        return true;

    bool all_ok = true;
    SPOOF_PROFILE profile{};
    bool have_profile = spoofpc::persist::load_profile(profile) && profile.IdentityValid;
    if (!have_profile) {
        MakeProfile(profile);
        have_profile = profile.IdentityValid != 0;
        if (have_profile && spoofpc::persist::save_profile(profile))
            state.AddLog("[Identity] No stored profile; one drawn and saved for the next full run.");
    } else if (clean_winid) {
        // Explicit MachineGuid rotation requested in Cleaner tab: rotate only
        // Windows Cryptography/ProductId while keeping SMBIOS/board fields intact.
        RotateProfileWinId(profile);
        spoofpc::persist::save_profile(profile);
    }

    if (clean_winid && have_profile) {
        std::wstring d;
        bool ok = WinIdApply(profile, d);
        spoofpc::spoofer::parity::spoof_os_and_telemetry_ids(profile.MachineGuid);
        if (!ok) all_ok = false;
        const std::string detail = d.empty()
            ? ("MachineGuid rotated to " + Narrow(profile.MachineGuid))
            : Narrow(d);
        state.AddLog(std::string("[Windows ID] ") + (ok ? "OK: " : "Warn: ") + detail);
    }
    if (clean_wmi && have_profile) {
        const std::string live_uuid = ReadLiveUuid();
        const std::string prof_uuid(profile.Uuid,
            strnlen(profile.Uuid, sizeof(profile.Uuid)));
        const bool table_matches =
            !live_uuid.empty() && _stricmp(live_uuid.c_str(), prof_uuid.c_str()) == 0;

        std::wstring d;
        bool ok = table_matches ? WmiIdentityApply(profile, d)
                                : WmiIdentityRestoreLive(d);
        if (!ok) all_ok = false;
        state.AddLog(std::string("[WMI] ") + (ok ? "OK: " : "Warn: ") + Narrow(d) +
            (table_matches ? " (mirror on active profile)"
                           : " (physical table not patched - mirror kept on live values)"));
    }
    if (clean_tpm) {
        std::wstring d;
        std::wstring seed(profile.MachineGuid);
        bool ok = TpmIdentityApply(seed, d);
        state.AddLog(std::string("[TPM] ") + (ok ? "OK: " : "Info: ") + Narrow(d));
    }
    if (evict_eac_tpm) {
        std::wstring d;
        bool ok = TpmEvictEacKey(d);
        state.AddLog(std::string("[TPM Quote Key] ") + (ok ? "OK: " : "Info: ") + Narrow(d));
    }
    return all_ok;
}

void StartDeepClean(AppState& state, bool clean_tpm, bool clean_winid, bool clean_wmi, bool evict_eac_tpm) {
    if (state.busy.exchange(true)) return;
    if (!state.elevated) {
        std::lock_guard<std::mutex> lock(state.mtx);
        state.status_banner = "Deep Clean failed: Run as Administrator";
        state.last_ok = false;
        state.logs.push_back("[-] Deep Clean requires Administrator privileges.");
        state.busy = false;
        return;
    }
    {
        std::lock_guard<std::mutex> lock(state.mtx);
        state.status_banner = "Running Deep Clean...";
        state.last_ok = true;
    }
    state.AddLog("----------------------------------------");
    state.AddLog("[Deep Clean] Stopping EAC/Steam/EOS services & clearing game traces...");
    std::thread([&state, clean_tpm, clean_winid, clean_wmi, evict_eac_tpm]() {
        const HRESULT com_hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        bool all_ok = true;
        try {
            spoofpc::spoofer::parity::enable_all_cleaner_privileges();
            spoofpc::spoofer::parity::kill_anticheat_processes();
            spoofpc::spoofer::parity::stop_anticheat_services();

            TraceReport rep = CleanRobRunTraces(false);
            state.AddLog("[Deep Clean] Game/AC traces removed: " + std::to_string(rep.removed) +
                         " (AC-critical: " + std::to_string(rep.ac_removed) +
                         ", Failed: " + std::to_string(rep.failed) + ")");

            state.AddLog("[Deep Clean] Running deep system, Steam, EAC, Kefir, and registry cleanup...");
            auto steam_roots = SteamRoots();
            spoofpc::spoofer::parity::DeepCleanReport deep_rep{};
            spoofpc::spoofer::parity::run_deep_cleaner_parity(steam_roots, &deep_rep);
            spoofpc::spoofer::parity::clean_steam_auth_traces(steam_roots, &deep_rep);
            state.AddLog("[Deep Clean] Parity: Killed=" + std::to_string(deep_rep.processes_killed) +
                         ", ServicesStopped=" + std::to_string(deep_rep.services_stopped) +
                         ", Files=" + std::to_string(deep_rep.files_removed) +
                         ", Reg=" + std::to_string(deep_rep.reg_deleted) +
                         ", RebootQueued=" + std::to_string(deep_rep.files_scheduled_reboot) +
                         ", Failed=" + std::to_string(deep_rep.files_failed + deep_rep.reg_failed));
            for (const auto& w : deep_rep.warnings) {
                state.AddLog("  [!] " + w);
            }
            if (deep_rep.reg_failed > 0)
                all_ok = false;

            state.AddLog("[Deep Clean] Running forensic, network, and event log wipe...");
            auto er = enhancements::run_all(
                [&state](const std::string& m) { state.AddLog(m); },
                /*run_edid=*/false,
                /*run_forensics=*/true,
                /*run_network=*/true,
                /*run_ram=*/false,
                /*run_verify=*/false,
                /*run_diskreg=*/false);
            state.AddLog("[Deep Clean] Summary: Prefetch=" + std::to_string(er.prefetch_wiped) +
                         ", BAM/DAM=" + std::to_string(er.bam_cleared) +
                         ", MUI=" + std::to_string(er.mui_cleared) +
                         ", ShimCache=" + std::string(er.shimcache_cleared ? "OK" : "Skip") +
                         ", Amcache=" + std::string(er.amcache_rotated ? "Rotated" : "Skip"));

            if (!ApplyCleanerProfileOptions(state, clean_tpm, clean_winid, clean_wmi, evict_eac_tpm))
                all_ok = false;

            if (deep_rep.files_scheduled_reboot > 0 || er.amcache_rotated) {
                state.AddLog("[Deep Clean] completed (reboot required to finish locked file/Amcache cleanup).");
            } else {
                state.AddLog("[Deep Clean] Deep Clean completed.");
            }
            {
                std::lock_guard<std::mutex> lock(state.mtx);
                if (!all_ok)
                    state.status_banner = "Deep Clean completed with warnings (check Activity Log)";
                else if (deep_rep.files_scheduled_reboot > 0 || er.amcache_rotated)
                    state.status_banner = "Deep Clean completed (restart PC before spoofing)";
                else
                    state.status_banner = "Deep Clean completed";
                state.last_ok = all_ok;
            }
        } catch (const std::exception& e) {
            state.AddLog(std::string("[!] Deep Clean failed exception: ") + e.what());
            std::lock_guard<std::mutex> lock(state.mtx);
            state.status_banner = "Deep Clean failed with exception";
            state.last_ok = false;
        } catch (...) {
            state.AddLog("[!] Deep Clean failed with unknown exception.");
            std::lock_guard<std::mutex> lock(state.mtx);
            state.status_banner = "Deep Clean failed with unknown exception";
            state.last_ok = false;
        }
        if (SUCCEEDED(com_hr)) CoUninitialize();
        state.busy = false;
    }).detach();
}

void StartTraceClean(AppState& state, bool clean_tpm, bool clean_winid, bool clean_wmi, bool evict_eac_tpm) {
    if (state.busy.exchange(true)) return;
    {
        std::lock_guard<std::mutex> lock(state.mtx);
        state.status_banner = "Cleaning traces and caches...";
        state.last_ok = true;
    }
    state.AddLog("----------------------------------------");
    state.AddLog("[Traces] Starting trace cleanup...");
    std::thread([&state, clean_tpm, clean_winid, clean_wmi, evict_eac_tpm]() {
        const HRESULT com_hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        bool all_ok = true;
        try {
            if (state.elevated) {
                spoofpc::spoofer::parity::enable_all_cleaner_privileges();
                spoofpc::spoofer::parity::kill_anticheat_processes();
                spoofpc::spoofer::parity::stop_anticheat_services();
            }

            TraceReport rep = CleanRobRunTraces(false);
            state.AddLog("[Traces] Removed: " + std::to_string(rep.removed) +
                         " (AC-critical: " + std::to_string(rep.ac_removed) +
                         ", system noise: " + std::to_string(rep.sys_removed) + ")" +
                         ", Missing: " + std::to_string(rep.missing) +
                         ", Failed: " + std::to_string(rep.failed));
            if (rep.ac_removed == 0) {
                state.AddLog("[Traces] AC-critical surfaces are clean. Repeat hits = Windows temp/prefetch (benign).");
            } else {
                for (const auto &lbl : rep.ac_labels) {
                    state.AddLog("  [AC] " + Narrow(lbl));
                }
            }
            for (const auto& l : rep.lines) {
                state.AddLog("  " + Narrow(l));
            }

            if (!state.elevated && (clean_tpm || clean_winid || clean_wmi || evict_eac_tpm)) {
                state.AddLog("[!] Not running as Administrator: HKLM identity/TPM/Prefetch steps skipped.");
                all_ok = false;
            } else {
                if (!ApplyCleanerProfileOptions(state, clean_tpm, clean_winid, clean_wmi, evict_eac_tpm))
                    all_ok = false;
            }
            state.AddLog(all_ok ? "[Traces] Trace cleanup completed."
                                : "[Traces] Trace cleanup completed (partial).");
            {
                std::lock_guard<std::mutex> lock(state.mtx);
                state.status_banner = all_ok
                    ? "Trace cleanup completed"
                    : "Trace cleanup partial (Run as Administrator for full clean)";
                state.last_ok = all_ok;
            }
        } catch (const std::exception& e) {
            state.AddLog(std::string("[!] Trace cleanup failed exception: ") + e.what());
            std::lock_guard<std::mutex> lock(state.mtx);
            state.status_banner = "Trace cleanup failed with exception";
            state.last_ok = false;
        } catch (...) {
            state.AddLog("[!] Trace cleanup failed with unknown exception.");
            std::lock_guard<std::mutex> lock(state.mtx);
            state.status_banner = "Trace cleanup failed with unknown exception";
            state.last_ok = false;
        }
        if (SUCCEEDED(com_hr)) CoUninitialize();
        state.busy = false;
    }).detach();
}

} // namespace

LONG WINAPI CrashLogFilter(EXCEPTION_POINTERS* ep) {
    if (ep && ep->ExceptionRecord) {
        wchar_t path[MAX_PATH]{};
        GetEnvironmentVariableW(L"ProgramData", path, MAX_PATH);
        std::wstring dir = std::wstring(path[0] ? path : L"C:\\ProgramData") + L"\\SysIntegrityBackup";
        CreateDirectoryW(dir.c_str(), nullptr);
        std::ofstream os(dir + L"\\crash.log", std::ios::app);
        if (os) {
            HMODULE mod = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(ep->ExceptionRecord->ExceptionAddress), &mod);
            uintptr_t base = reinterpret_cast<uintptr_t>(mod);
            uintptr_t addr = reinterpret_cast<uintptr_t>(ep->ExceptionRecord->ExceptionAddress);
            char msg[256]{};
            std::snprintf(msg, sizeof(msg),
                "[!] UNHANDLED EXCEPTION 0x%08lX at 0x%llX (offset 0x%llX)\r\n",
                static_cast<unsigned long>(ep->ExceptionRecord->ExceptionCode),
                static_cast<unsigned long long>(addr),
                static_cast<unsigned long long>(mod ? (addr - base) : 0ULL));
            os << msg;

            HANDLE hd = CreateFileW(AppState::DebugLogPath().c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hd != INVALID_HANDLE_VALUE) {
                SetFilePointer(hd, 0, nullptr, FILE_END);
                DWORD w = 0;
                WriteFile(hd, msg, static_cast<DWORD>(std::strlen(msg)), &w, nullptr);
                FlushFileBuffers(hd);
                CloseHandle(hd);
            }
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR lpCmdLine, int) {
    SetUnhandledExceptionFilter(CrashLogFilter);
    if (lpCmdLine && wcsstr(lpCmdLine, L"--boot-apply") != nullptr) {
        if (spoofpc::spoofer::has_incomplete_spoof_recovery()) {
            spoofpc::spoofer::restore_all_backups();
            return 0;
        }
        spoofpc::spoofer::apply_boot_persistence_profile();
        forensics::clear_eventlogs();
        return 0;
    }

    auto make_rand_w = [](size_t len) -> std::wstring {
        static constexpr wchar_t kAlnum[] = L"abcdefghijklmnopqrstuvwxyz0123456789";
        std::vector<uint8_t> b(len);
        BCryptGenRandom(nullptr, b.data(), static_cast<ULONG>(b.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        std::wstring out(len, L'a');
        for (size_t i = 0; i < len; ++i)
            out[i] = kAlnum[b[i] % (sizeof(kAlnum) / sizeof(wchar_t) - 1)];
        return out;
    };

    const bool is_child_run = (lpCmdLine && wcsstr(lpCmdLine, L"--child-run") != nullptr);
    if (!is_child_run) {
        wchar_t self_path[MAX_PATH]{};
        wchar_t temp_dir[MAX_PATH]{};
        if (GetModuleFileNameW(nullptr, self_path, MAX_PATH) && GetTempPathW(MAX_PATH, temp_dir)) {
            std::wstring rand_exe = std::wstring(temp_dir) + make_rand_w(12) + L".exe";
            if (CopyFileW(self_path, rand_exe.c_str(), FALSE)) {
                std::wstring cmd = L"\"" + rand_exe + L"\" --child-run --orig-exe \"" + self_path + L"\"";
                STARTUPINFOW si{};
                si.cb = sizeof(si);
                PROCESS_INFORMATION pi{};
                if (CreateProcessW(rand_exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
                    CloseHandle(pi.hThread);
                    CloseHandle(pi.hProcess);
                    return 0;
                }
                DeleteFileW(rand_exe.c_str());
            }
        }
    } else if (lpCmdLine) {
        const wchar_t* tag = wcsstr(lpCmdLine, L"--orig-exe \"");
        if (tag) {
            tag += 12;
            const wchar_t* endq = wcschr(tag, L'"');
            if (endq && endq > tag)
                spoofpc::persist::persist_exe_override().assign(tag, static_cast<size_t>(endq - tag));
        }
    }

    const int killed_on_launch = spoofpc::spoofer::parity::kill_anticheat_processes();

    const std::wstring wnd_cls = make_rand_w(12);
    const std::wstring wnd_title = make_rand_w(10);

    WNDCLASSEXW wc{
        sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance, nullptr,
        LoadCursorW(nullptr, IDC_ARROW), nullptr, nullptr, wnd_cls.c_str(), nullptr
    };
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowW(
        wc.lpszClassName, wnd_title.c_str(),
        WS_OVERLAPPEDWINDOW, 120, 120, 1020, 680,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ui::LoadMode();
    ui::LoadFonts(io);
    ApplyTheme();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    AppState state;
    state.LoadPreviousDebugLog();
    if (killed_on_launch > 0) {
        state.AddLog("[+] Launch terminator: closed " + std::to_string(killed_on_launch) +
                     " Steam / EAC / ROB RUN process(es).");
    }
    state.elevated = spoofpc::spoofer::is_elevated();
    if (state.elevated && spoofpc::spoofer::has_incomplete_spoof_recovery()) {
        bool recovered = spoofpc::spoofer::restore_all_backups();
        state.status_banner = recovered
            ? "Recovered from incomplete spoof shutdown (restored backup)"
            : "Detected incomplete spoof; attempted backup recovery";
        state.logs.push_back(recovered
            ? "[Recovery] Incomplete spoof detected from previous crash/reboot — restored pre-spoof backup."
            : "[Recovery] Incomplete spoof detected — partial backup restore completed.");
    }
    StartRefreshHwids(state);
    state.audit_entries = spoofpc::spoofer::audit_ban_vectors();

    bool opt_clean_tpm = false;
    bool opt_clean_winid = true;
    bool opt_clean_wmi = true;
    bool opt_clean_journal = false;
    spoofpc::spoofer::SpoofOptions spoof_opts;

    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        if (!g_pd3dDevice) {
            if (CreateDeviceD3D(hwnd)) {
                ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
            } else {
                Sleep(250);
                continue;
            }
        }

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        ui::Tick(state.active_tab);

        const ui::Palette& pal = ui::Colors();
        ui::ApplyStyle(ImGui::GetStyle());

        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("SpoofPCRoot", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleVar();

        const ImVec2 win = ImGui::GetWindowSize();
        const bool is_busy = state.busy.load();

        // ------------------------------------------------ page background
        {
            ImDrawList* bg = ImGui::GetWindowDrawList();
            bg->AddRectFilledMultiColor(ImVec2(0, 0), win, ui::U32(pal.bg), ui::U32(pal.bg),
                                        ui::U32(pal.bg2), ui::U32(pal.bg2));
            static float drift = 0.0f;
            drift += ImGui::GetIO().DeltaTime * 0.35f;
            const float sway = std::sin(drift) * 14.0f;
            bg->AddCircleFilled(ImVec2(win.x * 0.80f + sway, -40.0f), 210.0f,
                                ui::U32(ui::Fade(pal.lavender, 0.28f)), 64);
            bg->AddCircleFilled(ImVec2(win.x * 0.28f, win.y + 60.0f), 240.0f,
                                ui::U32(ui::Fade(pal.blue, 0.20f)), 64);
            bg->AddCircleFilled(ImVec2(win.x * 0.95f, win.y * 0.72f), 150.0f,
                                ui::U32(ui::Fade(pal.peach, 0.16f)), 64);
        }

        const float pad = 16.0f;
        const float side_w = 248.0f;
        const float body_h = win.y - pad * 2.0f;

        // ------------------------------------------------ sidebar
        ImGui::SetCursorPos(ImVec2(pad, pad));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 22.0f));
        ImGui::BeginChild("Sidebar", ImVec2(side_w, body_h), false, ImGuiWindowFlags_NoScrollbar);
        {
            const ImVec2 sp = ImGui::GetWindowPos();
            const ImVec2 ss = ImGui::GetWindowSize();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ui::ClaySurface(dl, sp, ImVec2(sp.x + ss.x, sp.y + ss.y), ui::kRadiusCard,
                            pal.lavender, 0.12f, 1, 1.0f);

            ImGui::SetCursorPos(ImVec2(22.0f, 26.0f));
            ui::ClayBall(ImVec2(sp.x + 44.0f, sp.y + 44.0f), 15.0f, pal.lavender);
            ImGui::Dummy(ImVec2(36.0f, 30.0f));
            ImGui::SameLine(0, 8.0f);
            if (ui::FontBrand) ImGui::PushFont(ui::FontBrand);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 3.0f);
            ImGui::TextUnformatted("SpoofPC");
            if (ui::FontBrand) ImGui::PopFont();

            ImGui::Dummy(ImVec2(0, 6.0f));
            ui::SectionLabel("WORKSPACE");
            ImGui::Dummy(ImVec2(0, 6.0f));

            struct NavItem { const char* label; int tab; ImVec4 tint; };
            const NavItem nav_items[] = {
                {"Overview", 0, pal.lavender},
                {"Spoof", 1, pal.blue},
                {"Clean", 2, pal.mint},
                {"Leaks", 4, pal.butter},
                {"Log", 3, pal.pink},
            };
            const float nav_w = ss.x - 44.0f;
            for (int i = 0; i < 5; ++i) {
                ImGui::SetCursorPosX(22.0f);
                if (ui::ClayNavItem(nav_items[i].label, state.active_tab == nav_items[i].tab,
                                    i, nav_w, nav_items[i].tint)) {
                    state.active_tab = nav_items[i].tab;
                }
                ImGui::Dummy(ImVec2(0, 2.0f));
            }

            // footer: theme and elevation
            const float footer_y = ss.y - 118.0f;
            ImGui::SetCursorPos(ImVec2(22.0f, footer_y));
            ui::SectionLabel("APPEARANCE");
            ImGui::SetCursorPos(ImVec2(22.0f, footer_y + 22.0f));
            static const char* mode_name[3] = {"Auto", "Light", "Dark"};
            char theme_label[40];
            std::snprintf(theme_label, sizeof(theme_label), "Theme  %s",
                          mode_name[static_cast<int>(ui::Mode())]);
            if (ui::QuietButton(theme_label, ImVec2(nav_w, 42))) {
                ui::Mode() = static_cast<ui::ThemeMode>((static_cast<int>(ui::Mode()) + 1) % 3);
                ui::SaveMode();
            }
            ui::Tip("Follow Windows, or force light or dark. The choice is saved.");

            ImGui::SetCursorPos(ImVec2(22.0f, footer_y + 72.0f));
            ui::Tag(state.elevated ? "Administrator" : "No admin access",
                    state.elevated ? pal.mint : pal.peach);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();

        // ------------------------------------------------ main column
        ImGui::SetCursorPos(ImVec2(pad + side_w + pad, pad));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28.0f, 24.0f));
        ImGui::BeginChild("Main", ImVec2(win.x - side_w - pad * 3.0f, body_h), false,
                          ImGuiWindowFlags_NoScrollbar);
        {
            const ImVec2 mp = ImGui::GetWindowPos();
            const ImVec2 ms = ImGui::GetWindowSize();
            ui::ClaySurface(ImGui::GetWindowDrawList(), mp, ImVec2(mp.x + ms.x, mp.y + ms.y),
                            ui::kRadiusCard, pal.surface, 0.0f, 1, 0.6f);

            // status row
            ImGui::SetCursorPos(ImVec2(28.0f, 24.0f));
            ImGui::Dummy(ImVec2(0, 4));
            {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                const ImVec2 dot = ImGui::GetCursorScreenPos();
                const ImVec4 dot_col = state.last_ok ? pal.mint : pal.peach;
                float& pulse = ui::Slot("status_pulse");
                pulse = ui::Approach(pulse, is_busy ? 1.0f : 0.0f, 8.0f);
                const float r = 6.0f + pulse * 2.0f;
                dl->AddCircleFilled(ImVec2(dot.x + 8.0f, dot.y + 12.0f), r + 3.0f,
                                    ui::U32(ui::Fade(dot_col, 0.22f * pulse)), 20);
                ui::ClayBall(ImVec2(dot.x + 8.0f, dot.y + 12.0f), r, dot_col);
                ImGui::Dummy(ImVec2(24.0f, 24.0f));
                ImGui::SameLine(0, 10.0f);
                std::lock_guard<std::mutex> lock(state.mtx);
                ImGui::PushStyleColor(ImGuiCol_Text, pal.textDim);
                ImGui::TextUnformatted(state.status_banner.c_str());
                ImGui::PopStyleColor();
                if (is_busy) {
                    ImGui::SameLine(0, 12.0f);
                    ImGui::TextColored(pal.accent, "working...");
                }
            }

            // page content
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ui::PageAlpha());
            ImGui::SetCursorPos(ImVec2(28.0f, 62.0f + ui::PageOffsetY()));

            const float page_w = ImGui::GetContentRegionAvail().x;
            const float page_h = ImGui::GetContentRegionAvail().y - 8.0f;

            if (state.active_tab == 0) {
                ui::Heading("Overview", "What the game and the anti-cheat read from this machine.");

                // three clay tiles
                const float tile_gap = 16.0f;
                const float tile_w = (page_w - tile_gap * 2.0f) / 3.0f;
                int changed = 0;
                int leaks = 0;
                {
                    std::lock_guard<std::mutex> lock(state.mtx);
                    for (const auto& row : state.hwids) if (row.changed) ++changed;
                    for (const auto& row : state.audit_entries)
                        if (row.status == "LEAK" || row.status == "WARN") ++leaks;
                }
                struct Tile { const char* label; char value[24]; ImVec4 tint; };
                Tile tiles[3];
                tiles[0] = {"IDENTIFIERS", "", pal.lavender};
                tiles[1] = {"SPOOFED", "", pal.mint};
                tiles[2] = {"OPEN LEAKS", "", pal.butter};
                std::snprintf(tiles[0].value, sizeof(tiles[0].value), "%d", static_cast<int>(state.hwids.size()));
                std::snprintf(tiles[1].value, sizeof(tiles[1].value), "%d", changed);
                std::snprintf(tiles[2].value, sizeof(tiles[2].value), "%d", leaks);

                ImGui::BeginGroup();
                for (int i = 0; i < 3; ++i) {
                    char id[32];
                    std::snprintf(id, sizeof(id), "Tile%d", i);
                    ImGui::PushID(id);
                    ui::CardStyle ts;
                    ts.tint = tiles[i].tint;
                    ts.tint_amount = 0.55f;
                    ts.level = 2;
                    ts.rounding = ui::kRadiusTile;
                    if (ui::BeginClayCard("tile", ImVec2(tile_w, 96.0f), ts, ImGuiWindowFlags_NoScrollbar)) {
                        ImGui::SetCursorPos(ImVec2(20.0f, 16.0f));
                        ui::SectionLabel(tiles[i].label);
                        ImGui::SetCursorPos(ImVec2(20.0f, 36.0f));
                        if (ui::FontHuge) ImGui::PushFont(ui::FontHuge);
                        ImGui::TextUnformatted(tiles[i].value);
                        if (ui::FontHuge) ImGui::PopFont();
                    }
                    ui::EndClayCard();
                    ImGui::PopID();
                    if (i < 2) ImGui::SameLine(0, tile_gap);
                }
                ImGui::EndGroup();
                ImGui::Dummy(ImVec2(0, 6.0f));

                const float identity_h = page_h - 190.0f - 222.0f;
                ui::CardStyle cs;
                cs.tint = pal.blue;
                cs.tint_amount = 0.22f;
                if (ui::BeginClayCard("IdentityCard", ImVec2(0, identity_h), cs)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("HARDWARE IDENTIFIERS");
                    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 124.0f);
                    if (is_busy) ImGui::BeginDisabled();
                    if (ui::QuietButton("Refresh", ImVec2(104, 38))) {
                        StartRefreshHwids(state);
                        state.audit_entries = spoofpc::spoofer::audit_ban_vectors();
                    }
                    ui::Tip("Read the current identifiers again.");
                    if (is_busy) ImGui::EndDisabled();
                    ImGui::SetCursorPos(ImVec2(24.0f, 62.0f));

                    std::lock_guard<std::mutex> lock(state.mtx);
                    if (state.hwids.empty()) {
                        ui::EmptyState("No values yet", "Press Refresh to read the current identifiers.");
                    } else if (ImGui::BeginTable("HwidTable", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                                                 ImVec2(0, 0))) {
                        ImGui::TableSetupColumn("Identifier", ImGuiTableColumnFlags_WidthFixed, 180.0f);
                        ImGui::TableSetupColumn("Before / Current", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Now", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, 96.0f);
                        ImGui::TableHeadersRow();
                        for (const auto& row : state.hwids) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGui::TextUnformatted(row.name.c_str());
                            ImGui::TableSetColumnIndex(1);
                            ImGui::TextColored(pal.textDim, "%s", row.before.c_str());
                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextUnformatted(row.after.empty() ? "-" : row.after.c_str());
                            ImGui::TableSetColumnIndex(3);
                            if (row.after.empty()) ImGui::TextColored(pal.textDim, "Scanned");
                            else if (row.changed) ImGui::TextColored(pal.success, "Spoofed");
                            else ImGui::TextColored(pal.warning, "Same");
                        }
                        ImGui::EndTable();
                    }
                }
                ui::EndClayCard();
                ImGui::Dummy(ImVec2(0, 16.0f));

                ui::CardStyle ss_style;
                ss_style.tint = pal.pink;
                ss_style.tint_amount = 0.18f;
                if (ui::BeginClayCard("SurfaceCard", ImVec2(0, 150.0f),
                                      ss_style)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("SURFACE INTEGRITY");
                    ImGui::SetCursorPos(ImVec2(24.0f, 48.0f));
                    std::lock_guard<std::mutex> lock(state.mtx);
                    if (state.surface_report.empty()) {
                        ui::EmptyState("Nothing reported", "Run Refresh to check the read paths.");
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, pal.textDim);
                        const size_t shown = state.surface_report.size() < 4 ? state.surface_report.size() : 4;
                        for (size_t si = 0; si < shown; ++si) {
                            ImGui::SetCursorPos(ImVec2(24.0f, 40.0f + static_cast<float>(si) * 25.0f));
                            ImGui::TextUnformatted(state.surface_report[si].c_str());
                        }
                        ImGui::PopStyleColor();
                    }
                }
                ui::EndClayCard();
            } else if (state.active_tab == 1) {
                ui::Heading("Spoof", "One pass over disk, SMBIOS, network and registry.");
                ui::CardStyle opts_style;
                opts_style.tint = pal.lavender;
                opts_style.tint_amount = 0.20f;
                if (ui::BeginClayCard("OptionsCard", ImVec2(0, 452.0f), opts_style)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("WHAT TO CHANGE");
                    ImGui::SetCursorPos(ImVec2(24.0f, 46.0f));
                    const float col_w = (ImGui::GetContentRegionAvail().x - 28.0f) * 0.5f;
                    ImGui::BeginGroup();
                    ui::ClayCheck("Disk serials", &spoof_opts.spoof_disk);
                    ui::ClayCheck("SMBIOS and BIOS registry", &spoof_opts.spoof_smbios);
                    ui::ClayCheck("Volume serials", &spoof_opts.spoof_volume);
                    ui::ClayCheck("Physical MAC addresses", &spoof_opts.spoof_mac);
                    ui::ClayCheck("GPU video ID, VBIOS, EDID", &spoof_opts.spoof_gpu_edid);
                    ui::ClayCheck("OS, WMI and telemetry IDs", &spoof_opts.spoof_os_wmi);
                    ImGui::EndGroup();
                    ImGui::SameLine(0, 28.0f);
                    ImGui::BeginGroup();
                    ui::ClayCheck("PnP and mounted devices", &spoof_opts.spoof_pnp_parity);
                    ui::ClayCheck("Game and anti-cheat traces", &spoof_opts.clean_game_traces);
                    ui::ClayCheck("Steam login traces", &spoof_opts.clean_steam_auth);
                    ui::ClayCheck("Forensics, network, event logs", &spoof_opts.clean_forensics_net);
                    ui::ClayCheck("Touch TPM and EAC key", &spoof_opts.touch_tpm);
                    ImGui::EndGroup();
                    (void)col_w;

                    const float oh = ImGui::GetWindowSize().y;
                    ImGui::SetCursorPos(ImVec2(24.0f, oh - 108.0f));
                    ui::ClayToggle("Keep the identity after reboot", &spoof_opts.permanent_mode,
                                   "Apply the same profile at every startup.");
                    ImGui::SetCursorPos(ImVec2(24.0f + ImGui::GetContentRegionAvail().x * 0.5f, oh - 108.0f));
                    ui::ClayToggle("Draw a new identity", &spoof_opts.rotate_identity,
                                   "Off: reuse the stored identity. On: draw a fresh one.");

                    ImGui::SetCursorPos(ImVec2(24.0f, oh - 54.0f));
                    if (ui::GhostButton("Safe set", ImVec2(112, 38))) {
                        spoof_opts.spoof_disk = true;
                        spoof_opts.spoof_smbios = true;
                        spoof_opts.spoof_volume = true;
                        spoof_opts.spoof_mac = true;
                        spoof_opts.spoof_gpu_edid = true;
                        spoof_opts.spoof_os_wmi = true;
                        spoof_opts.spoof_pnp_parity = true;
                        spoof_opts.clean_game_traces = true;
                        spoof_opts.clean_steam_auth = true;
                        spoof_opts.clean_forensics_net = true;
                        spoof_opts.touch_tpm = false;
                    }
                    ImGui::SameLine(0, 10.0f);
                    if (ui::GhostButton("Defaults", ImVec2(112, 38)))
                        spoof_opts = spoofpc::spoofer::SpoofOptions{};
                }
                ui::EndClayCard();
                ImGui::Dummy(ImVec2(0, 16.0f));

                if (is_busy) ImGui::BeginDisabled();
                if (ui::AccentButton("Run spoof", ImVec2(180, 50))) StartFullSpoof(state, spoof_opts);
                ImGui::SameLine(0, 12.0f);
                if (ui::QuietButton("Remove boot task", ImVec2(190, 50))) {
                    const bool ok = spoofpc::spoofer::disable_boot_persistence();
                    std::lock_guard<std::mutex> lock(state.mtx);
                    state.status_banner = ok ? "Boot persistence disabled" : "No boot persistence task found";
                    state.last_ok = true;
                    state.logs.push_back(ok ? "[+] Boot persistence task removed; stored identity kept for future runs."
                                            : "[*] No boot persistence task was active.");
                }
                ui::Tip("Stop applying the profile at startup.");
                ImGui::SameLine(0, 12.0f);
                if (ui::QuietButton("Revert everything", ImVec2(190, 50))) {
                    const bool ok = spoofpc::spoofer::restore_all_backups();
                    std::lock_guard<std::mutex> lock(state.mtx);
                    state.status_banner = ok ? "Pre-spoof backup restored" : "Restore attempted (no backup file found)";
                    state.last_ok = ok;
                    state.logs.push_back(ok ? "[+] All backed-up values, MAC, GPU, EDID and boot persistence reverted."
                                            : "[!] Journaled values reverted; binary backup file was not found.");
                }
                ui::Tip("Put the original hardware values back.");
                if (is_busy) ImGui::EndDisabled();
                ImGui::Dummy(ImVec2(0, 16.0f));

                ui::CardStyle log_style;
                log_style.tint = pal.blue;
                log_style.tint_amount = 0.16f;
                if (ui::BeginClayCard("SpoofLogCard", ImVec2(0, ImGui::GetContentRegionAvail().y - 4.0f),
                                      log_style)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("RUN LOG");
                    ImGui::SetCursorPos(ImVec2(24.0f, 48.0f));
                    std::lock_guard<std::mutex> lock(state.mtx);
                    if (state.logs.empty()) ui::EmptyState("Nothing has run yet", "Press Run spoof to start.");
                    for (const auto& line : state.logs) ImGui::TextUnformatted(line.c_str());
                    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 20.0f) ImGui::SetScrollHereY(1.0f);
                }
                ui::EndClayCard();
            } else if (state.active_tab == 2) {
                ui::Heading("Clean", "Remove traces and rotate OS identifiers without the driver.");
                ui::CardStyle clean_style;
                clean_style.tint = pal.mint;
                clean_style.tint_amount = 0.22f;
                if (ui::BeginClayCard("CleanCard", ImVec2(0, 306.0f), clean_style)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("WHAT TO CLEAN");
                    ImGui::SetCursorPos(ImVec2(24.0f, 48.0f));
                    ui::ClayCheck("TPM endorsement registry", &opt_clean_tpm);
                    ui::ClayCheck("Rotate MachineGuid and cryptography IDs", &opt_clean_winid);
                    ui::ClayCheck("Rotate WMI hardware identity", &opt_clean_wmi);
                    ui::ClayCheck("Evict the EAC TPM quote key", &opt_clean_journal);
                    ImGui::SetCursorPos(ImVec2(24.0f, 252.0f));
                    if (is_busy) ImGui::BeginDisabled();
                    if (ui::AccentButton("Clean traces", ImVec2(170, 46)))
                        StartTraceClean(state, opt_clean_tpm, opt_clean_winid, opt_clean_wmi, opt_clean_journal);
                    ImGui::SameLine(0, 12.0f);
                    if (ui::QuietButton("Deep clean", ImVec2(170, 46)))
                        StartDeepClean(state, opt_clean_tpm, opt_clean_winid, opt_clean_wmi, opt_clean_journal);
                    ui::Tip("Also stops the game, Steam and anti-cheat services.");
                    if (is_busy) ImGui::EndDisabled();
                }
                ui::EndClayCard();
                ImGui::Dummy(ImVec2(0, 16.0f));

                ui::CardStyle log_style;
                log_style.tint = pal.peach;
                log_style.tint_amount = 0.16f;
                if (ui::BeginClayCard("CleanLogCard", ImVec2(0, ImGui::GetContentRegionAvail().y - 4.0f),
                                      log_style)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("CLEAN LOG");
                    ImGui::SetCursorPos(ImVec2(24.0f, 48.0f));
                    std::lock_guard<std::mutex> lock(state.mtx);
                    if (state.logs.empty()) ui::EmptyState("Nothing has run yet", "Pick the items and press Clean traces.");
                    for (const auto& line : state.logs) ImGui::TextUnformatted(line.c_str());
                    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 20.0f) ImGui::SetScrollHereY(1.0f);
                }
                ui::EndClayCard();
            } else if (state.active_tab == 4) {
                ui::Heading("Leaks", "Every surface the game and the anti-cheat read.");
                ui::CardStyle leak_style;
                leak_style.tint = pal.butter;
                leak_style.tint_amount = 0.18f;
                if (ui::BeginClayCard("LeakCard", ImVec2(0, ImGui::GetContentRegionAvail().y - 4.0f), leak_style)) {
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    ui::SectionLabel("AUDIT");
                    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 150.0f);
                    if (is_busy) ImGui::BeginDisabled();
                    if (ui::QuietButton("Scan now", ImVec2(126, 38))) StartAuditScan(state);
                    if (is_busy) ImGui::EndDisabled();
                    ImGui::SetCursorPos(ImVec2(24.0f, 66.0f));

                    std::lock_guard<std::mutex> lock(state.mtx);
                    if (state.audit_entries.empty()) {
                        ui::EmptyState("No audit yet", "Press Scan now to compare each read path.");
                    } else if (ImGui::BeginTable("LeakTable", 5,
                                                 ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                                                 ImGuiTableFlags_Resizable, ImVec2(0, 0))) {
                        ImGui::TableSetupColumn("Category", ImGuiTableColumnFlags_WidthFixed, 140.0f);
                        ImGui::TableSetupColumn("Probe", ImGuiTableColumnFlags_WidthFixed, 210.0f);
                        ImGui::TableSetupColumn("Live value", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableHeadersRow();
                        for (const auto& row : state.audit_entries) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGui::TextUnformatted(row.category.c_str());
                            ImGui::TableSetColumnIndex(1);
                            ImGui::TextWrapped("%s", row.probe.c_str());
                            ImGui::TableSetColumnIndex(2);
                            ImGui::TextWrapped("%s", row.value.c_str());
                            ImGui::TableSetColumnIndex(3);
                            if (row.status == "OK") ImGui::TextColored(pal.success, "OK");
                            else if (row.status == "WARN") ImGui::TextColored(pal.warning, "WARN");
                            else ImGui::TextColored(pal.danger, "LEAK");
                            ImGui::TableSetColumnIndex(4);
                            ImGui::TextWrapped("%s", row.remediation.c_str());
                        }
                        ImGui::EndTable();
                    }
                }
                ui::EndClayCard();
            } else if (state.active_tab == 3) {
                ui::Heading("Log", "Everything the last runs printed.");
                ui::CardStyle log_style;
                log_style.tint = pal.pink;
                log_style.tint_amount = 0.14f;
                if (ui::BeginClayCard("LogCard", ImVec2(0, ImGui::GetContentRegionAvail().y - 4.0f), log_style)) {
                    static bool errors_only = false;
                    static bool auto_scroll = true;
                    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
                    if (ui::GhostButton("Copy", ImVec2(92, 36))) {
                        std::lock_guard<std::mutex> lock(state.mtx);
                        std::string all;
                        for (const auto& l : state.logs) { all += l; all += "\n"; }
                        ImGui::SetClipboardText(all.c_str());
                    }
                    ui::Tip("Copy the whole log to the clipboard.");
                    ImGui::SameLine(0, 8.0f);
                    if (ui::GhostButton("Clear", ImVec2(92, 36))) {
                        std::lock_guard<std::mutex> lock(state.mtx);
                        state.logs.clear();
                    }
                    ImGui::SameLine(0, 8.0f);
                    if (ui::GhostButton("Open file", ImVec2(110, 36)))
                        ShellExecuteW(nullptr, L"open", AppState::DebugLogPath().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                    ImGui::SameLine(0, 24.0f);
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.0f);
                    ui::ClayCheck("Problems only", &errors_only, 190.0f);
                    ImGui::SameLine(0, 20.0f);
                    ui::ClayCheck("Follow tail", &auto_scroll, 160.0f);

                    ImGui::SetCursorPos(ImVec2(24.0f, 68.0f));
                    std::lock_guard<std::mutex> lock(state.mtx);
                    if (state.logs.empty())
                        ui::EmptyState("The log is empty", "Run a spoof or a clean and the lines appear here.");
                    for (const auto& line : state.logs) {
                        const bool is_err = (line.find("[!]") != std::string::npos ||
                                             line.find("[-]") != std::string::npos ||
                                             line.find("Exception") != std::string::npos ||
                                             line.find("Failed") != std::string::npos ||
                                             line.find("failed") != std::string::npos ||
                                             line.find("error") != std::string::npos);
                        if (errors_only && !is_err) continue;
                        const bool is_ok = (line.find("[+]") != std::string::npos);
                        ImGui::PushStyleColor(ImGuiCol_Text,
                                              is_err ? pal.danger : (is_ok ? pal.success : pal.text));
                        ImGui::TextWrapped("%s", line.c_str());
                        ImGui::PopStyleColor();
                    }
                    if (auto_scroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 20.0f)
                        ImGui::SetScrollHereY(1.0f);
                }
                ui::EndClayCard();
            }

            ImGui::PopStyleVar();
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();

        // ------------------------------------------------ onboarding
        if (ui::OnboardingOpen()) {
            static int step = 0;
            static const char* titles[4] = {
                "Read the machine", "Run the spoof", "Clean the traces", "Check for leaks"
            };
            static const char* bodies[4] = {
                "Overview lists the identifiers games read. Press Refresh to take a fresh snapshot.",
                "Spoof changes disk, SMBIOS, MAC and registry values in one pass. Keep the identity after reboot makes the machine look stable.",
                "Clean removes caches and rotates OS identifiers without loading the driver. Deep clean also stops the game and the anti-cheat first.",
                "Leaks compares every read path against the others. A LEAK row means two paths disagree."
            };

            ImVec2 card(600.0f, 330.0f);
            ImGuiIO& io = ImGui::GetIO();
            ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize,
                                                          IM_COL32(40, 32, 60, 90));
            ImGui::SetCursorPos(ImVec2((win.x - card.x) * 0.5f, (win.y - card.y) * 0.5f));
            ui::CardStyle modal_style;
            modal_style.tint = pal.lavender;
            modal_style.tint_amount = 0.16f;
            modal_style.rounding = 32.0f;
            if (ui::BeginClayCard("Onboarding", card, modal_style, ImGuiWindowFlags_NoScrollbar)) {
                ImGui::SetCursorPos(ImVec2(30.0f, 26.0f));
                ui::SectionLabel("QUICK TOUR");
                ImGui::SetCursorPos(ImVec2(30.0f, 48.0f));
                if (ui::FontTitle) ImGui::PushFont(ui::FontTitle);
                ImGui::TextUnformatted(titles[step]);
                if (ui::FontTitle) ImGui::PopFont();
                ImGui::SetCursorPos(ImVec2(30.0f, 100.0f));
                ImGui::PushStyleColor(ImGuiCol_Text, pal.textDim);
                ImGui::PushTextWrapPos(card.x - 64.0f);
                ImGui::TextUnformatted(bodies[step]);
                ImGui::PopTextWrapPos();
                ImGui::PopStyleColor();

                ImGui::SetCursorPos(ImVec2(30.0f, card.y - 88.0f));
                {
                    const ImVec2 origin = ImGui::GetCursorScreenPos();
                    for (int i = 0; i < 4; ++i) {
                        ui::ClayBall(ImVec2(origin.x + 8.0f + i * 22.0f, origin.y + 10.0f),
                                     5.0f, i == step ? pal.accent : ui::Mix(pal.surface, pal.textDim, 0.25f));
                    }
                }
                ImGui::Dummy(ImVec2(0, 24.0f));

                ImGui::SetCursorPos(ImVec2(30.0f, card.y - 66.0f));
                if (ui::GhostButton("Skip", ImVec2(104, 40))) ui::MarkOnboardingSeen();
                ImGui::SetCursorPos(ImVec2(card.x - 176.0f, card.y - 66.0f));
                const char* next_label = (step == 3) ? "Done" : "Next";
                if (ui::AccentButton(next_label, ImVec2(146, 40))) {
                    if (step == 3) ui::MarkOnboardingSeen();
                    else ++step;
                }
            }
            ui::EndClayCard();
        }

        ImGui::End();
        ImGui::Render();
        const ui::Palette& cp = ui::Colors();
        const float clear_color[4] = {cp.bg.x, cp.bg.y, cp.bg.z, 1.00f};
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        HRESULT hr = g_pSwapChain->Present(1, 0);
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
            ImGui_ImplDX11_Shutdown();
            CleanupDeviceD3D();
            bool recreated = false;
            for (int attempt = 0; attempt < 24 && !recreated; ++attempt) {
                Sleep(250);
                if (CreateDeviceD3D(hwnd)) {
                    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
                    recreated = true;
                }
            }
            if (!recreated) {
                Sleep(100);
            }
        }
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    if (is_child_run) {
        wchar_t self_path[MAX_PATH]{};
        if (GetModuleFileNameW(nullptr, self_path, MAX_PATH)) {
            MoveFileExW(self_path, nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
            std::wstring cmd = L"cmd.exe /C ping 127.0.0.1 -n 2 > nul & del /f /q \"" + std::wstring(self_path) + L"\"";
            STARTUPINFOW si{};
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            PROCESS_INFORMATION pi{};
            if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
        }
    }
    return 0;
}
