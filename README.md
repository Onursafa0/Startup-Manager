# Windows Startup Manager

A simple console application written in C++ to **list**, **add**, and **remove** startup programs on Windows. It works by manipulating the `Run` registry keys for both the current user and the local machine.

---

## Features

- List all startup programs for the current user and local machine.
- Add new programs to the startup list.
- Remove programs from startup, with protection against deleting critical system applications.
- Color-coded output to distinguish critical system applications from standard entries.
- Prevents removal of critical system applications to protect system stability.

---

## Critical Applications Protection

The program protects important system startup entries such as:

- `svchost.exe`
- `winlogon.exe`
- `explorer.exe`
- `powershell.exe`
- `taskmgr.exe`
- and many others (full list inside the source code).

These entries are marked as **[Critical]** and cannot be removed via this tool.

---

## How It Works

- **Listing startup programs:** Reads the registry keys
  - `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`
  - `HKEY_LOCAL_MACHINE\Software\Microsoft\Windows\CurrentVersion\Run`
  
  and lists their contents with color-coded labels.
  
- **Adding startup programs:** Adds a new string value in the current user's Run registry key.
- **Removing startup programs:** Deletes the value from both current user and local machine Run keys, except if it's a critical application.

---

## Requirements

- Windows operating system.
- Administrator privileges might be required to modify local machine registry keys.
- Built with standard C++ and Windows API.

---

## Building

Use a compiler that supports Windows API calls (e.g., MSVC, MinGW). Example compilation command with MinGW:

```bash
g++ -static -o startup_manager.exe startup_manager.cpp
```

## Usage
Run the compiled executable in a console. You will see a menu:

```bash
==== Windows Startup Manager ====
1. List Startup Programs
2. Add Startup Program
3. Remove Startup Program
4. Exit
Choice: 
```

Enter your choice and follow the prompts.

## Important Notes
- Attempting to remove a critical application will display an error message and prevent removal.

- When adding programs, ensure the full executable path is provided.

- This tool modifies the registry—use with caution and preferably backup your registry beforehand.