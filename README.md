# DraculaBot

The bot gets its settings from a file called `.env`. This file is not committed
to git, so you make your own on each machine you run it on.

To create it, copy the example file and edit it:

    cp .env.example .env

Then open `.env` and set:

- DISCORD_TOKEN — your Discord bot token
- OLLAMA_URL — the address of your Ollama server, like http://host.docker.internal:11434
- OLLAMA_MODEL — which model to use (optional, defaults to qwen3:8b)

Docker reads `.env` automatically when you start the bot. If you change it, run
`make restart` to apply the changes.

Building
1. Requires CMake and DPP, install both before building.

Arch
`pacman -S cmake`
Install dpp via the AUR.
e.g. `yay -S dpp`

2. Clone repo
`git clone github.com/SDreadnoug2/DraculaBot`
`cd DraculaBot`

3. Build via cmake
`cmake -S ./ ./build`
`cmake --build ./build`

