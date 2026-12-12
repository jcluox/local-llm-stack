# Project instructions

This project is local LLM infrastructure: Docker Compose runs Open WebUI and SearXNG; the chat model and embedding are provided by Ollama on the host.

## Structure

- `docker-compose.yaml`: two services, `open-webui` (host port 3000) and `searxng` (host port 8080)
- `.env`: local settings and secrets (git-ignored); `.env.example` is the template
- `README.md`: English documentation (primary); `README.zh-TW.md`: Traditional Chinese version
- `searxng/config/settings.yml`: SearXNG search engine settings
- `qwen4-coder.Modelfile`: Ollama Modelfile for the OpenCode chat model (`qwen4-coder`)

## Rules

- Write README and documentation in English (primary); keep the Traditional Chinese version (`README.zh-TW.md`) in sync. New content should follow the existing language of the file it is added to.
- Keep secrets (e.g. `SEARXNG_SECRET`) only in `.env`; do not put them in `.env.example` or commit them to git.
- Image versions are controlled by `OPEN_WEBUI_VERSION` / `SEARXNG_VERSION` in `.env`; when upgrading, bump the version number deliberately and do not rely on the default behavior of floating tags.
- Bind service ports to `127.0.0.1` only; do not expose them to the LAN.

## Verification

- After changing `docker-compose.yaml` or `.env`, run `docker compose config` first to confirm it parses correctly.
- Apply changes with `docker compose up -d`; searxng has a healthcheck, and open-webui starts only after it is ready.
- Note: some Open WebUI settings are stored in a volume, so changing environment variables may not take effect; verify in the admin panel (details in README).
