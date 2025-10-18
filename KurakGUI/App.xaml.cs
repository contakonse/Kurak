using System;
using System.Windows;
using System.Threading.Tasks;
using Serilog;
using System.IO;
using System.Reflection;

namespace Kurak
{
    public partial class App : Application
    {
        protected override async void OnStartup(StartupEventArgs e)
        {
            // Initialize logging
            InitializeLogging();
            
            Log.Information("Kurak - Steam Bootstrapper v1.0 starting up...");
            
            // Show splash screen
            var splashWindow = new SplashWindow();
            splashWindow.Show();
            
            try
            {
                // Initialize backend services
                await InitializeBackendServices();
                
                // Wait a moment to show splash
                await Task.Delay(2000);
                
                // Close splash and show main window
                splashWindow.Close();
                
                var mainWindow = new MainWindow();
                mainWindow.Show();
            }
            catch (Exception ex)
            {
                Log.Fatal(ex, "Failed to start Kurak");
                MessageBox.Show($"Failed to start Kurak: {ex.Message}", "Error", 
                    MessageBoxButton.OK, MessageBoxImage.Error);
                Current.Shutdown();
            }
            
            base.OnStartup(e);
        }

        private void InitializeLogging()
        {
            var logDirectory = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                "Kurak", "logs"
            );
            
            Directory.CreateDirectory(logDirectory);
            
            Log.Logger = new LoggerConfiguration()
                .MinimumLevel.Information()
                .WriteTo.Console()
                .WriteTo.File(
                    Path.Combine(logDirectory, "kurak-.log"),
                    rollingInterval: RollingInterval.Day,
                    retainedFileCountLimit: 7
                )
                .CreateLogger();
        }

        private async Task InitializeBackendServices()
        {
            try
            {
                Log.Information("Initializing native backend services...");
                
                // Initialize Rust backend
                Log.Information("Initializing Rust backend...");
                int rustResult = NativeInterop.kurak_backend_init();
                if (rustResult != 0)
                {
                    Log.Warning("Rust backend initialization returned non-zero code: {Code}", rustResult);
                }
                else
                {
                    Log.Information("Rust backend initialized successfully");
                }
                
                // Initialize C++ system module
                Log.Information("Initializing C++ system module...");
                int cppResult = NativeInterop.InitializeSystem();
                if (cppResult != 0)
                {
                    Log.Warning("C++ system module initialization returned non-zero code: {Code}", cppResult);
                }
                else
                {
                    Log.Information("C++ system module initialized successfully");
                }
                
                // Test Steam detection
                Log.Information("Testing Steam detection...");
                var steamPathBuilder = new System.Text.StringBuilder(260);
                int detectResult = NativeInterop.DetectSteamInstallation(steamPathBuilder, steamPathBuilder.Capacity);
                if (detectResult == 0 && steamPathBuilder.Length > 0)
                {
                    Log.Information("Steam detected at: {SteamPath}", steamPathBuilder.ToString());
                }
                else
                {
                    Log.Warning("Steam detection failed or Steam not found");
                }
                
                Log.Information("Backend services initialized successfully");
            }
            catch (Exception ex)
            {
                Log.Error(ex, "Failed to initialize backend services");
                // Don't throw - allow the application to continue even if native modules fail
                Log.Warning("Continuing with managed-only functionality");
            }
        }

        protected override void OnExit(ExitEventArgs e)
        {
            Log.Information("Kurak shutting down...");
            Log.CloseAndFlush();
            base.OnExit(e);
        }
    }
}
