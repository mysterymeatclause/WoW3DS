# WoW3DS

**Play World of Warcraft: Vanilla or Wrath of the Lich King on a Nintendo 3DS.** Explore Azeroth, Outland, and Northrend on the top screen and use the touchscreen for your map, bags, spells, quests, and chat.

[Download WoW3DS](https://github.com/ponuno/WoW3DS/releases) · [Wrath of the Lich King](#wrath-of-the-lich-king-335a) · [Installation](#installation) · [Controls](#controls) · [Troubleshooting](#troubleshooting) · [Report a bug](https://github.com/ponuno/WoW3DS/issues)

WoW3DS is an experimental, unofficial client for **World of Warcraft 1.12.1**, **3.3.5a (build 12340)**, and compatible **Turtle WoW** servers.

> [!IMPORTANT]
> **Game files are not included.** You need your own legally obtained game installation. A PC converter prepares the files for your SD card. Once you finish setup, you can play without a PC.

## What you need

| | Requirements |
| --- | --- |
| **Console** | New Nintendo 3DS, New Nintendo 3DS XL, or New Nintendo 2DS XL recommended. Original 3DS and 2DS models have an alternate control scheme, but performance and compatibility are less tested. |
| **Homebrew** | A CIA installer on a console with custom firmware, or the Homebrew Launcher for the `.3dsx` build. |
| **Storage** | A FAT32 SD card and several gigabytes of free space on both the PC and the card. Check the finished output folder for the exact size. |
| **Game data** | A Vanilla 1.12.1, Wrath of the Lich King 3.3.5a, or compatible Turtle WoW installation with `.MPQ` archives in its `Data` folder. |
| **Converter** | Windows for the standalone graphical converter. A [command-line converter](#command-line-converter) is also available for Linux and Windows. |
| **Online play** | Wi-Fi, a compatible server's realmlist address, and an account on that server. |

## Wrath of the Lich King (3.3.5a)

> [!NOTE]
> 3.3.5a support is new. Much of it has been tested only on a PC, against synthetic data and a test server, and not yet on a console or a real server. Please report what breaks.

### What's included

- **Expansion content:** Outland and Northrend, Blood Elves, Draenei, and Death Knights (runes and runic power included).
- **Character:** Talents and dual specialization, glyphs, gems, pet talents, equipment sets, titles, the barber shop, reputation, and hunter stables.
- **Questing and combat:** Quests, spells, auras, loot, combo points, vehicles, and a damage and healing meter (**Fight** tab > **Meter**).
- **Towns:** Vendors, trainers, bags and equipment, bank and guild bank, mail, auction house, trading, and flight paths.
- **Getting around:** Flying mounts, boats, zeppelins, portals, and summons.
- **Playing together:** Parties and raids, ready checks, target marks, loot rolls and master loot, the dungeon finder and raid browser, difficulty settings and lockouts, guild management, and a calendar.
- **PvP:** Duels, battlegrounds, and arenas. Creating a new arena team is not supported, and siege play in Strand of the Ancients and Isle of Conquest is untested and not specifically supported.
- **Achievements:** Categories, progress, statistics, and other players' achievements.
- **Roleplay (optional):** Profiles that are compatible with Total RP 2. Turn them on under **START** > **Roleplay**. You can also edit your own profile on a PC in `rp_<Name>.txt`.
- **Convenience:** Saved logins, **Log out** to character selection, and new-character cinematics.

### Install the 3.3.5a build

| File | What it is |
| --- | --- |
| `3.3.5a N3DS.cia` | For New 3DS and New 2DS XL, 178 MB memory mode. |
| `3.3.5a N3DS 124.cia` | Try this if the 178 MB build starts with a black screen. |
| `w3dproto-3.3.5a.3dsx` | For the Homebrew Launcher. Copy it to `/3ds/w3dproto/`. |
| `WoW3DS-converter-335a.zip` | The Windows converter for your 3.3.5a game files. |

> [!IMPORTANT]
> The 3.3.5a CIAs use the same title IDs as the Vanilla CIAs, so installing one replaces the other. Use the app and converter from the same build.

1. Extract the converter to a folder with a simple path, on a drive with plenty of free space.
2. Run **`convert.bat`**, then drag your game's `Data` folder onto the window and press Enter.
3. Pick what to convert. A single continent is quicker to try; **Everything** takes hours and many gigabytes. The Blood Elf and Draenei starting areas are part of **Outland**.
4. Wait for **Done**, then copy the `3ds` folder inside `sdcard` to the root of your SD card. Game data goes in `/3ds/w3dproto/data/`; settings and saves stay in `/3ds/w3dproto/`.
5. Launch the app, choose **WotLK 3.3.5a** on the login screen, and log in as usual.

### Other converter scripts

| Script | When to use it |
| --- | --- |
| `update-characters.bat` | Rebuilds player race models and the solid shapes of crystals, doors, and other objects without a full conversion. |
| `update-texts.bat` | Writes the text files for the barber shop, titles, and pet talents. |
| `convert-sound.bat` | Converts only sound and intro cinematics. |
| `check-effects.bat` | Reports spell effects that fail to convert. |

The update scripts put their files in their own `new_characters` or `new_texts` folder. Copy the `3ds` folder inside it to your SD card.

### Good to know

- **Saved logins** remember the server, account name, game version, last realm, and last character (up to 20, in `logins.txt`). Passwords are never saved.
- **Death Knights:** AzerothCore by default requires a level 55 character on the account first.
- **Warden:** AzerothCore disconnects clients that do not answer Warden. On your own server, set `Warden.Enabled = 0`. On someone else's server, ask the administrator.

## Installation

The steps below are for **Vanilla 1.12.1** and **Turtle WoW**. For Wrath of the Lich King, see [the 3.3.5a section](#wrath-of-the-lich-king-335a).

### 1. Download the app and converter

Open [GitHub Releases](https://github.com/ponuno/WoW3DS/releases) and download **one console build** and the **Windows converter** from the same release. Extract any ZIP archives first.

| Console build | When to choose it | How to install |
| --- | --- | --- |
| `w3dproto.cia` | Recommended for New 3DS and New 2DS XL. Uses the 178 MB memory mode. | Copy the CIA to your SD card and install it with your CIA installer. |
| `w3dproto-124.cia` | Try this if the 178 MB build starts with a black screen. | Install it the same way. The two CIA builds can coexist. |
| `w3dproto.3dsx` | For the Homebrew Launcher. | Copy it to `/3ds/w3dproto/w3dproto.3dsx` on the SD card. |

The memory numbers refer to **console RAM**, not download size. All builds use the same game data folder.

### 2. Convert your game files on Windows

Use simple paths with Latin characters for the converter, game, and output folders. For example:

| Field | Example |
| --- | --- |
| Converter | `C:\WoW3DS\w3dgui.exe` |
| WoW 1.12 Data folder | `D:\WoW\Data` |
| Output folder | `D:\WoW3DS_out` |

1. Run **`w3dgui.exe`**. It works on its own; no other converter executables are required.
2. Select the game's **`Data` folder** containing the `.MPQ` files. Leave the archives intact.
3. Choose an empty **Output folder** on your PC.
4. Check **Language**. The converter detects your client's language automatically. Choose another installed language if you want different in-game text.
5. Click **Start conversion**. The converter processes all maps, instances, models, interface files, text, and audio in one run. A full conversion can take several hours.
6. When conversion finishes successfully, click **Open output folder**.

> [!TIP]
> The converter's **Language** setting controls text imported from your game files. To change the console menus, open **Settings** in WoW3DS and choose English, Russian, Spanish, German, or French.

### 3. Copy the output to the SD card

Create `/3ds/w3dproto/` at the root of your SD card. Copy the **contents** of the output folder into it, keeping all subfolders intact. You can skip conversion logs and previews.

For example, `D:\WoW3DS_out\ui.w3dp` should end up at `/3ds/w3dproto/ui.w3dp`. The same path applies if you installed a CIA.

```text
SD card/
└── 3ds/
    └── w3dproto/
        ├── w3dproto.3dsx    (Homebrew Launcher only)
        ├── ui.w3dp
        ├── map0.w3dp        (Eastern Kingdoms)
        ├── map1.w3dp        (Kalimdor)
        ├── common.w3dp
        ├── sound/
        └── ...              (other maps, shared packs, and data files)
```

> [!WARNING]
> Keep `map*.w3dp` and `common*.w3dp` from the **same conversion run**. Each map references a specific set of shared assets. Copy every numbered part, including files such as `common1.w3dp`.

**Optional quest markers:** Copy [questdb.bin](tools/questdb/questdb.bin) to `/3ds/w3dproto/questdb.bin` to see quest objective areas on the map.

### 4. Log in and play

1. Enable Wi-Fi and launch WoW3DS from the HOME Menu or Homebrew Launcher.
2. Select **Vanilla** for a standard 1.12.1 server or **Turtle WoW** for a Turtle WoW server.
3. Enter the realmlist address supplied by your server, such as `logon.example.com`, then your account name and password.
4. Connect, choose a realm, and select or create a character. Choose **Enter World**.

Use the **D-pad** and **A** to select entries, or tap the lower screen. **L** and **R** rotate your character. WoW3DS can remember your server and account name in `login.cfg`. It never saves your password.

## Controls

The **top screen** shows the world, minimap, party frames, buffs, and equipment damage warnings. Use the **lower touchscreen** to open tabs, inspect items, assign spells to your hotbar, and read quests.

### New 3DS and New 2DS XL

| Input | Action |
| --- | --- |
| Circle Pad | Move. Push gently to walk or farther to run. |
| C-Stick | Move the camera or aim a targeting ring. |
| **B** | Jump. Hold to swim up. |
| **Y** | Interact or attack. Hold for one second to toggle auto-run. |
| **A** | Cancel, close, or interrupt. |
| **X** | Open the target's context menu. |
| Hold **R** / **L** | Target enemies / friendly units. Aim with the C-Stick. |
| D-pad | Use hotbar slots 1–4. |
| Hold **ZL**, **ZR**, or both | Access extra hotbar sets with the D-pad and face buttons. |
| Hold **L + R** | Access hotbar page, camera zoom, and camera centering controls. |
| **SELECT** | Free camera. Hold and press D-pad left or right to switch touchscreen tabs. |
| **START** | Open the main menu. |

Move the Circle Pad to stop auto-run. For a ground-targeted spell, aim the ring with the C-Stick and press the spell again to cast, or **A** to cancel.

<details>
<summary><strong>Original 3DS and 2DS controls</strong></summary>

Choose the **Old 3DS** control scheme in **Settings**.

| Input | Action |
| --- | --- |
| Circle Pad up / down | Move forward / backward. |
| Circle Pad left / right | Turn. |
| **A** / **B** | Interact / jump. |
| **L** / **R** | Select the next target / attack. |
| Hold **L + Y** | Aim with the Circle Pad. Release to select the target. |
| Tap **Y** | Clear the target. |
| Hold **Y** | Look around with the Circle Pad. Use the D-pad to look or zoom. |
| D-pad | Use hotbar slots 1–4. |
| Tap / hold **X** | Switch hotbar sets / open the target's context menu. |
| Hold **SELECT** for one second | Toggle auto-run. Move the Circle Pad to stop. |
| **START** | Open the menu and access chat. |

</details>

### Touchscreen and settings

- **Bags and Gear:** Inspect equipment, move items, and read books or letters.
- **Spells and Combat:** Review abilities and assign them to your hotbars.
- **Quests and Map:** Track objectives, tap a continent to explore its zones, or zoom and drag the map.
- **Chat and Social:** Scroll through messages and manage your party.
- **Settings:** Change language, controls, audio, display mode, and draw distance. You can also toggle the minimap, quest tracker, and FPS counter.


## Updating

1. Back up `/3ds/w3dproto/`, especially `profiles/`, `pad.txt`, `login.cfg`, `logins.txt`, and your character settings.
2. Install the updated CIA or replace `w3dproto.3dsx`.
3. Check the [release notes](https://github.com/ponuno/WoW3DS/releases) for data changes. If a full conversion is required, use the matching converter and replace all map and shared packs together.

For the higher-resolution minimap, replace **`ui.w3dp`** with a copy generated by the updated converter. If you already have the new file, you can copy it directly.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Black screen after opening the CIA | Try `w3dproto-124.cia` or the Homebrew Launcher build. |
| Missing map, interface, or sound | Check that `ui.w3dp`, the map packs, and `sound/` are directly inside `/3ds/w3dproto/`. Look for an extra output folder in the path. |
| A continent or instance fails to load | Check for missing `map*.w3dp` and numbered `common*.w3dp` files. Recopy the complete set from one conversion. |
| Converter stops or reports errors | Check free disk space, the path names, and the `.MPQ` files in `Data`. Open `log_*.txt` in the output folder to find the failed step. |
| Cannot connect or keep getting disconnected | Check Wi-Fi, the realmlist address, and the selected protocol. Servers that require Warden may reject this client. |
| "This server lists no realms" | Check that the right game version is selected, and that the `address` in the server's `realmlist` table is one your console can reach. |
| Low frame rate | In **Settings**, try the standard 400×240 display mode, lower the scene resolution or draw distance, and reduce effects. |
| Wrong language | Change **Settings** for menus. For imported game text, check **Language** in the converter and regenerate the text files. |

**Still stuck?** [Open an issue](https://github.com/ponuno/WoW3DS/issues/new) with your console model, app version, build format, game version, and steps to reproduce the problem. For terrain or collision issues, enable performance logging, stay near the problem for 5–10 seconds, and attach `perf_events.txt`. For conversion issues, include the relevant `log_*.txt`. Remove personal information before posting.

## Developer reference

<details>
<summary><strong>Build the converter and console app</strong></summary>

Run each command block from the repository root.

**PC converter:** Install Git, CMake 3.20 or newer, and a C++20 compiler. CMake fetches dependencies, including StormLib for MPQ archives and CascLib for supported newer clients. The GUI target is Windows-only.

```sh
cmake -S converter -B converter/build -DCMAKE_BUILD_TYPE=Release -DW3D_STORMLIB=ON -DW3D_CASC=ON
cmake --build converter/build --config Release -j
```

**Console app:** Install devkitPro with devkitARM, libctru, citro3d, and the 3DS homebrew tools. CIA packaging requires `makerom` and `bannertool` on `PATH` or the `MAKEROM` and `BANNERTOOL` make variables. The first build fetches OpenDSP.

```sh
make -C proto3ds
make -C proto3ds cia CIA_MEMORY=124MB
```

</details>

### Command-line converter

<details>
<summary><strong>List languages, refresh the UI, or convert selected assets</strong></summary>

These examples assume `w3dconv` is on your `PATH` and `out/` exists. Replace `/path/to/WoW/Data` with your own client path.

```sh
# List installed languages
w3dconv --data /path/to/WoW/Data --list-locales

# Rebuild the interface, zone maps, and text
w3dconv --data /path/to/WoW/Data --ui --locale enUS -o out/ui.w3dp

# Convert audio
w3dconv --data /path/to/WoW/Data --sound -o out/sound

# Build a small Eastern Kingdoms test area
w3dconv --data /path/to/WoW/Data --map Azeroth --tiles 30 46 34 50 --creatures --players --transports -o out/test.w3dp

# Convert all maps and their shared assets
w3dconv --data /path/to/WoW/Data --all -o out/
```

Run `w3dconv` without arguments for the full option list. For the optional ConsolePort skin, place your own ConsolePort addon folder next to the converter before converting the UI.

</details>

### Source and tests

| Directory | Contents |
| --- | --- |
| [proto3ds](proto3ds/) | Console client, renderer, streaming, controls, audio, and [client tests](proto3ds/tests/) |
| [converter](converter/) | Windows GUI, pack builders, preview tools, and [conversion tests](converter/tests/) |
| [net](net/) | Protocol, game sessions, and [network tests](net/tests/) |
| [common](common/) | File formats shared by the client and converter |
| [tools](tools/) | Diagnostics, pack utilities, and [quest data importers](tools/questdb/README.txt) |
| [docs](docs/) | Technical notes, [offline architecture](docs/OFFLINE_ARCHITECTURE.md), and [performance logging](docs/PERFLOG.md) |

Many tests run on a PC with synthetic data. Check each test script for dependencies, required packs, or session captures.

## Credits

- **[drugpilled / VitaWoW](https://github.com/drugpilled/VitaWoW)** — source of interface, gameplay, and converter improvements adapted for the 3DS controls and dual screens.
- **[WoWee](https://github.com/Kelsidavis/WoWee)** — World of Warcraft client code and technical reference.
- **[AzerothCore](https://github.com/azerothcore/azerothcore-wotlk)** — 3.3.5a protocol and data reference.
- **[Total RP 2](https://github.com/Total-RP/Total-RP-2)** — roleplay profile protocol, for compatibility with the addon. No addon code is included.
- **devkitPro, libctru, citro3d, and OpenDSP** — 3DS development tools, graphics, and audio.
- **StormLib, CascLib, [meshoptimizer](https://github.com/zeux/meshoptimizer), [rg-etc1](https://github.com/richgel999/rg-etc1), minimp3, and stb** — archive access, asset processing, and decoding.
- **[Questie](https://github.com/Questie/Questie) and [QuestieDB](https://github.com/Questie/QuestieDB)** — Classic quest objective data, licensed under GPL-3.0.

## License

WoW3DS is distributed under the [GNU General Public License v3.0](LICENSE). Third-party components retain their respective licenses.

This unofficial fan project is not affiliated with or endorsed by Blizzard Entertainment. World of Warcraft and related trademarks belong to their respective owners. **Please do not redistribute converted game packs.** They contain assets from the original game.

## Support WoW3DS

If you enjoy playing WoW3DS, you can support ponuno's work on Boosty. Thank you!

[![Support ponuno on Boosty](https://img.shields.io/badge/Support_ponuno-Boosty-F15F2C?style=for-the-badge)](https://boosty.to/ponuno/donate)
