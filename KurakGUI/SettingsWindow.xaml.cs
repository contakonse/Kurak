using System;
using System.IO;
using System.Windows;
using Microsoft.Win32;
using Newtonsoft.Json;
using Serilog;

namespace Kurak
{
    public partial class SettingsWindow : Window
    {
        private KurakSettings _settings;
        private readonly string _configPath;

        public SettingsWindow()
        {
            InitializeComponent();
            _configPath = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                "Kurak", "config.json"
            );
            LoadSettings();
        }

        private void LoadSettings()
        {
            try
            {
                if (File.Exists(_configPath))
                {
                    string json = File.ReadAllText(_configPath);
                    _settings = JsonConvert.DeserializeObject<KurakSettings>(json) ?? new KurakSettings();
                }
                else
                {
                    _settings = new KurakSettings();
                }

                // Load UI from settings
                AutoDetectSteamCheckBox.IsChecked = _settings.Steam.AutoDetect;
                StartWithWindowsCheckBox.IsChecked = _settings.General.StartWithWindows;
                MinimizeToTrayCheckBox.IsChecked = _settings.General.MinimizeToTray;
                AutoLaunchSteamCheckBox.IsChecked = _settings.Steam.AutoLaunch;
                DebugModeCheckBox.IsChecked = _settings.Advanced.DebugMode;
                
                SteamPathTextBox.Text = _settings.Steam.InstallPath ?? "";
                DefaultLaunchArgsTextBox.Text = string.Join(" ", _settings.Steam.DefaultLaunchArgs ?? new string[0]);
                
                // Set theme
                ThemeComboBox.SelectedIndex = _settings.Gui.Theme switch
                {
                    "dark" => 0,
                    "light" => 1,
                    "auto" => 2,
                    _ => 0
                };
                
                // Set primary color
                PrimaryColorComboBox.SelectedIndex = _settings.Gui.PrimaryColor switch
                {
                    "deep_purple" => 0,
                    "blue" => 1,
                    "green" => 2,
                    "orange" => 3,
                    "red" => 4,
                    _ => 0
                };
                
                // Set log level
                LogLevelComboBox.SelectedIndex = _settings.Logging.Level switch
                {
                    "debug" => 0,
                    "info" => 1,
                    "warning" => 2,
                    "error" => 3,
                    _ => 1
                };

                Log.Information("Settings loaded successfully from {ConfigPath}", _configPath);
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to load settings from {ConfigPath}", _configPath);
                _settings = new KurakSettings();
                MessageBox.Show($"Failed to load settings: {ex.Message}", "Error", 
                    MessageBoxButton.OK, MessageBoxImage.Warning);
            }
        }

        private void SaveButton_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                // Update settings from UI
                _settings.Steam.AutoDetect = AutoDetectSteamCheckBox.IsChecked ?? true;
                _settings.General.StartWithWindows = StartWithWindowsCheckBox.IsChecked ?? false;
                _settings.General.MinimizeToTray = MinimizeToTrayCheckBox.IsChecked ?? true;
                _settings.Steam.AutoLaunch = AutoLaunchSteamCheckBox.IsChecked ?? false;
                _settings.Advanced.DebugMode = DebugModeCheckBox.IsChecked ?? false;
                
                _settings.Steam.InstallPath = SteamPathTextBox.Text.Trim();
                _settings.Steam.DefaultLaunchArgs = DefaultLaunchArgsTextBox.Text
                    .Split(' ', StringSplitOptions.RemoveEmptyEntries);
                
                // Update theme
                _settings.Gui.Theme = ThemeComboBox.SelectedIndex switch
                {
                    0 => "dark",
                    1 => "light",
                    2 => "auto",
                    _ => "dark"
                };
                
                // Update primary color
                _settings.Gui.PrimaryColor = PrimaryColorComboBox.SelectedIndex switch
                {
                    0 => "deep_purple",
                    1 => "blue",
                    2 => "green",
                    3 => "orange",
                    4 => "red",
                    _ => "deep_purple"
                };
                
                // Update log level
                _settings.Logging.Level = LogLevelComboBox.SelectedIndex switch
                {
                    0 => "debug",
                    1 => "info",
                    2 => "warning",
                    3 => "error",
                    _ => "info"
                };
                
                // Update metadata
                _settings.Metadata.LastModified = DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ss.fffZ");

                // Ensure config directory exists
                string configDir = Path.GetDirectoryName(_configPath);
                if (!Directory.Exists(configDir))
                {
                    Directory.CreateDirectory(configDir);
                }

                // Save to file
                string json = JsonConvert.SerializeObject(_settings, Formatting.Indented);
                File.WriteAllText(_configPath, json);
                
                // Handle startup with Windows
                HandleStartupWithWindows(_settings.General.StartWithWindows);
                
                Log.Information("Settings saved successfully to {ConfigPath}", _configPath);
                
                MessageBox.Show("Settings saved successfully!", "Success", 
                    MessageBoxButton.OK, MessageBoxImage.Information);
                DialogResult = true;
                Close();
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to save settings to {ConfigPath}", _configPath);
                MessageBox.Show($"Failed to save settings: {ex.Message}", "Error", 
                    MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }
        
        private void HandleStartupWithWindows(bool enable)
        {
            try
            {
                const string appName = "Kurak";
                const string appPath = System.Reflection.Assembly.GetExecutingAssembly().Location;
                
                using (var key = Registry.CurrentUser.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\Run", true))
                {
                    if (enable)
                    {
                        key?.SetValue(appName, $"\"{appPath}\" --startup");
                        Log.Information("Added Kurak to Windows startup");
                    }
                    else
                    {
                        key?.DeleteValue(appName, false);
                        Log.Information("Removed Kurak from Windows startup");
                    }
                }
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to update Windows startup settings");
            }
        }

        private void CancelButton_Click(object sender, RoutedEventArgs e)
        {
            DialogResult = false;
            Close();
        }

        private void BrowseSteamPathButton_Click(object sender, RoutedEventArgs e)
        {
            var openDialog = new OpenFileDialog
            {
                Title = "Select Steam Executable",
                Filter = "Steam Executable (steam.exe)|steam.exe|Executable Files (*.exe)|*.exe|All Files (*.*)|*.*",
                FileName = "steam.exe",
                InitialDirectory = SteamPathTextBox.Text.Trim()
            };

            if (openDialog.ShowDialog() == true)
            {
                string selectedPath = Path.GetDirectoryName(openDialog.FileName);
                SteamPathTextBox.Text = selectedPath;
                
                // Validate Steam installation
                string steamExe = Path.Combine(selectedPath, "steam.exe");
                if (File.Exists(steamExe))
                {
                    MessageBox.Show($"Steam installation found at: {selectedPath}", "Success", 
                        MessageBoxButton.OK, MessageBoxImage.Information);
                }
                else
                {
                    MessageBox.Show("Warning: steam.exe not found in selected directory", "Warning", 
                        MessageBoxButton.OK, MessageBoxImage.Warning);
                }
            }
        }

        private void BackupConfigButton_Click(object sender, RoutedEventArgs e)
        {
            var saveDialog = new SaveFileDialog
            {
                Title = "Backup Configuration",
                Filter = "JSON files (*.json)|*.json|All files (*.*)|*.*",
                DefaultExt = "json",
                FileName = $"kurak_backup_{DateTime.Now:yyyyMMdd_HHmmss}.json"
            };

            if (saveDialog.ShowDialog() == true)
            {
                try
                {
                    if (File.Exists(_configPath))
                    {
                        File.Copy(_configPath, saveDialog.FileName, true);
                        Log.Information("Configuration backed up to {BackupPath}", saveDialog.FileName);
                        MessageBox.Show($"Configuration backed up to: {saveDialog.FileName}", "Success", 
                            MessageBoxButton.OK, MessageBoxImage.Information);
                    }
                    else
                    {
                        // Create a backup of current settings
                        string json = JsonConvert.SerializeObject(_settings, Formatting.Indented);
                        File.WriteAllText(saveDialog.FileName, json);
                        MessageBox.Show($"Current settings backed up to: {saveDialog.FileName}", "Success", 
                            MessageBoxButton.OK, MessageBoxImage.Information);
                    }
                }
                catch (Exception ex)
                {
                    Log.Error(ex, "Failed to create configuration backup");
                    MessageBox.Show($"Failed to create backup: {ex.Message}", "Error", 
                        MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
        }
    }

    // Settings data classes
    public class KurakSettings
    {
        public SteamSettings Steam { get; set; } = new();
        public GeneralSettings General { get; set; } = new();
        public GuiSettings Gui { get; set; } = new();
        public LoggingSettings Logging { get; set; } = new();
        public AdvancedSettings Advanced { get; set; } = new();
        public MetadataSettings Metadata { get; set; } = new();
    }

    public class SteamSettings
    {
        public string InstallPath { get; set; } = "";
        public bool AutoDetect { get; set; } = true;
        public bool AutoLaunch { get; set; } = false;
        public string[] DefaultLaunchArgs { get; set; } = { "-silent", "-no-cef-sandbox" };
    }

    public class GeneralSettings
    {
        public bool StartWithWindows { get; set; } = false;
        public bool MinimizeToTray { get; set; } = true;
    }

    public class GuiSettings
    {
        public string Theme { get; set; } = "dark";
        public string PrimaryColor { get; set; } = "deep_purple";
        public string SecondaryColor { get; set; } = "lime";
    }

    public class LoggingSettings
    {
        public string Level { get; set; } = "info";
        public bool ConsoleOutput { get; set; } = true;
        public bool FileOutput { get; set; } = true;
    }

    public class AdvancedSettings
    {
        public bool DebugMode { get; set; } = false;
        public bool VerboseLogging { get; set; } = false;
        public bool PerformanceMonitoring { get; set; } = false;
    }

    public class MetadataSettings
    {
        public string Created { get; set; } = DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ss.fffZ");
        public string LastModified { get; set; } = DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ss.fffZ");
        public string Version { get; set; } = "1.0.0";
    }
}
