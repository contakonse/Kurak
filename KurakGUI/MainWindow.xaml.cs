using System;
using System.Collections.ObjectModel;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using Serilog;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;

namespace Kurak
{
    public partial class MainWindow : Window
    {
        private readonly ObservableCollection<LaunchSessionViewModel> _launchHistory;
        private readonly ObservableCollection<EnvironmentVariableViewModel> _environmentVariables;
        private bool _steamDetected = false;
        private bool _steamRunning = false;

        public MainWindow()
        {
            InitializeComponent();
            InitializeData();
            InitializeUI();
            _ = Task.Run(InitializeAsync);
        }

        private void InitializeData()
        {
            _launchHistory = new ObservableCollection<LaunchSessionViewModel>();
            _environmentVariables = new ObservableCollection<EnvironmentVariableViewModel>();
            
            LaunchHistoryGrid.ItemsSource = _launchHistory;
            EnvironmentVariablesGrid.ItemsSource = _environmentVariables;
        }

        private void InitializeUI()
        {
            // Initialize environment variables with defaults
            _environmentVariables.Add(new EnvironmentVariableViewModel("STEAM_COMPAT_USE_WINED3D", "1"));
            _environmentVariables.Add(new EnvironmentVariableViewModel("STEAM_COMPAT_FORCE_32BIT", "0"));
            
            UpdateStatus("Initializing...", MaterialDesignThemes.Wpf.PackIconKind.Information);
        }

        private async Task InitializeAsync()
        {
            try
            {
                UpdateStatus("Detecting Steam installation...", MaterialDesignThemes.Wpf.PackIconKind.Information);
                
                // Detect Steam installation
                string steamPath = await DetectSteamInstallation();
                _steamDetected = !string.IsNullOrEmpty(steamPath);
                
                Dispatcher.Invoke(() =>
                {
                    if (_steamDetected)
                    {
                        SteamPathText.Text = $"Path: {steamPath}";
                        EnableLaunchButtons(true);
                        UpdateStatus("Steam detected successfully", MaterialDesignThemes.Wpf.PackIconKind.CheckCircle);
                    }
                    else
                    {
                        SteamPathText.Text = "Path: Not detected";
                        EnableLaunchButtons(false);
                        UpdateStatus("Steam not detected - please configure manually", MaterialDesignThemes.Wpf.PackIconKind.Warning);
                    }
                    
                    // Check if Steam is currently running
                    _ = Task.Run(CheckSteamStatus);
                });

                // Load launch history
                await LoadLaunchHistory();
                
                // Start monitoring Steam status
                _ = Task.Run(MonitorSteamStatus);
                
                UpdateStatus("Ready", MaterialDesignThemes.Wpf.PackIconKind.CheckCircle);
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to initialize main window");
                UpdateStatus($"Error: {ex.Message}", MaterialDesignThemes.Wpf.PackIconKind.Error);
            }
        }
        
        private async Task<string> DetectSteamInstallation()
        {
            try
            {
                // Check registry for Steam installation
                string steamPath = GetSteamPathFromRegistry();
                
                if (!string.IsNullOrEmpty(steamPath) && ValidateSteamInstallation(steamPath))
                {
                    Log.Information("Steam detected at: {SteamPath}", steamPath);
                    return steamPath;
                }
                
                // Try common installation paths
                string[] commonPaths = {
                    @"C:\Program Files (x86)\Steam",
                    @"C:\Program Files\Steam",
                    @"D:\Steam",
                    @"E:\Steam",
                    Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Steam"),
                    Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "Steam")
                };
                
                foreach (string path in commonPaths)
                {
                    if (ValidateSteamInstallation(path))
                    {
                        Log.Information("Steam found at common path: {SteamPath}", path);
                        return path;
                    }
                }
                
                Log.Warning("Steam installation not found");
                return null;
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Error during Steam detection");
                return null;
            }
        }
        
        private string GetSteamPathFromRegistry()
        {
            try
            {
                // Try HKEY_LOCAL_MACHINE first
                using (var key = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"SOFTWARE\WOW6432Node\Valve\Steam"))
                {
                    if (key != null)
                    {
                        string path = key.GetValue("InstallPath") as string;
                        if (!string.IsNullOrEmpty(path))
                        {
                            return path;
                        }
                    }
                }
                
                // Try HKEY_CURRENT_USER
                using (var key = Microsoft.Win32.Registry.CurrentUser.OpenSubKey(@"SOFTWARE\Valve\Steam"))
                {
                    if (key != null)
                    {
                        string path = key.GetValue("SteamPath") as string;
                        if (!string.IsNullOrEmpty(path))
                        {
                            // Convert forward slashes to backslashes
                            return path.Replace('/', '\\');
                        }
                    }
                }
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Error reading Steam path from registry");
            }
            
            return null;
        }
        
        private bool ValidateSteamInstallation(string steamPath)
        {
            try
            {
                if (string.IsNullOrEmpty(steamPath) || !Directory.Exists(steamPath))
                {
                    return false;
                }
                
                string steamExe = Path.Combine(steamPath, "steam.exe");
                if (!File.Exists(steamExe))
                {
                    return false;
                }
                
                // Check for other essential Steam files/directories
                string[] essentialItems = { "steamapps", "userdata", "config" };
                foreach (string item in essentialItems)
                {
                    string itemPath = Path.Combine(steamPath, item);
                    if (!Directory.Exists(itemPath) && !File.Exists(itemPath))
                    {
                        Log.Warning("Missing Steam component: {Component}", item);
                        return false;
                    }
                }
                
                return true;
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Error validating Steam installation at {SteamPath}", steamPath);
                return false;
            }
        }

        private async Task LoadLaunchHistory()
        {
            try
            {
                string historyPath = Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                    "Kurak", "launch_history.json"
                );
                
                if (File.Exists(historyPath))
                {
                    string json = await File.ReadAllTextAsync(historyPath);
                    var historyData = JsonConvert.DeserializeObject<LaunchHistoryData>(json);
                    
                    if (historyData?.Sessions != null)
                    {
                        Dispatcher.Invoke(() =>
                        {
                            _launchHistory.Clear();
                            foreach (var session in historyData.Sessions.Take(50)) // Limit to last 50 sessions
                            {
                                _launchHistory.Add(new LaunchSessionViewModel
                                {
                                    Timestamp = DateTime.TryParse(session.Timestamp, out var timestamp) ? timestamp : DateTime.Now,
                                    Success = session.Success,
                                    Arguments = string.Join(" ", session.LaunchConfig?.Arguments ?? new string[0]),
                                    DurationMs = session.Execution?.DurationMs ?? 0,
                                    ErrorMessage = session.Execution?.ErrorMessage ?? ""
                                });
                            }
                            UpdateStatistics();
                        });
                        
                        Log.Information("Loaded {Count} launch history entries", historyData.Sessions.Count);
                    }
                }
                else
                {
                    Log.Information("No launch history found, starting fresh");
                }
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to load launch history");
            }
        }
        
        private async Task SaveLaunchHistory()
        {
            try
            {
                var historyData = new LaunchHistoryData
                {
                    Version = "1.0.0",
                    Metadata = new HistoryMetadata
                    {
                        TotalLaunches = _launchHistory.Count,
                        SuccessfulLaunches = _launchHistory.Count(x => x.Success),
                        FailedLaunches = _launchHistory.Count(x => !x.Success),
                        FirstLaunch = _launchHistory.LastOrDefault()?.Timestamp.ToString("yyyy-MM-ddTHH:mm:ss.fffZ"),
                        LastLaunch = _launchHistory.FirstOrDefault()?.Timestamp.ToString("yyyy-MM-ddTHH:mm:ss.fffZ"),
                        AverageDurationMs = _launchHistory.Any() ? (long)_launchHistory.Average(x => x.DurationMs) : 0,
                        TotalDurationMs = _launchHistory.Sum(x => x.DurationMs)
                    },
                    Sessions = _launchHistory.Take(100).Select(session => new LaunchSessionData
                    {
                        Id = Guid.NewGuid().ToString(),
                        Timestamp = session.Timestamp.ToString("yyyy-MM-ddTHH:mm:ss.fffZ"),
                        Version = "1.0.0",
                        LaunchConfig = new LaunchConfigData
                        {
                            Arguments = session.Arguments.Split(' ', StringSplitOptions.RemoveEmptyEntries),
                            EnvironmentVariables = _environmentVariables.ToDictionary(x => x.Key, x => x.Value)
                        },
                        Execution = new ExecutionData
                        {
                            StartTime = session.Timestamp.ToString("yyyy-MM-ddTHH:mm:ss.fffZ"),
                            EndTime = session.Timestamp.AddMilliseconds(session.DurationMs).ToString("yyyy-MM-ddTHH:mm:ss.fffZ"),
                            DurationMs = session.DurationMs,
                            Success = session.Success,
                            ErrorMessage = session.ErrorMessage
                        }
                    }).ToList()
                };
                
                string historyPath = Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                    "Kurak", "launch_history.json"
                );
                
                string historyDir = Path.GetDirectoryName(historyPath);
                if (!Directory.Exists(historyDir))
                {
                    Directory.CreateDirectory(historyDir);
                }
                
                string json = JsonConvert.SerializeObject(historyData, Formatting.Indented);
                await File.WriteAllTextAsync(historyPath, json);
                
                Log.Debug("Launch history saved to {HistoryPath}", historyPath);
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to save launch history");
            }
        }

        private async Task MonitorSteamStatus()
        {
            while (true)
            {
                try
                {
                    // Simulate Steam status checking
                    bool isRunning = await CheckSteamStatus();
                    
                    if (isRunning != _steamRunning)
                    {
                        _steamRunning = isRunning;
                        Dispatcher.Invoke(() => UpdateSteamStatus(isRunning));
                    }
                }
                catch (Exception ex)
                {
                    Log.Error(ex, "Error monitoring Steam status");
                }
                
                await Task.Delay(2000); // Check every 2 seconds
            }
        }

        private async Task<bool> CheckSteamStatus()
        {
            try
            {
                // Check if Steam process is running
                var steamProcesses = System.Diagnostics.Process.GetProcessesByName("steam");
                bool isRunning = steamProcesses.Length > 0;
                
                // Clean up process objects
                foreach (var process in steamProcesses)
                {
                    process.Dispose();
                }
                
                await Task.Delay(100); // Small delay to prevent excessive CPU usage
                return isRunning;
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Error checking Steam status");
                return false;
            }
        }

        private void UpdateSteamStatus(bool isRunning)
        {
            if (isRunning)
            {
                SteamStatusText.Text = "Running";
                SteamStatusText.Foreground = new SolidColorBrush(Colors.Green);
                TerminateSteamButton.IsEnabled = true;
            }
            else
            {
                SteamStatusText.Text = "Not Running";
                SteamStatusText.Foreground = new SolidColorBrush(Colors.Red);
                TerminateSteamButton.IsEnabled = false;
            }
        }

        private void EnableLaunchButtons(bool enabled)
        {
            LaunchSteamButton.IsEnabled = enabled;
            LaunchSteamSilentButton.IsEnabled = enabled;
            LaunchBigPictureButton.IsEnabled = enabled;
        }

        private void UpdateStatus(string message, MaterialDesignThemes.Wpf.PackIconKind iconKind)
        {
            StatusText.Text = message;
            StatusIcon.Kind = iconKind;
        }

        private void UpdateStatistics()
        {
            TotalLaunchesText.Text = _launchHistory.Count.ToString();
            SuccessfulLaunchesText.Text = _launchHistory.Count(x => x.Success).ToString();
            
            var lastLaunch = _launchHistory.OrderByDescending(x => x.Timestamp).FirstOrDefault();
            LastLaunchText.Text = lastLaunch?.Timestamp.ToString("yyyy-MM-dd HH:mm") ?? "Never";
        }

        private async void LaunchSteamButton_Click(object sender, RoutedEventArgs e)
        {
            await LaunchSteam(new[] { "-silent" });
        }

        private async void LaunchSteamSilentButton_Click(object sender, RoutedEventArgs e)
        {
            await LaunchSteam(new[] { "-silent", "-no-cef-sandbox", "-disable-gpu-sandbox" });
        }

        private async void LaunchBigPictureButton_Click(object sender, RoutedEventArgs e)
        {
            await LaunchSteam(new[] { "-silent", "-bigpicture" });
        }

        private async void TerminateSteamButton_Click(object sender, RoutedEventArgs e)
        {
            UpdateStatus("Terminating Steam...", MaterialDesignThemes.Wpf.PackIconKind.Stop);
            
            try
            {
                // Find and terminate Steam processes
                var steamProcesses = System.Diagnostics.Process.GetProcessesByName("steam");
                if (steamProcesses.Length == 0)
                {
                    UpdateStatus("Steam is not running", MaterialDesignThemes.Wpf.PackIconKind.Information);
                    return;
                }
                
                // Terminate all Steam processes
                foreach (var process in steamProcesses)
                {
                    try
                    {
                        if (!process.HasExited)
                        {
                            process.Kill();
                            process.WaitForExit(5000); // Wait up to 5 seconds
                        }
                        process.Dispose();
                    }
                    catch (Exception ex)
                    {
                        Log.Warning(ex, "Failed to terminate Steam process {ProcessId}", process.Id);
                    }
                }
                
                // Wait a moment for processes to fully terminate
                await Task.Delay(1000);
                
                // Verify Steam is terminated
                bool steamStillRunning = await CheckSteamStatus();
                
                if (!steamStillRunning)
                {
                    _steamRunning = false;
                    UpdateSteamStatus(false);
                    UpdateStatus("Steam terminated successfully", MaterialDesignThemes.Wpf.PackIconKind.CheckCircle);
                    Log.Information("Steam terminated successfully");
                }
                else
                {
                    UpdateStatus("Steam termination may be incomplete", MaterialDesignThemes.Wpf.PackIconKind.Warning);
                    Log.Warning("Steam termination may be incomplete - some processes may still be running");
                }
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to terminate Steam");
                UpdateStatus($"Error: {ex.Message}", MaterialDesignThemes.Wpf.PackIconKind.Error);
            }
        }

        private async Task LaunchSteam(string[] arguments)
        {
            if (!_steamDetected)
            {
                UpdateStatus("Steam not detected - please configure in settings", MaterialDesignThemes.Wpf.PackIconKind.Warning);
                return;
            }
            
            UpdateStatus("Launching Steam...", MaterialDesignThemes.Wpf.PackIconKind.Play);
            
            var startTime = DateTime.Now;
            var session = new LaunchSessionViewModel
            {
                Timestamp = startTime,
                Arguments = string.Join(" ", arguments)
            };

            try
            {
                // Get Steam path
                string steamPath = GetSteamPathFromRegistry();
                if (string.IsNullOrEmpty(steamPath))
                {
                    // Try to get from UI
                    string pathText = SteamPathText.Text.Replace("Path: ", "").Trim();
                    if (!string.IsNullOrEmpty(pathText) && pathText != "Not detected")
                    {
                        steamPath = pathText;
                    }
                    else
                    {
                        throw new InvalidOperationException("Steam path not configured");
                    }
                }
                
                string steamExe = Path.Combine(steamPath, "steam.exe");
                if (!File.Exists(steamExe))
                {
                    throw new FileNotFoundException($"Steam executable not found at: {steamExe}");
                }
                
                // Set up environment variables
                SetEnvironmentVariables();
                
                // Launch Steam process
                var processInfo = new System.Diagnostics.ProcessStartInfo
                {
                    FileName = steamExe,
                    Arguments = string.Join(" ", arguments),
                    WorkingDirectory = steamPath,
                    UseShellExecute = false,
                    CreateNoWindow = true
                };
                
                var process = System.Diagnostics.Process.Start(processInfo);
                if (process == null)
                {
                    throw new InvalidOperationException("Failed to start Steam process");
                }
                
                // Wait a moment for Steam to start
                await Task.Delay(2000);
                
                // Check if Steam is now running
                bool steamStarted = await CheckSteamStatus();
                
                if (steamStarted)
                {
                    session.Success = true;
                    session.DurationMs = (long)(DateTime.Now - startTime).TotalMilliseconds;
                    
                    _steamRunning = true;
                    UpdateSteamStatus(true);
                    UpdateStatus("Steam launched successfully", MaterialDesignThemes.Wpf.PackIconKind.CheckCircle);
                    
                    Log.Information("Steam launched successfully with arguments: {Arguments}", string.Join(" ", arguments));
                }
                else
                {
                    throw new InvalidOperationException("Steam process started but is not running");
                }
            }
            catch (Exception ex)
            {
                session.Success = false;
                session.DurationMs = (long)(DateTime.Now - startTime).TotalMilliseconds;
                session.ErrorMessage = ex.Message;
                
                UpdateStatus($"Error: {ex.Message}", MaterialDesignThemes.Wpf.PackIconKind.Error);
                Log.Error(ex, "Failed to launch Steam");
            }
            
            _launchHistory.Insert(0, session);
            UpdateStatistics();
            
            // Save launch history
            await SaveLaunchHistory();
        }
        
        private void SetEnvironmentVariables()
        {
            try
            {
                // Apply environment variables from the grid
                foreach (var envVar in _environmentVariables)
                {
                    if (!string.IsNullOrEmpty(envVar.Key) && !string.IsNullOrEmpty(envVar.Value))
                    {
                        Environment.SetEnvironmentVariable(envVar.Key, envVar.Value, EnvironmentVariableTarget.Process);
                        Log.Debug("Set environment variable: {Key}={Value}", envVar.Key, envVar.Value);
                    }
                }
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to set environment variables");
            }
        }

        private async void SaveConfigurationButton_Click(object sender, RoutedEventArgs e)
        {
            UpdateStatus("Saving configuration...", MaterialDesignThemes.Wpf.PackIconKind.Save);
            
            try
            {
                await SaveConfiguration();
                UpdateStatus("Configuration saved", MaterialDesignThemes.Wpf.PackIconKind.CheckCircle);
                Log.Information("Configuration saved successfully");
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to save configuration");
                UpdateStatus($"Error: {ex.Message}", MaterialDesignThemes.Wpf.PackIconKind.Error);
            }
        }
        
        private async Task SaveConfiguration()
        {
            try
            {
                var config = new
                {
                    version = "1.0.0",
                    steam = new
                    {
                        install_path = GetSteamPathFromRegistry(),
                        default_launch_args = LaunchArgumentsTextBox.Text.Split(' ', StringSplitOptions.RemoveEmptyEntries),
                        auto_detect = true
                    },
                    launch = new
                    {
                        arguments = LaunchArgumentsTextBox.Text,
                        environment_variables = _environmentVariables.ToDictionary(x => x.Key, x => x.Value)
                    },
                    gui = new
                    {
                        theme = "dark",
                        window_state = new
                        {
                            width = (int)Width,
                            height = (int)Height,
                            maximized = WindowState == WindowState.Maximized
                        }
                    },
                    metadata = new
                    {
                        last_modified = DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ss.fffZ"),
                        total_launches = _launchHistory.Count,
                        successful_launches = _launchHistory.Count(x => x.Success)
                    }
                };
                
                string configPath = Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                    "Kurak", "config.json"
                );
                
                string configDir = Path.GetDirectoryName(configPath);
                if (!Directory.Exists(configDir))
                {
                    Directory.CreateDirectory(configDir);
                }
                
                string json = JsonConvert.SerializeObject(config, Formatting.Indented);
                await File.WriteAllTextAsync(configPath, json);
                
                Log.Information("Configuration saved to {ConfigPath}", configPath);
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to save configuration");
                throw;
            }
        }

        private void ResetConfigurationButton_Click(object sender, RoutedEventArgs e)
        {
            LaunchArgumentsTextBox.Text = "-silent -no-cef-sandbox -disable-gpu-sandbox";
            
            _environmentVariables.Clear();
            _environmentVariables.Add(new EnvironmentVariableViewModel("STEAM_COMPAT_USE_WINED3D", "1"));
            _environmentVariables.Add(new EnvironmentVariableViewModel("STEAM_COMPAT_FORCE_32BIT", "0"));
            
            UpdateStatus("Configuration reset to defaults", MaterialDesignThemes.Wpf.PackIconKind.Restore);
        }

        private void SettingsButton_Click(object sender, RoutedEventArgs e)
        {
            var settingsWindow = new SettingsWindow();
            settingsWindow.Owner = this;
            settingsWindow.ShowDialog();
        }

        private void AboutButton_Click(object sender, RoutedEventArgs e)
        {
            var aboutWindow = new AboutWindow();
            aboutWindow.Owner = this;
            aboutWindow.ShowDialog();
        }
    }

    // FFI declarations for native module integration
    public static class NativeInterop
    {
        // Rust Backend FFI
        [DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int kurak_backend_init();

        [DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr kurak_get_steam_path();

        [DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void kurak_free_string(IntPtr ptr);

        [DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int kurak_record_launch_session(IntPtr sessionJson);

        [DllImport("kurak_backend.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern int kurak_check_for_updates(out IntPtr updateInfo);

        // C++ System Module FFI
        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int InitializeSystem();

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int LaunchSteamProcess([MarshalAs(UnmanagedType.LPWStr)] string path, 
                                                   [MarshalAs(UnmanagedType.LPWStr)] string args);

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int TerminateSteamProcess();

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int IsSteamProcessRunning();

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int GetSteamProcessInfo(out SteamProcessInfo info);

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int DetectSteamInstallation([MarshalAs(UnmanagedType.LPWStr)] StringBuilder path, int pathLength);

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int ValidateSteamInstallation([MarshalAs(UnmanagedType.LPWStr)] string path);

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int SetEnvironmentVariable([MarshalAs(UnmanagedType.LPWStr)] string name, 
                                                       [MarshalAs(UnmanagedType.LPWStr)] string value);

        [DllImport("KurakSystem.dll", CallingConvention = CallingConvention.StdCall)]
        public static extern int GetRegistryStringValue([MarshalAs(UnmanagedType.LPWStr)] string keyPath,
                                                       [MarshalAs(UnmanagedType.LPWStr)] string valueName,
                                                       [MarshalAs(UnmanagedType.LPWStr)] StringBuilder value,
                                                       int valueLength);
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    public struct SteamProcessInfo
    {
        public int ProcessId;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)]
        public string ProcessName;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)]
        public string ExecutablePath;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)]
        public string CommandLine;
        public int ParentProcessId;
        public long StartTime;
        public bool IsRunning;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 50)]
        public string Version;
    }

    // View Models
    public class LaunchSessionViewModel
    {
        public DateTime Timestamp { get; set; }
        public bool Success { get; set; }
        public string Arguments { get; set; } = "";
        public long DurationMs { get; set; }
        public string ErrorMessage { get; set; } = "";
    }

    public class EnvironmentVariableViewModel
    {
        public string Key { get; set; } = "";
        public string Value { get; set; } = "";

        public EnvironmentVariableViewModel() { }

        public EnvironmentVariableViewModel(string key, string value)
        {
            Key = key;
            Value = value;
        }
    }

    // Launch history data classes
    public class LaunchHistoryData
    {
        public string Version { get; set; } = "1.0.0";
        public HistoryMetadata Metadata { get; set; } = new();
        public List<LaunchSessionData> Sessions { get; set; } = new();
    }

    public class HistoryMetadata
    {
        public int TotalLaunches { get; set; }
        public int SuccessfulLaunches { get; set; }
        public int FailedLaunches { get; set; }
        public string FirstLaunch { get; set; }
        public string LastLaunch { get; set; }
        public long AverageDurationMs { get; set; }
        public long TotalDurationMs { get; set; }
    }

    public class LaunchSessionData
    {
        public string Id { get; set; }
        public string Timestamp { get; set; }
        public string Version { get; set; }
        public LaunchConfigData LaunchConfig { get; set; } = new();
        public ExecutionData Execution { get; set; } = new();
        public bool Success { get; set; }
    }

    public class LaunchConfigData
    {
        public string[] Arguments { get; set; } = new string[0];
        public Dictionary<string, string> EnvironmentVariables { get; set; } = new();
    }

    public class ExecutionData
    {
        public string StartTime { get; set; }
        public string EndTime { get; set; }
        public long DurationMs { get; set; }
        public bool Success { get; set; }
        public string ErrorMessage { get; set; }
    }
}
