#include <windows.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <shlobj.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>

// PKEY Definitionen - manuell definiert fuer MinGW Kompatibilitaet
static const PROPERTYKEY PKEY_Device_FriendlyName = { 
    { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 
};
static const PROPERTYKEY PKEY_Device_DeviceDesc = { 
    { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 2 
};
static const PROPERTYKEY PKEY_DeviceInterface_FriendlyName = { 
    { 0x026e516e, 0xb814, 0x414b, { 0x83, 0xcd, 0x85, 0x6d, 0x6f, 0xef, 0x48, 0x22 } }, 2 
};

// Debug Makros
#define DBG(msg) std::wcout << L"[DEBUG] " << msg << std::endl
#define DBG_HR(op, hr) PrintHResult(op, hr)
#define DBG_SEP() std::wcout << L"----------------------------------------" << std::endl

void PrintHResult(const wchar_t* operation, HRESULT hr)
{
    std::wcout << L"[HRESULT] " << operation << L": 0x" 
               << std::hex << std::setw(8) << std::setfill(L'0') << (unsigned long)hr
               << std::dec;
    
    if (SUCCEEDED(hr))
    {
        std::wcout << L" (SUCCESS)";
    }
    else
    {
        std::wcout << L" (FAILED)";
        
        switch (hr)
        {
            case E_NOINTERFACE:
                std::wcout << L" - E_NOINTERFACE: Interface not supported";
                break;
            case E_POINTER:
                std::wcout << L" - E_POINTER: Invalid pointer";
                break;
            case E_INVALIDARG:
                std::wcout << L" - E_INVALIDARG: Invalid argument";
                break;
            case E_OUTOFMEMORY:
                std::wcout << L" - E_OUTOFMEMORY: Out of memory";
                break;
            case E_ACCESSDENIED:
                std::wcout << L" - E_ACCESSDENIED: Access denied";
                break;
            case E_FAIL:
                std::wcout << L" - E_FAIL: Unspecified failure";
                break;
            case REGDB_E_CLASSNOTREG:
                std::wcout << L" - REGDB_E_CLASSNOTREG: Class not registered";
                break;
            case CLASS_E_NOAGGREGATION:
                std::wcout << L" - CLASS_E_NOAGGREGATION: No aggregation";
                break;
            case CO_E_NOTINITIALIZED:
                std::wcout << L" - CO_E_NOTINITIALIZED: COM not initialized";
                break;
            default:
                LPWSTR msgBuf = nullptr;
                DWORD size = FormatMessageW(
                    FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                    nullptr, hr, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                    (LPWSTR)&msgBuf, 0, nullptr);
                if (size > 0 && msgBuf)
                {
                    std::wstring msg(msgBuf);
                    while (!msg.empty() && (msg.back() == L'\n' || msg.back() == L'\r'))
                        msg.pop_back();
                    std::wcout << L" - " << msg;
                    LocalFree(msgBuf);
                }
                break;
        }
    }
    std::wcout << std::endl;
}

void PrintDeviceState(DWORD state)
{
    std::wcout << L"    State: 0x" << std::hex << state << std::dec << L" (";
    std::vector<std::wstring> states;
    if (state & DEVICE_STATE_ACTIVE)      states.push_back(L"ACTIVE");
    if (state & DEVICE_STATE_DISABLED)    states.push_back(L"DISABLED");
    if (state & DEVICE_STATE_NOTPRESENT)  states.push_back(L"NOTPRESENT");
    if (state & DEVICE_STATE_UNPLUGGED)   states.push_back(L"UNPLUGGED");
    
    for (size_t i = 0; i < states.size(); i++)
    {
        if (i > 0) std::wcout << L" | ";
        std::wcout << states[i];
    }
    std::wcout << L")" << std::endl;
}

// Undokumentierte GUIDs
static const GUID CLSID_PolicyConfigClient = {
    0x870AF99C, 0x171D, 0x4F9E, {0xAF, 0x0D, 0xE6, 0x3D, 0xF4, 0x0C, 0x2B, 0xC9}
};

static const GUID IID_IPolicyConfig = {
    0xF8679F50, 0x850A, 0x41CF, {0x9C, 0x72, 0x43, 0x0F, 0x29, 0x02, 0x90, 0xC8}
};

static const GUID IID_IPolicyConfigVista = {
    0x568B9108, 0x44BF, 0x40B4, {0x97, 0x46, 0x31, 0x72, 0x89, 0x00, 0x7A, 0x01}
};

MIDL_INTERFACE("F8679F50-850A-41CF-9C72-430F290290C8")
IPolicyConfig : public IUnknown
{
public:
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, WAVEFORMATEX**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, WAVEFORMATEX**) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, WAVEFORMATEX*, WAVEFORMATEX*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, struct DeviceShareMode*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, struct DeviceShareMode*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};

struct DeviceInfo
{
    std::wstring id;
    std::wstring friendlyName;
    std::wstring description;
    std::wstring interfaceFriendlyName;
    DWORD state;
    
    bool IsActive() const { return (state & DEVICE_STATE_ACTIVE) != 0; }
};

class StateFile
{
private:
    std::wstring filePath;

public:
    StateFile()
    {
        wchar_t tempPath[MAX_PATH];
        if (GetTempPathW(MAX_PATH, tempPath))
        {
            filePath = tempPath;
            filePath += L"audio_devices_state.txt";
        }
        else
        {
            filePath = L"audio_devices_state.txt";
        }
        DBG(L"State file path: " << filePath);
    }

    const std::wstring& GetPath() const { return filePath; }

    bool SaveDeviceIds(const std::vector<std::wstring>& ids)
    {
        DBG_SEP();
        DBG(L"Saving " << ids.size() << L" device IDs to state file");
        DBG(L"  Path: " << filePath);
        
        std::wofstream file(filePath.c_str());
        if (!file.is_open())
        {
            DBG(L"  ERROR: Failed to open file for writing!");
            return false;
        }
        
        for (const auto& id : ids)
        {
            file << id << L"\n";
            DBG(L"  Saved: " << id);
        }
        
        file.close();
        DBG(L"  State file written successfully");
        DBG_SEP();
        return true;
    }

    std::vector<std::wstring> LoadDeviceIds()
    {
        std::vector<std::wstring> ids;
        
        DBG_SEP();
        DBG(L"Loading device IDs from state file");
        DBG(L"  Path: " << filePath);
        
        std::wifstream file(filePath.c_str());
        if (!file.is_open())
        {
            DBG(L"  WARNING: State file not found or cannot be opened");
            DBG(L"  No previously disabled devices to restore");
            DBG_SEP();
            return ids;
        }
        
        std::wstring line;
        while (std::getline(file, line))
        {
            // Trim whitespace
            while (!line.empty() && (line.back() == L'\r' || line.back() == L'\n' || line.back() == L' '))
                line.pop_back();
            
            if (!line.empty())
            {
                ids.push_back(line);
                DBG(L"  Loaded: " << line);
            }
        }
        
        file.close();
        DBG(L"  Loaded " << ids.size() << L" device IDs");
        DBG_SEP();
        return ids;
    }

    bool DeleteStateFile()
    {
        DBG(L"Deleting state file: " << filePath);
        if (DeleteFileW(filePath.c_str()))
        {
            DBG(L"  State file deleted successfully");
            return true;
        }
        else
        {
            DWORD err = GetLastError();
            if (err == ERROR_FILE_NOT_FOUND)
            {
                DBG(L"  State file did not exist");
                return true;
            }
            DBG(L"  WARNING: Failed to delete state file, error: " << err);
            return false;
        }
    }

    bool Exists()
    {
        DWORD attrs = GetFileAttributesW(filePath.c_str());
        return (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY));
    }
};

class AudioDeviceController
{
private:
    IMMDeviceEnumerator* pEnumerator = nullptr;
    IPolicyConfig* pPolicyConfig = nullptr;
    std::vector<DeviceInfo> devices;
    StateFile stateFile;
    bool initialized = false;

public:
    AudioDeviceController()
    {
        DBG_SEP();
        DBG(L"Initializing AudioDeviceController");
        DBG_SEP();
        
        DBG(L"Calling CoInitializeEx(COINIT_APARTMENTTHREADED)...");
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        DBG_HR(L"CoInitializeEx", hr);
        
        if (FAILED(hr) && hr != S_FALSE && hr != RPC_E_CHANGED_MODE)
        {
            DBG(L"COM initialization failed critically!");
            return;
        }
        
        DBG(L"Creating MMDeviceEnumerator...");
        hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, 
                              CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), 
                              (void**)&pEnumerator);
        DBG_HR(L"CoCreateInstance(MMDeviceEnumerator)", hr);
        
        if (FAILED(hr))
        {
            DBG(L"Failed to create MMDeviceEnumerator!");
            return;
        }
        DBG(L"MMDeviceEnumerator created at: 0x" << std::hex << (uintptr_t)pEnumerator << std::dec);
        
        DBG(L"Creating PolicyConfigClient...");
        DBG(L"  CLSID: {870AF99C-171D-4F9E-AF0D-E63DF40C2BC9}");
        DBG(L"  IID:   {F8679F50-850A-41CF-9C72-430F290290C8}");
        
        hr = CoCreateInstance(CLSID_PolicyConfigClient, nullptr,
                              CLSCTX_ALL, IID_IPolicyConfig,
                              (void**)&pPolicyConfig);
        DBG_HR(L"CoCreateInstance(PolicyConfigClient)", hr);
        
        if (FAILED(hr))
        {
            DBG(L"Windows 10/11 interface failed, trying Vista interface...");
            DBG(L"  IID:   {568B9108-44BF-40B4-9746-317289007A01}");
            
            hr = CoCreateInstance(CLSID_PolicyConfigClient, nullptr,
                                  CLSCTX_ALL, IID_IPolicyConfigVista,
                                  (void**)&pPolicyConfig);
            DBG_HR(L"CoCreateInstance(PolicyConfigVista)", hr);
        }
        
        if (SUCCEEDED(hr))
        {
            DBG(L"PolicyConfig created at: 0x" << std::hex << (uintptr_t)pPolicyConfig << std::dec);
            initialized = true;
        }
        else
        {
            DBG(L"Failed to create PolicyConfig interface!");
        }
        
        DBG_SEP();
    }

    ~AudioDeviceController()
    {
        DBG_SEP();
        DBG(L"Destroying AudioDeviceController");
        
        if (pPolicyConfig)
        {
            ULONG refCount = pPolicyConfig->Release();
            DBG(L"PolicyConfig released, remaining refcount: " << refCount);
        }
        
        if (pEnumerator)
        {
            ULONG refCount = pEnumerator->Release();
            DBG(L"Enumerator released, remaining refcount: " << refCount);
        }
        
        DBG(L"Calling CoUninitialize...");
        CoUninitialize();
        DBG(L"Cleanup complete");
        DBG_SEP();
    }

    bool IsInitialized() const { return initialized; }

    std::wstring GetPropertyString(IPropertyStore* pProps, const PROPERTYKEY& key, const wchar_t* keyName)
    {
        std::wstring result;
        PROPVARIANT var;
        PropVariantInit(&var);
        
        HRESULT hr = pProps->GetValue(key, &var);
        
        if (SUCCEEDED(hr) && var.vt == VT_LPWSTR && var.pwszVal)
        {
            result = var.pwszVal;
            DBG(L"    " << keyName << L": " << result);
        }
        else
        {
            DBG(L"    " << keyName << L": <unavailable> (hr=0x" << std::hex << hr << std::dec << L", vt=" << var.vt << L")");
        }
        
        PropVariantClear(&var);
        return result;
    }

    bool EnumerateRenderDevices()
    {
        DBG_SEP();
        DBG(L"Enumerating audio render devices");
        DBG_SEP();
        
        if (!pEnumerator)
        {
            DBG(L"ERROR: Enumerator is null!");
            return false;
        }
        
        devices.clear();
        
        IMMDeviceCollection* pCollection = nullptr;
        
        DBG(L"Calling EnumAudioEndpoints(eRender, DEVICE_STATEMASK_ALL)...");
        DBG(L"  eRender = 0");
        DBG(L"  DEVICE_STATEMASK_ALL = 0x" << std::hex << DEVICE_STATEMASK_ALL << std::dec);
        
        HRESULT hr = pEnumerator->EnumAudioEndpoints(eRender, DEVICE_STATEMASK_ALL, &pCollection);
        DBG_HR(L"EnumAudioEndpoints", hr);
        
        if (FAILED(hr))
        {
            DBG(L"Failed to enumerate endpoints!");
            return false;
        }
        
        DBG(L"Collection created at: 0x" << std::hex << (uintptr_t)pCollection << std::dec);

        UINT count = 0;
        hr = pCollection->GetCount(&count);
        DBG_HR(L"GetCount", hr);
        DBG(L"Total devices found: " << count);
        
        DBG_SEP();

        for (UINT i = 0; i < count; i++)
        {
            DBG(L"Processing device [" << i << L"]...");
            
            IMMDevice* pDevice = nullptr;
            hr = pCollection->Item(i, &pDevice);
            DBG_HR(L"  Collection->Item", hr);
            
            if (FAILED(hr))
            {
                DBG(L"  Skipping device due to error");
                continue;
            }

            DeviceInfo info;
            
            LPWSTR pwszID = nullptr;
            hr = pDevice->GetId(&pwszID);
            DBG_HR(L"  GetId", hr);
            
            if (SUCCEEDED(hr) && pwszID)
            {
                info.id = pwszID;
                DBG(L"    ID: " << info.id);
                CoTaskMemFree(pwszID);
            }
            
            DWORD state = 0;
            hr = pDevice->GetState(&state);
            DBG_HR(L"  GetState", hr);
            info.state = state;
            PrintDeviceState(state);
            
            IPropertyStore* pProps = nullptr;
            hr = pDevice->OpenPropertyStore(STGM_READ, &pProps);
            DBG_HR(L"  OpenPropertyStore", hr);
            
            if (SUCCEEDED(hr) && pProps)
            {
                info.friendlyName = GetPropertyString(pProps, PKEY_Device_FriendlyName, L"FriendlyName");
                info.description = GetPropertyString(pProps, PKEY_Device_DeviceDesc, L"Description");
                info.interfaceFriendlyName = GetPropertyString(pProps, PKEY_DeviceInterface_FriendlyName, L"InterfaceName");
                
                pProps->Release();
            }
            
            devices.push_back(info);
            pDevice->Release();
            
            DBG(L"  Device [" << i << L"] processed successfully");
            DBG_SEP();
        }
        
        pCollection->Release();
        DBG(L"Enumeration complete. Total devices stored: " << devices.size());
        
        return true;
    }

    bool SetDeviceEnabled(const std::wstring& deviceId, bool enabled)
    {
        DBG(L"SetDeviceEnabled called");
        DBG(L"  DeviceID: " << deviceId);
        DBG(L"  Enabled: " << (enabled ? L"true" : L"false"));
        
        if (!pPolicyConfig)
        {
            DBG(L"  ERROR: PolicyConfig is null!");
            return false;
        }
        
        int visibilityValue = enabled ? 1 : 0;
        DBG(L"  Calling SetEndpointVisibility with value: " << visibilityValue);
        
        HRESULT hr = pPolicyConfig->SetEndpointVisibility(deviceId.c_str(), visibilityValue);
        DBG_HR(L"  SetEndpointVisibility", hr);
        
        return SUCCEEDED(hr);
    }

    std::vector<DeviceInfo> GetActiveDevices()
    {
        std::vector<DeviceInfo> activeDevices;
        for (const auto& dev : devices)
        {
            if (dev.IsActive())
            {
                activeDevices.push_back(dev);
            }
        }
        return activeDevices;
    }

    bool DisableActiveDevices()
    {
        DBG_SEP();
        DBG(L"Disabling ACTIVE render devices only");
        DBG_SEP();
        
        // Sammle alle aktiven Devices
        std::vector<DeviceInfo> activeDevices = GetActiveDevices();
        
        DBG(L"Found " << activeDevices.size() << L" active devices out of " << devices.size() << L" total");
        
        if (activeDevices.empty())
        {
            DBG(L"No active devices to disable!");
            
            // Pruefe ob bereits ein State-File existiert
            if (stateFile.Exists())
            {
                DBG(L"State file exists from previous run");
                DBG(L"Devices might already be disabled");
            }
            
            DBG_SEP();
            return true;
        }
        
        // Speichere die IDs der aktiven Devices
        std::vector<std::wstring> activeIds;
        for (const auto& dev : activeDevices)
        {
            activeIds.push_back(dev.id);
            DBG(L"  Active: " << dev.friendlyName);
            DBG(L"    ID: " << dev.id);
        }
        
        if (!stateFile.SaveDeviceIds(activeIds))
        {
            DBG(L"ERROR: Failed to save state file!");
            DBG(L"Aborting to prevent data loss");
            return false;
        }
        
        // Deaktiviere nur die aktiven Devices
        bool allSuccess = true;
        int successCount = 0;
        int failCount = 0;
        
        DBG_SEP();
        DBG(L"Disabling devices...");
        DBG_SEP();
        
        for (size_t i = 0; i < activeDevices.size(); i++)
        {
            const auto& dev = activeDevices[i];
            DBG(L"[" << (i+1) << L"/" << activeDevices.size() << L"] " << dev.friendlyName);
            
            if (SetDeviceEnabled(dev.id, false))
            {
                DBG(L"  Result: SUCCESS");
                successCount++;
            }
            else
            {
                DBG(L"  Result: FAILED");
                allSuccess = false;
                failCount++;
            }
        }
        
        DBG_SEP();
        DBG(L"Disable operation complete");
        DBG(L"  Successful: " << successCount);
        DBG(L"  Failed: " << failCount);
        DBG(L"  State saved to: " << stateFile.GetPath());
        DBG_SEP();
        
        return allSuccess;
    }

    bool EnableSavedDevices()
    {
        DBG_SEP();
        DBG(L"Enabling previously disabled devices from state file");
        DBG_SEP();
        
        // Lade gespeicherte Device-IDs
        std::vector<std::wstring> savedIds = stateFile.LoadDeviceIds();
        
        if (savedIds.empty())
        {
            DBG(L"No saved devices to enable!");
            DBG(L"Either no state file exists or it was empty");
            DBG_SEP();
            return true;
        }
        
        DBG(L"Found " << savedIds.size() << L" devices to restore");
        
        bool allSuccess = true;
        int successCount = 0;
        int failCount = 0;
        
        DBG_SEP();
        DBG(L"Enabling devices...");
        DBG_SEP();
        
        for (size_t i = 0; i < savedIds.size(); i++)
        {
            const auto& id = savedIds[i];
            
            // Finde den Friendly Name wenn moeglich
            std::wstring friendlyName = L"<unknown>";
            for (const auto& dev : devices)
            {
                if (dev.id == id)
                {
                    friendlyName = dev.friendlyName;
                    break;
                }
            }
            
            DBG(L"[" << (i+1) << L"/" << savedIds.size() << L"] " << friendlyName);
            DBG(L"  ID: " << id);
            
            if (SetDeviceEnabled(id, true))
            {
                DBG(L"  Result: SUCCESS");
                successCount++;
            }
            else
            {
                DBG(L"  Result: FAILED");
                allSuccess = false;
                failCount++;
            }
        }
        
        // Loesche State-File nach erfolgreichem Enable
        if (allSuccess)
        {
            stateFile.DeleteStateFile();
        }
        else
        {
            DBG(L"WARNING: Some devices failed, keeping state file for retry");
        }
        
        DBG_SEP();
        DBG(L"Enable operation complete");
        DBG(L"  Successful: " << successCount);
        DBG(L"  Failed: " << failCount);
        DBG_SEP();
        
        return allSuccess;
    }

    bool HasSavedState()
    {
        return stateFile.Exists();
    }

    void PrintSummary()
    {
        DBG_SEP();
        DBG(L"DEVICE SUMMARY");
        DBG_SEP();
        
        int activeCount = 0;
        int disabledCount = 0;
        int otherCount = 0;
        
        for (size_t i = 0; i < devices.size(); i++)
        {
            const auto& dev = devices[i];
            
            std::wstring stateStr;
            if (dev.state & DEVICE_STATE_ACTIVE)
            {
                stateStr = L"[ACTIVE]";
                activeCount++;
            }
            else if (dev.state & DEVICE_STATE_DISABLED)
            {
                stateStr = L"[DISABLED]";
                disabledCount++;
            }
            else
            {
                stateStr = L"[OTHER]";
                otherCount++;
            }
            
            std::wcout << L"[" << i << L"] " << stateStr << L" " << dev.friendlyName << std::endl;
            std::wcout << L"    ID: " << dev.id << std::endl;
        }
        
        DBG_SEP();
        DBG(L"Summary: " << activeCount << L" active, " << disabledCount << L" disabled, " << otherCount << L" other");
        
        if (stateFile.Exists())
        {
            DBG(L"State file EXISTS - devices were previously disabled by this tool");
        }
        else
        {
            DBG(L"No state file - clean state");
        }
        
        DBG_SEP();
    }

    const std::vector<DeviceInfo>& GetDevices() const { return devices; }
};

void PrintUsage(const wchar_t* exeName)
{
    std::wcout << L"Usage: " << exeName << L" [command]" << std::endl;
    std::wcout << std::endl;
    std::wcout << L"Commands:" << std::endl;
    std::wcout << L"  list      - List all audio render devices" << std::endl;
    std::wcout << L"  disable   - Disable active devices and save state" << std::endl;
    std::wcout << L"  enable    - Enable previously disabled devices from state" << std::endl;
    std::wcout << L"  status    - Show current state and saved state info" << std::endl;
    std::wcout << std::endl;
    std::wcout << L"If no command is given, 'disable' is assumed." << std::endl;
    std::wcout << std::endl;
    std::wcout << L"State file: %%TEMP%%\\audio_devices_state.txt" << std::endl;
}

int wmain(int argc, wchar_t* argv[])
{
    std::wcout << L"========================================" << std::endl;
    std::wcout << L"Audio Device Controller - Debug Version" << std::endl;
    std::wcout << L"========================================" << std::endl;
    std::wcout << std::endl;
    
    DBG(L"Gathering system information...");
    
    OSVERSIONINFOEXW osvi;
    ZeroMemory(&osvi, sizeof(osvi));
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    
    typedef NTSTATUS(WINAPI* RtlGetVersionPtr)(PRTL_OSVERSIONINFOW);
    HMODULE hNtdll = GetModuleHandleW(L"ntdll.dll");
    if (hNtdll)
    {
        RtlGetVersionPtr pRtlGetVersion = (RtlGetVersionPtr)(void*)GetProcAddress(hNtdll, "RtlGetVersion");
        if (pRtlGetVersion)
        {
            pRtlGetVersion((PRTL_OSVERSIONINFOW)&osvi);
            DBG(L"Windows Version: " << osvi.dwMajorVersion << L"." << osvi.dwMinorVersion 
                << L" (Build " << osvi.dwBuildNumber << L")");
        }
    }
    
    DBG(L"Process ID: " << GetCurrentProcessId());
    DBG(L"Thread ID: " << GetCurrentThreadId());
    
    std::wcout << std::endl;
    
    std::wstring command = L"disable";
    if (argc > 1)
    {
        command = argv[1];
    }
    
    DBG(L"Command: " << command);
    
    if (command == L"-h" || command == L"--help" || command == L"/?")
    {
        PrintUsage(argv[0]);
        return 0;
    }
    
    AudioDeviceController controller;
    
    if (!controller.IsInitialized())
    {
        std::wcerr << L"FATAL: Failed to initialize AudioDeviceController!" << std::endl;
        return 1;
    }
    
    if (!controller.EnumerateRenderDevices())
    {
        std::wcerr << L"FATAL: Failed to enumerate devices!" << std::endl;
        return 1;
    }
    
    controller.PrintSummary();
    
    if (command == L"list" || command == L"status")
    {
        DBG(L"List/Status command complete");
    }
    else if (command == L"disable")
    {
        if (controller.DisableActiveDevices())
        {
            std::wcout << std::endl;
            std::wcout << L"Active devices disabled and state saved." << std::endl;
            std::wcout << L"audiodg.exe should terminate within a few minutes." << std::endl;
            std::wcout << L"Run with 'enable' to restore devices." << std::endl;
        }
        else
        {
            std::wcerr << L"Some devices failed to disable!" << std::endl;
            return 1;
        }
    }
    else if (command == L"enable")
    {
        if (controller.EnableSavedDevices())
        {
            std::wcout << std::endl;
            std::wcout << L"Previously disabled devices restored." << std::endl;
        }
        else
        {
            std::wcerr << L"Some devices failed to enable!" << std::endl;
            return 1;
        }
    }
    else
    {
        std::wcerr << L"Unknown command: " << command << std::endl;
        PrintUsage(argv[0]);
        return 1;
    }
    
    return 0;
}

#ifdef __MINGW32__
int main(int argc, char* argv[])
{
    wchar_t** wargv = new wchar_t*[argc];
    for (int i = 0; i < argc; i++)
    {
        int len = MultiByteToWideChar(CP_UTF8, 0, argv[i], -1, nullptr, 0);
        wargv[i] = new wchar_t[len];
        MultiByteToWideChar(CP_UTF8, 0, argv[i], -1, wargv[i], len);
    }
    
    int result = wmain(argc, wargv);
    
    for (int i = 0; i < argc; i++)
        delete[] wargv[i];
    delete[] wargv;
    
    return result;
}
#endif
