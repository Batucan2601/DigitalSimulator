# 🖥️ Digikrom

Digikrom is a **cross-platform** digital logic simulation software built using **Raylib** and **ImGui**. It allows users to design and simulate digital circuits interactively.

![Digikrom Screenshot](assets/screenshot.png)

## 🚀 Features

- 🔌 **Interactive Logic Gate Simulation** (AND, OR, XOR, etc.)
- 🎨 **GUI with Raylib & ImGui**
- 💾 **Save & Load Circuits**
- 🖥️ **Cross-Platform** (Windows, macOS, Linux)
- 📦 **Pre-built Packages** for Easy Installation (`.deb`, `.rpm`, `.exe`, `.dmg`)

---

## 📥 Download & Install

### **🔹 Windows (NSIS Installer)**

1. Download the latest `.exe` installer from [GitHub Releases](https://github.com/batucan2601/DigitalSimulator/releases).
2. Run the installer and follow the on-screen instructions.
3. Launch **Digikrom** from the Start Menu.

### **🍏 macOS (DMG)**

1. Download the `.dmg` file from [GitHub Releases](https://github.com/batucan2601/DigitalSimulator/releases). _(Replace with an actual link of app)_

2. Open the `.dmg` file and **drag the app into the Applications folder**.
3. Launch **Digikrom** from Finder.

### **🐧 Linux (Debian-based: Ubuntu, Mint)**

```sh
wget https://github.com/batucan2601/DigitalSimulator/releases/latest/download/digikrom_1.0_amd64.deb
sudo dpkg -i digikrom_1.0_amd64.deb
sudo apt-get install -f  # Fix dependencies if needed
```

## 🛠️ Building from Source

Dependencies (raylib, Dear ImGui, rlImGui, ImGuiFileDialog, nlohmann/json) are git submodules under `external/`.

```sh
git clone --recursive https://github.com/Batucan2601/DigitalSimulator.git
# or, in an existing clone:
git submodule update --init --recursive

cmake -S . -B build
cmake --build build
./build/bin/Digikrom
```

### Project layout

```
apps/Digikrom/     application entry point
modules/Core/      simulation, components and GUI (static library)
  include/core/    public headers, included as <core/...>
  src/
external/          third-party submodules
cmake/             shared CMake helpers
```

Assets are looked up at runtime next to the executable (`assets/`, or
`../share/digikrom/assets` for installed builds); `DIGIKROM_ASSETS_DIR` overrides this.

**Packaging** (run inside the build directory)

**Linux**

```sh
cpack -G DEB
cpack -G RPM
```

**Windows**

```sh
cpack -G NSIS
```

**macOS**

```sh
cpack -G DragNDrop
```
