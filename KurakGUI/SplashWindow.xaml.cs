using System;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Threading;

namespace Kurak
{
    public partial class SplashWindow : Window
    {
        private DispatcherTimer _updateTimer;

        public SplashWindow()
        {
            InitializeComponent();
            InitializeSplash();
        }

        private void InitializeSplash()
        {
            // Create a timer to update status text
            _updateTimer = new DispatcherTimer();
            _updateTimer.Interval = TimeSpan.FromMilliseconds(500);
            _updateTimer.Tick += UpdateTimer_Tick;
            _updateTimer.Start();

            // Start initialization tasks
            Task.Run(InitializeAsync);
        }

        private async Task InitializeAsync()
        {
            try
            {
                UpdateStatus("Detecting Steam installation...");
                await Task.Delay(800);

                UpdateStatus("Loading configuration...");
                await Task.Delay(600);

                UpdateStatus("Initializing backend services...");
                await Task.Delay(700);

                UpdateStatus("Ready to launch!");
                await Task.Delay(500);
            }
            catch (Exception ex)
            {
                UpdateStatus($"Error: {ex.Message}");
                await Task.Delay(2000);
            }
        }

        private void UpdateStatus(string status)
        {
            Dispatcher.Invoke(() =>
            {
                StatusText.Text = status;
            });
        }

        private void UpdateTimer_Tick(object sender, EventArgs e)
        {
            // This timer can be used for additional animations or status updates
        }

        protected override void OnClosed(EventArgs e)
        {
            _updateTimer?.Stop();
            base.OnClosed(e);
        }
    }
}
