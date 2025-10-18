use std::env;
use std::path::Path;

fn main() {
    // Tell cargo to rerun this build script if any of these files change
    println!("cargo:rerun-if-changed=src/lib.rs");
    println!("cargo:rerun-if-changed=build.rs");

    // Set up FFI bindings generation
    let crate_dir = env::var("CARGO_MANIFEST_DIR").unwrap();
    
    // Generate FFI bindings if cbindgen is available
    if let Ok(_) = which::which("cbindgen") {
        let cbindgen_config = cbindgen::Config {
            language: cbindgen::Language::C,
            header: Some("/* Kurak Backend FFI Header */".to_string()),
            include_guard: Some("KURAK_BACKEND_H".to_string()),
            ..Default::default()
        };

        cbindgen::generate_with_config(&crate_dir, cbindgen_config)
            .expect("Unable to generate bindings")
            .write_to_file("target/kurak_backend.h");
    }

    // Set up Windows-specific build configuration
    if cfg!(target_os = "windows") {
        println!("cargo:rustc-link-lib=advapi32");
        println!("cargo:rustc-link-lib=user32");
        println!("cargo:rustc-link-lib=kernel32");
        println!("cargo:rustc-link-lib=shell32");
        println!("cargo:rustc-link-lib=ole32");
        println!("cargo:rustc-link-lib=oleaut32");
        println!("cargo:rustc-link-lib=uuid");
    }

    // Set up version information
    let version = env::var("CARGO_PKG_VERSION").unwrap();
    println!("cargo:rustc-env=KURAK_VERSION={}", version);
    
    // Set build timestamp
    let build_time = chrono::Utc::now().format("%Y-%m-%d %H:%M:%S UTC");
    println!("cargo:rustc-env=KURAK_BUILD_TIME={}", build_time);
}
