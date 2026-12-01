#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

use std::{env, path::PathBuf, process::Command};
use tauri::Manager;

fn app_dir() -> Result<PathBuf, Box<dyn std::error::Error>> {
    Ok(env::current_exe()?.parent().ok_or("executable has no parent directory")?.to_path_buf())
}

fn start_backend() {
    let dir = match app_dir() {
        Ok(dir) => dir,
        Err(error) => { eprintln!("WatchTime cannot determine app directory: {error}"); return; }
    };
    let exe = dir.join("WatchTime.exe");
    let config = dir.join("config.json");
    if !exe.is_file() { eprintln!("WatchTime backend missing: {}", exe.display()); return; }
    if !config.is_file() { eprintln!("WatchTime config missing: {}", config.display()); return; }
    match Command::new(&exe)
        .current_dir(&dir)
        .env("WATCHTIME_CONFIG_PATH", &config)
        .spawn()
    {
        Ok(child) => eprintln!("WatchTime backend started from {} (pid={})", exe.display(), child.id()),
        Err(error) => eprintln!("WatchTime backend failed to start: {error}"),
    }
}

#[tauri::command]
fn app_mode() -> &'static str { "personal-desktop" }

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_shell::init())
        .invoke_handler(tauri::generate_handler![app_mode])
        .setup(|app| {
            start_backend();
            #[cfg(desktop)]
            if let Some(window) = app.get_webview_window("main") {
                let _ = window.set_title("WatchTime · 个人影视档案");
            }
            Ok(())
        })
        .run(tauri::generate_context!())
        .expect("error while running WatchTime desktop app");
}
