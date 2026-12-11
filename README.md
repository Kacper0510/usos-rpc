<h1 align="center">USOS Discord Rich Presence</h1>

A simple C++ console executable which shows up as an activity in [Discord](https://discord.com/) when run.
The activity contains information about current classes and/or lectures when linked to your [USOS](https://www.usos.edu.pl/) timetable.

## Features

* **Real-time timetable presence**: Shows current class details or countdown to the next upcoming event.
* **iCalendar / webcal support**: Fetches timetable data directly from remote URLs or local `.ics` files.
* **Customizable presence**: Configurable status format using dynamic placeholders.
* **Dynamic image mapping**: Assign Discord Rich Presence icons to subjects and event types.
* **Event type aliases**: Friendly aliases for abbreviated class types (e.g. lectures, labs).
* **Event skipping & restoring**: Skip individual classes, recurring events, or entire days via CLI.
* **Hot reload**: Update configuration on a running instance without restarting.
* **Single-instance locking**: Ensures only one service instance runs at a time.
* **Time simulation**: Test and preview presence for any date and time.
* **Autostart service**: Easy background service installation for Linux (systemd) and Windows (registry).
* **Modern C++**: Written in C++23 using C++20 modules and many other new language features.

## Pre-built binaries

### Full releases

Go to the [latest GitHub release](https://github.com/Kacper0510/usos-rpc/releases/latest) and there you will find executable files
ready to be run, both for Windows and Linux.

### Development builds

Alternatively, if you want to try out the latest features, which might or might not even work, check out
[GitHub Actions](https://github.com/Kacper0510/usos-rpc/actions). They are run for every new commit and contain
artifacts with appropriate executables.

## First steps

Follow these steps to set up and run `usos-rpc` for the first time:

### 1. Generate configuration files

Run `usos-rpc` in service mode (without arguments) once to automatically copy the default configuration files (`config.toml` and `skips.toml`) to your configuration directory:
```sh
$ usos-rpc
```
*(The program will exit with an error asking you to complete the configuration).*

To print the path to your configuration directory, run:
```sh
$ usos-rpc config
```
Default locations:
* **Linux**: `~/.config/usos-rpc/`
* **Windows**: `%AppData%\usos-rpc\`

*(You can also override this location by setting the `USOS_RPC_DIR` environment variable).*

### 2. Export your USOS calendar link

1. Log into your university's **USOSweb** portal.
2. Navigate to your schedule/timetable (e.g. *Mój USOSweb* -> *Plan zajęć*).
3. Find the export button (usually in the top-right corner of the timetable view) and copy your personal **iCalendar / webcal** link. Alternatively, download and use a local `.ics` file.

### 3. Create a Discord application

1. Go to the [Discord Developer Portal](https://discord.com/developers/applications).
2. Click **New Application** and enter a name (e.g. `USOS` or `Studying` - this name will appear as your activity title in Discord).
3. In the **General Information** tab, copy the **Application ID**.
4. *(Optional)* Under **Rich Presence** -> **Art Assets**, upload images for your subjects or event types if you plan to configure custom icons.

### 4. Edit `config.toml`

Open `config.toml` inside your configuration directory and fill in the required fields:
```toml
calendar = "webcal://apps.usos.<your_university>.edu.pl/services/tt/upcoming_ical?user_id=xxx&key=xxx"
discord_app_id = "123456789012345678"
```
You can also adjust other settings such as `idle_refresh_rate`, `status_format`, `location_format`, `[type_aliases]`, and `[images]`.

### 5. Run the application

With Discord running on your machine, launch `usos-rpc` in service mode:
```sh
$ usos-rpc
```
`usos-rpc` will connect to Discord and immediately display your current or upcoming class!

### 6. (Optional) Install as a background service

To run `usos-rpc` automatically in the background (as a `systemd` user service on Linux, or via the autostart registry on Windows):
```sh
$ usos-rpc install
```
To stop and remove the service, run:
```sh
$ usos-rpc uninstall
```

### 7. Getting help

To view all available commands, options, and flags at any time, run:
```sh
$ usos-rpc --help
```

## Building the project yourself

Dependencies to install before building:
* [CMake](https://cmake.org/) ≥ 3.28
* Preferred build system which supports C++20 modules, e.g. [Ninja](https://ninja-build.org/)
* Preferred C/C++ compiler, e.g. [Clang](https://clang.llvm.org/) >= 20 or [GCC](https://gcc.gnu.org/) ≥ 16 or [MSVC](https://learn.microsoft.com/en-us/cpp/) ≥ 14.52

First, clone the repository to your hard drive:
```sh
$ git clone https://github.com/Kacper0510/usos-rpc
$ cd usos-rpc
```

To prepare the build, run the following commands:
```sh
usos-rpc$ mkdir build
usos-rpc$ cd build
usos-rpc/build$ cmake ..
```

Then, run your build system, for example:
```sh
usos-rpc/build$ ninja usos-rpc
# ------------------- OR -------------------
usos-rpc/build$ cmake --build . -t usos-rpc
```

Finally, run the executable that was generated in the `bin` directory.

## Running unit tests

The project includes unit tests written with [Boost.Test](https://www.boost.org/doc/libs/release/libs/test/).

To build and run all unit tests, execute the `check` target from your `build` directory:
```sh
usos-rpc/build$ ninja check
# ------------------- OR -------------------
usos-rpc/build$ cmake --build . -t check
```

Alternatively, you can run CTest directly:
```sh
usos-rpc/build$ ctest --output-on-failure
```

## AI usage disclaimer

This is not a so-called "vibe-coded" project. Most of the code was written by me, not by using agentic AI tools. AI tools were only used for some minor tasks, such as generating tests, writing documentation, finding bugs or suggesting code improvements. I have not used AI tools to write any of the core logic or features of this project.
