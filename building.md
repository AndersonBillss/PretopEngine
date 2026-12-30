## Note

- Always run build commands from the **project root directory**.

# Building the Engine for Windows

## Prerequisites

Make sure the following tools are installed and available in your system `PATH`:

- **git**
- **UV**
- **Python**
- **MSVC Build Tools**
  - Install via **Visual Studio Installer**
  - Include the **Desktop development with C++** workload. 
  - Make sure the following boxes are checked in the optional section in installation details:
    - MSVC Build Tools for x64/x86 (Latest)
    - C++ ATL for x64/x86 (Latest MSVC)
    - C++ CMake tools for Windows
    - Windows 11 SDK

---

## Build Instructions

1. Open an **MSVC Developer Command Prompt** (Often called **Developer Command Prompt for VS**). This ensures the compiler and environment variables are set correctly. 

**Note** MSVC Developer Command Prompt sometimes defaults to the 32 bit version (x86). To double-check, run `where cl.exe` in the command prompt. If the filepath has x64, you may continue onto step two. If the filepath has x86, follow these steps.
- Right click on **Developer Command Prompt for VS** and open the file location of the shortcut.
- Right click on the shortcut in File Explorer and click properties.
- Add these two flags to the Target field: `-arch=amd64 -host_arch=amd64`.
- Close and reopen **Developer Command Prompt for VS**, then verify the x64 version is being used with `where cl.exe`.

2. Sync uv project:

   ```
   uv sync
   ```

3. Run the setup build:

   ```
   uv run cli.py setup
   ```

4. import assets:

   ```
   uv run cli.py import
   ```

5. Run the engine:

   ```
   uv run cli.py run native
   ```

# Building the Engine for Linux 

## Prerequisites

Make sure the following tools are installed and available in your system `PATH`:

- **git**
- **UV**
- **Python**
- **CMake**
- **Ninja**

Install the following dependencies:

- **libxrandr-dev**
- **libxinerama-dev**
- **libxcursor-dev**
- **libxi-dev**
- **libx11-xcb-dev**
- **libwayland-dev**
- **libxkbcommon-dev**
- **mesa-common-dev**
- **pkg-config**
- **python3-dev**

## Build instructions

1. Sync uv project:

   ```
   uv sync
   ```

2. Run the setup build:

   ```
   uv run python cli.py setup
   ```

3. import assets:

   ```
   uv run cli.py import
   ```

4. Run the engine:

   ```
   uv run python cli.py run native
   ```

# Building the Engine for Mac

## Prerequisites

Make sure the following tools are installed and available in your system `PATH`:

- **git**
- **UV**
- **Python**
- **CMake**
- **Ninja**
- **XCode 12.2+ (For Apple Clang)**

---

## Build Instructions

1. Sync uv project:

   ```
   uv sync
   ```

2. Run the setup build:

   ```
   uv run cli.py setup
   ```

3. import assets:

   ```
   uv run cli.py import
   ```

4. Run the engine:

   ```
   uv run cli.py run native
   ```

# Building the Engine for Web

## Prerequisites

Download and install the **[Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)**.

After installation, activate the Emscripten environment and make sure the following tools are available in your system `PATH`:

- **Python**
- **CMake**
- **emcmake** (provided by the Emscripten SDK)

## Build Instructions

Follow the setup instructions for whatever OS your are using. Build and run the web target with:

```
uv run python cli.py run web
```