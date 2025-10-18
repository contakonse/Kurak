use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::path::PathBuf;
use std::sync::Arc;
use tokio::sync::RwLock;
use anyhow::Result;
use chrono::{DateTime, Utc};
use uuid::Uuid;
use winreg::enums::*;
use winreg::RegKey;
use dirs;

/// Core configuration structure for the Kurak bootstrapper
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct KurakConfig {
    /// Steam installation path
    pub steam_path: Option<String>,
    /// Default launch arguments
    pub launch_args: Vec<String>,
    /// Pre-launch scripts to execute
    pub pre_launch_scripts: Vec<String>,
    /// Environment variables to set
    pub environment_vars: HashMap<String, String>,
    /// Theme selection
    pub theme: String,
    /// Auto-update settings
    pub auto_update: bool,
    /// Logging level
    pub log_level: String,
    /// Custom Steam executable name (for Steam alternatives)
    pub steam_executable: String,
}

impl Default for KurakConfig {
    fn default() -> Self {
        Self {
            steam_path: None,
            launch_args: vec![
                "-silent".to_string(),
                "-no-cef-sandbox".to_string(),
                "-disable-gpu-sandbox".to_string(),
            ],
            pre_launch_scripts: vec![],
            environment_vars: HashMap::new(),
            theme: "dark".to_string(),
            auto_update: true,
            log_level: "info".to_string(),
            steam_executable: "steam.exe".to_string(),
        }
    }
}

/// Launch session information
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LaunchSession {
    pub id: String,
    pub timestamp: DateTime<Utc>,
    pub steam_path: String,
    pub launch_args: Vec<String>,
    pub success: bool,
    pub error_message: Option<String>,
    pub duration_ms: u64,
}

/// Launch history and statistics
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LaunchHistory {
    pub sessions: Vec<LaunchSession>,
    pub total_launches: u32,
    pub successful_launches: u32,
    pub last_launch: Option<DateTime<Utc>>,
}

impl Default for LaunchHistory {
    fn default() -> Self {
        Self {
            sessions: vec![],
            total_launches: 0,
            successful_launches: 0,
            last_launch: None,
        }
    }
}

/// Main backend service for Kurak
pub struct KurakBackend {
    config: Arc<RwLock<KurakConfig>>,
    history: Arc<RwLock<LaunchHistory>>,
    config_path: PathBuf,
    history_path: PathBuf,
    log_dir: PathBuf,
}

impl KurakBackend {
    /// Initialize the backend service
    pub async fn new() -> Result<Self> {
        log::info!("Initializing Kurak backend service");
        
        let app_data = dirs::data_dir()
            .ok_or_else(|| anyhow::anyhow!("Failed to get app data directory"))?
            .join("Kurak");

        log::debug!("Using app data directory: {:?}", app_data);
        tokio::fs::create_dir_all(&app_data).await?;

        let config_path = app_data.join("config.json");
        let history_path = app_data.join("launch_history.json");
        let log_dir = app_data.join("logs");

        tokio::fs::create_dir_all(&log_dir).await?;
        log::debug!("Created directories at: {:?}", app_data);

        let backend = Self {
            config: Arc::new(RwLock::new(KurakConfig::default())),
            history: Arc::new(RwLock::new(LaunchHistory::default())),
            config_path,
            history_path,
            log_dir,
        };

        // Load existing configuration
        log::info!("Loading configuration and history");
        backend.load_config().await?;
        backend.load_history().await?;
        
        // Auto-detect Steam if not configured
        let config = backend.config.read().await;
        if config.steam_path.is_none() {
            log::info!("No Steam path configured, attempting auto-detection");
            drop(config);
            
            if let Some(steam_path) = backend.detect_steam_path().await? {
                log::info!("Auto-detected Steam at: {}", steam_path);
                backend.update_config(|config| {
                    config.steam_path = Some(steam_path);
                }).await?;
            } else {
                log::warn!("Steam auto-detection failed");
            }
        }

        log::info!("Kurak backend service initialized successfully");
        Ok(backend)
    }

    /// Detect Steam installation from Windows registry
    pub async fn detect_steam_path(&self) -> Result<Option<String>> {
        log::debug!("Starting Steam installation detection");
        
        // Try HKEY_LOCAL_MACHINE first
        let hklm = RegKey::predef(HKEY_LOCAL_MACHINE);
        match hklm.open_subkey("SOFTWARE\\WOW6432Node\\Valve\\Steam") {
            Ok(steam_key) => {
                log::debug!("Found Steam registry key in HKEY_LOCAL_MACHINE");
                if let Ok(path) = steam_key.get_value::<String, _>("InstallPath") {
                    log::debug!("Found Steam install path in registry: {}", path);
                    let steam_exe = PathBuf::from(&path).join("steam.exe");
                    if steam_exe.exists() {
                        log::info!("Validated Steam installation at: {}", path);
                        return Ok(Some(path));
                    } else {
                        log::warn!("Steam executable not found at: {:?}", steam_exe);
                    }
                } else {
                    log::debug!("InstallPath not found in Steam registry key");
                }
            }
            Err(e) => {
                log::debug!("Failed to open Steam registry key in HKEY_LOCAL_MACHINE: {}", e);
            }
        }

        // Try HKEY_CURRENT_USER
        let hkcu = RegKey::predef(HKEY_CURRENT_USER);
        match hkcu.open_subkey("SOFTWARE\\Valve\\Steam") {
            Ok(steam_key) => {
                log::debug!("Found Steam registry key in HKEY_CURRENT_USER");
                if let Ok(path) = steam_key.get_value::<String, _>("SteamPath") {
                    log::debug!("Found Steam path in registry: {}", path);
                    let steam_exe = PathBuf::from(&path).join("steam.exe");
                    if steam_exe.exists() {
                        log::info!("Validated Steam installation at: {}", path);
                        return Ok(Some(path));
                    } else {
                        log::warn!("Steam executable not found at: {:?}", steam_exe);
                    }
                } else {
                    log::debug!("SteamPath not found in Steam registry key");
                }
            }
            Err(e) => {
                log::debug!("Failed to open Steam registry key in HKEY_CURRENT_USER: {}", e);
            }
        }

        log::warn!("Steam installation not found in registry");
        Ok(None)
    }

    /// Load configuration from disk
    pub async fn load_config(&self) -> Result<()> {
        log::debug!("Loading configuration from: {:?}", self.config_path);
        
        if self.config_path.exists() {
            log::debug!("Configuration file exists, reading...");
            let config_data = tokio::fs::read_to_string(&self.config_path).await?;
            let config: KurakConfig = serde_json::from_str(&config_data)
                .map_err(|e| anyhow::anyhow!("Failed to parse configuration: {}", e))?;
            
            *self.config.write().await = config;
            log::info!("Configuration loaded successfully from {:?}", self.config_path);
        } else {
            log::info!("No configuration file found, creating default configuration");
            // Auto-detect Steam path on first run
            let mut config = self.config.write().await;
            if let Some(steam_path) = self.detect_steam_path().await? {
                config.steam_path = Some(steam_path);
                log::info!("Auto-detected Steam path for default configuration: {}", steam_path);
            }
            drop(config);
            self.save_config().await?;
            log::info!("Default configuration created and saved");
        }
        Ok(())
    }

    /// Save configuration to disk
    pub async fn save_config(&self) -> Result<()> {
        log::debug!("Saving configuration to: {:?}", self.config_path);
        
        let config = self.config.read().await;
        let config_data = serde_json::to_string_pretty(&*config)
            .map_err(|e| anyhow::anyhow!("Failed to serialize configuration: {}", e))?;
        
        tokio::fs::write(&self.config_path, config_data).await
            .map_err(|e| anyhow::anyhow!("Failed to write configuration file: {}", e))?;
        
        log::info!("Configuration saved successfully to {:?}", self.config_path);
        Ok(())
    }

    /// Load launch history from disk
    pub async fn load_history(&self) -> Result<()> {
        if self.history_path.exists() {
            let history_data = tokio::fs::read_to_string(&self.history_path).await?;
            let history: LaunchHistory = serde_json::from_str(&history_data)?;
            *self.history.write().await = history;
        }
        Ok(())
    }

    /// Save launch history to disk
    pub async fn save_history(&self) -> Result<()> {
        let history = self.history.read().await;
        let history_data = serde_json::to_string_pretty(&*history)?;
        tokio::fs::write(&self.history_path, history_data).await?;
        Ok(())
    }

    /// Get current configuration
    pub async fn get_config(&self) -> KurakConfig {
        self.config.read().await.clone()
    }

    /// Update configuration
    pub async fn update_config<F>(&self, update_fn: F) -> Result<()>
    where
        F: FnOnce(&mut KurakConfig),
    {
        {
            let mut config = self.config.write().await;
            update_fn(&mut *config);
        }
        self.save_config().await
    }

    /// Record a launch session
    pub async fn record_launch(&self, session: LaunchSession) -> Result<()> {
        let mut history = self.history.write().await;
        history.sessions.push(session.clone());
        history.total_launches += 1;
        if session.success {
            history.successful_launches += 1;
        }
        history.last_launch = Some(session.timestamp);
        
        // Keep only last 100 sessions
        if history.sessions.len() > 100 {
            history.sessions = history.sessions.into_iter().rev().take(100).rev().collect();
        }
        
        self.save_history().await
    }

    /// Get launch history
    pub async fn get_history(&self) -> LaunchHistory {
        self.history.read().await.clone()
    }

    /// Check for updates
    pub async fn check_for_updates(&self) -> Result<Option<String>> {
        // This would typically check a remote endpoint for new versions
        // For now, return None (no updates)
        Ok(None)
    }

    /// Validate Steam installation
    pub async fn validate_steam_installation(&self, path: &str) -> bool {
        let steam_exe = PathBuf::from(path).join("steam.exe");
        steam_exe.exists()
    }
}

/// FFI-safe functions for C# interop
pub mod ffi {
    use super::*;
    use std::ffi::{CStr, CString};
    use std::os::raw::c_char;
    use std::sync::Once;
    use std::ptr;

    static mut BACKEND: *mut KurakBackend = ptr::null_mut();
    static INIT: Once = Once::new();

    /// Initialize the backend (call from C#)
    #[no_mangle]
    pub extern "C" fn kurak_backend_init() -> i32 {
        INIT.call_once(|| {
            // Initialize logging
            env_logger::Builder::from_default_env()
                .filter_level(log::LevelFilter::Info)
                .format(|buf, record| {
                    use std::io::Write;
                    writeln!(buf, "{} [{}] {}: {}", 
                        chrono::Local::now().format("%Y-%m-%d %H:%M:%S%.3f"),
                        record.level(),
                        record.target(),
                        record.args()
                    )
                })
                .init();
            
            log::info!("Initializing Kurak backend v1.0.0");
            
            let rt = tokio::runtime::Runtime::new().unwrap();
            match rt.block_on(KurakBackend::new()) {
                Ok(backend) => {
                    unsafe {
                        BACKEND = Box::into_raw(Box::new(backend));
                    }
                    log::info!("Kurak backend initialized successfully");
                }
                Err(e) => {
                    log::error!("Failed to initialize Kurak backend: {}", e);
                    return -1;
                }
            }
        });
        
        if unsafe { BACKEND.is_null() } {
            -1
        } else {
            0
        }
    }

    /// Get Steam path as C string
    #[no_mangle]
    pub extern "C" fn kurak_get_steam_path() -> *mut c_char {
        unsafe {
            if BACKEND.is_null() {
                return ptr::null_mut();
            }
            
            let rt = tokio::runtime::Runtime::new().unwrap();
            let config = rt.block_on((*BACKEND).get_config());
            
            if let Some(path) = config.steam_path {
                CString::new(path).unwrap().into_raw()
            } else {
                ptr::null_mut()
            }
        }
    }

    /// Free C string
    #[no_mangle]
    pub extern "C" fn kurak_free_string(s: *mut c_char) {
        if !s.is_null() {
            unsafe {
                let _ = CString::from_raw(s);
            }
        }
    }
}
