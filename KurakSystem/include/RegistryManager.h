#pragma once

#include "Common.h"
#include <windows.h>

namespace Kurak {

    class KURAK_API RegistryManager {
    public:
        RegistryManager();
        ~RegistryManager();

        // String value operations
        Result GetStringValue(HKEY hKey, const String& subKey, const String& valueName, String& value);
        Result SetStringValue(HKEY hKey, const String& subKey, const String& valueName, const String& value);
        Result DeleteStringValue(HKEY hKey, const String& subKey, const String& valueName);
        
        // DWORD value operations
        Result GetDwordValue(HKEY hKey, const String& subKey, const String& valueName, DWORD& value);
        Result SetDwordValue(HKEY hKey, const String& subKey, const String& valueName, DWORD value);
        Result DeleteDwordValue(HKEY hKey, const String& subKey, const String& valueName);
        
        // Binary value operations
        Result GetBinaryValue(HKEY hKey, const String& subKey, const String& valueName, std::vector<BYTE>& value);
        Result SetBinaryValue(HKEY hKey, const String& subKey, const String& valueName, const std::vector<BYTE>& value);
        Result DeleteBinaryValue(HKEY hKey, const String& subKey, const String& valueName);
        
        // Key operations
        Result CreateKey(HKEY hKey, const String& subKey);
        Result DeleteKey(HKEY hKey, const String& subKey);
        Result KeyExists(HKEY hKey, const String& subKey);
        Result ValueExists(HKEY hKey, const String& subKey, const String& valueName);
        
        // Enumeration operations
        Result EnumerateKeys(HKEY hKey, const String& subKey, std::vector<String>& keyNames);
        Result EnumerateValues(HKEY hKey, const String& subKey, std::vector<String>& valueNames);
        
        // Steam-specific registry operations
        Result GetSteamInstallPath(String& installPath);
        Result GetSteamUserDataPath(String& userDataPath);
        Result GetSteamLibraryPaths(std::vector<String>& libraryPaths);
        Result SetSteamLibraryPath(const String& libraryPath);
        
        // Helper methods
        Result BackupKey(HKEY hKey, const String& subKey, const String& backupPath);
        Result RestoreKey(HKEY hKey, const String& subKey, const String& backupPath);

    private:
        Result OpenKey(HKEY hKey, const String& subKey, HKEY& resultKey, REGSAM access = KEY_READ);
        Result GetValueType(HKEY hKey, const String& subKey, const String& valueName, DWORD& valueType);
        String GetErrorString(DWORD errorCode);
        
        // Steam-specific helper methods
        Result GetSteamRegistryPath(String& path);
        Result ParseSteamLibraryPaths(const String& registryValue, std::vector<String>& libraryPaths);
    };
}
