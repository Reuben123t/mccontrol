# MC Server (`mccontrol`)

A lightweight Omarchy desktop app (C++ / Qt Quick) for starting, stopping, monitoring, and sending console commands to a local **Minecraft Bedrock Dedicated Server** (`minecraft-bedrock.service`).

## Features

- **Start / Stop / Restart** `minecraft-bedrock.service` via `pkexec`
- **Memory (RAM)** usage monitor with a 12 GB limit preset (`MemoryHigh=10G`, `MemoryMax=12G`)
- **Storage Space** monitor against a 10 GB budget for `/srv/minecraft`
- **GPU Monitor** displaying live NVIDIA GPU utilization and VRAM via `nvidia-smi` *(note: Mojang's Bedrock Dedicated Server is CPU-only)*
- **Server Console** to send commands directly to `/run/minecraft-bedrock.stdin` and view recent server logs
- Follows the live Omarchy theme (light/dark, accent, rounding) and language (`en`, `da`)

## Keyboard Shortcuts

| Key | Action |
| --- | --- |
| `Space` | Start or stop the server |
| `R` | Restart the server |
| `L` | Apply 12 GB RAM limit |
| `F5` | Refresh status |
| `?` | Show or hide shortcuts |
| `Q` | Quit |

## Build & Install

Dependencies on Arch Linux / Omarchy: `cmake`, `base-devel`, `qt6-base`, `qt6-declarative`, `qt6-svg`, `qt6-wayland`.

```bash
bin/test
cmake --install build --prefix ~/.local
```

## Companion Omarchy Shell Plugin

For quick status and controls directly in the Omarchy bar, install the companion plugin: [`Reuben123t/omarchy-mcserver-plugin`](https://github.com/Reuben123t/omarchy-mcserver-plugin).

## License

MIT
