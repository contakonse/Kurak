#include "RegistryManager.h"
#include <fstream>

namespace Kurak {

    RegistryManager::RegistryManager() = default;
    RegistryManager::~RegistryManager() = default;

    Result RegistryManager::GetStringValue(HKEY hKey, const String& subKey, const String& valueName, String& value) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_READ);
        if (!result.IsSuccess()) {
            return result;
        }

        DWORD dataSize = 0;
        DWORD valueType;
        
        // Get the size of the value
        LONG status = RegQueryValueExW(hOpenKey, valueName.c_str(), nullptr, &valueType, nullptr, &dataSize);
        if (status != ERROR_SUCCESS) {
            RegCloseKey(hOpenKey);
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        if (valueType != REG_SZ && valueType != REG_EXPAND_SZ) {
            RegCloseKey(hOpenKey);
            return Result(ResultCode::RegistryError, L"Value is not a string type");
        }

        // Allocate buffer and read the value
        std::vector<wchar_t> buffer(dataSize / sizeof(wchar_t) + 1);
        status = RegQueryValueExW(hOpenKey, valueName.c_str(), nullptr, &valueType, 
                                  reinterpret_cast<LPBYTE>(buffer.data()), &dataSize);
        
        RegCloseKey(hOpenKey);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        value = buffer.data();
        return Result();
    }

    Result RegistryManager::SetStringValue(HKEY hKey, const String& subKey, const String& valueName, const String& value) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_WRITE);
        if (!result.IsSuccess()) {
            return result;
        }

        DWORD dataSize = static_cast<DWORD>((value.length() + 1) * sizeof(wchar_t));
        LONG status = RegSetValueExW(hOpenKey, valueName.c_str(), 0, REG_SZ, 
                                     reinterpret_cast<const BYTE*>(value.c_str()), dataSize);
        
        RegCloseKey(hOpenKey);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        return Result();
    }

    Result RegistryManager::GetDwordValue(HKEY hKey, const String& subKey, const String& valueName, DWORD& value) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_READ);
        if (!result.IsSuccess()) {
            return result;
        }

        DWORD dataSize = sizeof(DWORD);
        DWORD valueType;
        
        LONG status = RegQueryValueExW(hOpenKey, valueName.c_str(), nullptr, &valueType, 
                                       reinterpret_cast<LPBYTE>(&value), &dataSize);
        
        RegCloseKey(hOpenKey);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        if (valueType != REG_DWORD) {
            return Result(ResultCode::RegistryError, L"Value is not a DWORD type");
        }

        return Result();
    }

    Result RegistryManager::SetDwordValue(HKEY hKey, const String& subKey, const String& valueName, DWORD value) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_WRITE);
        if (!result.IsSuccess()) {
            return result;
        }

        LONG status = RegSetValueExW(hOpenKey, valueName.c_str(), 0, REG_DWORD, 
                                     reinterpret_cast<const BYTE*>(&value), sizeof(DWORD));
        
        RegCloseKey(hOpenKey);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        return Result();
    }

    Result RegistryManager::GetBinaryValue(HKEY hKey, const String& subKey, const String& valueName, std::vector<BYTE>& value) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_READ);
        if (!result.IsSuccess()) {
            return result;
        }

        DWORD dataSize = 0;
        DWORD valueType;
        
        // Get the size of the value
        LONG status = RegQueryValueExW(hOpenKey, valueName.c_str(), nullptr, &valueType, nullptr, &dataSize);
        if (status != ERROR_SUCCESS) {
            RegCloseKey(hOpenKey);
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        if (valueType != REG_BINARY) {
            RegCloseKey(hOpenKey);
            return Result(ResultCode::RegistryError, L"Value is not a binary type");
        }

        // Allocate buffer and read the value
        value.resize(dataSize);
        status = RegQueryValueExW(hOpenKey, valueName.c_str(), nullptr, &valueType, 
                                  value.data(), &dataSize);
        
        RegCloseKey(hOpenKey);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        return Result();
    }

    Result RegistryManager::CreateKey(HKEY hKey, const String& subKey) {
        HKEY hNewKey;
        DWORD disposition;
        
        LONG status = RegCreateKeyExW(hKey, subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
                                      KEY_ALL_ACCESS, nullptr, &hNewKey, &disposition);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        RegCloseKey(hNewKey);
        return Result();
    }

    Result RegistryManager::DeleteKey(HKEY hKey, const String& subKey) {
        LONG status = RegDeleteKeyW(hKey, subKey.c_str());
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        return Result();
    }

    Result RegistryManager::KeyExists(HKEY hKey, const String& subKey) {
        HKEY hOpenKey;
        LONG status = RegOpenKeyExW(hKey, subKey.c_str(), 0, KEY_READ, &hOpenKey);
        
        if (status == ERROR_SUCCESS) {
            RegCloseKey(hOpenKey);
            return Result();
        } else if (status == ERROR_FILE_NOT_FOUND) {
            return Result(ResultCode::NotFound, L"Key does not exist");
        } else {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }
    }

    Result RegistryManager::ValueExists(HKEY hKey, const String& subKey, const String& valueName) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_READ);
        if (!result.IsSuccess()) {
            return result;
        }

        DWORD valueType;
        LONG status = RegQueryValueExW(hOpenKey, valueName.c_str(), nullptr, &valueType, nullptr, nullptr);
        
        RegCloseKey(hOpenKey);
        
        if (status == ERROR_SUCCESS) {
            return Result();
        } else if (status == ERROR_FILE_NOT_FOUND) {
            return Result(ResultCode::NotFound, L"Value does not exist");
        } else {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }
    }

    Result RegistryManager::EnumerateKeys(HKEY hKey, const String& subKey, std::vector<String>& keyNames) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_READ);
        if (!result.IsSuccess()) {
            return result;
        }

        keyNames.clear();
        DWORD index = 0;
        wchar_t keyName[MAX_PATH];
        DWORD keyNameSize;

        while (true) {
            keyNameSize = MAX_PATH;
            LONG status = RegEnumKeyExW(hOpenKey, index, keyName, &keyNameSize, nullptr, nullptr, nullptr, nullptr);
            
            if (status == ERROR_NO_MORE_ITEMS) {
                break;
            } else if (status != ERROR_SUCCESS) {
                RegCloseKey(hOpenKey);
                return Result(ResultCode::RegistryError, GetErrorString(status));
            }

            keyNames.emplace_back(keyName);
            index++;
        }

        RegCloseKey(hOpenKey);
        return Result();
    }

    Result RegistryManager::EnumerateValues(HKEY hKey, const String& subKey, std::vector<String>& valueNames) {
        HKEY hOpenKey;
        Result result = OpenKey(hKey, subKey, hOpenKey, KEY_READ);
        if (!result.IsSuccess()) {
            return result;
        }

        valueNames.clear();
        DWORD index = 0;
        wchar_t valueName[MAX_PATH];
        DWORD valueNameSize;

        while (true) {
            valueNameSize = MAX_PATH;
            LONG status = RegEnumValueW(hOpenKey, index, valueName, &valueNameSize, nullptr, nullptr, nullptr, nullptr);
            
            if (status == ERROR_NO_MORE_ITEMS) {
                break;
            } else if (status != ERROR_SUCCESS) {
                RegCloseKey(hOpenKey);
                return Result(ResultCode::RegistryError, GetErrorString(status));
            }

            valueNames.emplace_back(valueName);
            index++;
        }

        RegCloseKey(hOpenKey);
        return Result();
    }

    Result RegistryManager::GetSteamInstallPath(String& installPath) {
        // Try HKEY_LOCAL_MACHINE first
        Result result = GetStringValue(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath", installPath);
        
        if (!result.IsSuccess()) {
            // Try HKEY_CURRENT_USER
            result = GetStringValue(HKEY_CURRENT_USER, L"SOFTWARE\\Valve\\Steam", L"SteamPath", installPath);
        }
        
        return result;
    }

    Result RegistryManager::OpenKey(HKEY hKey, const String& subKey, HKEY& resultKey, REGSAM access) {
        LONG status = RegOpenKeyExW(hKey, subKey.c_str(), 0, access, &resultKey);
        
        if (status != ERROR_SUCCESS) {
            return Result(ResultCode::RegistryError, GetErrorString(status));
        }

        return Result();
    }

    String RegistryManager::GetErrorString(DWORD errorCode) {
        wchar_t* buffer = nullptr;
        DWORD size = FormatMessageW(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr, errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            reinterpret_cast<LPWSTR>(&buffer), 0, nullptr
        );

        if (buffer) {
            String result(buffer, size);
            LocalFree(buffer);
            return result;
        }

        return L"Unknown registry error: " + std::to_wstring(errorCode);
    }
}
