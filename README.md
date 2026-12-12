# Local LLM Stack

English | [繁體中文](README.zh-TW.md)

A local LLM stack: Docker Compose runs Open WebUI and SearXNG; the chat model and embeddings are served by Ollama on the host.

## First-time installation

You need Docker (e.g. OrbStack or Docker Desktop) and [Ollama](https://ollama.com) installed, with both running.

1. Create `.env`:

   ```bash
   cp .env.example .env
   ```

2. Generate a secret and replace the `change-me` after `SEARXNG_SECRET=` in `.env` (details in [SEARXNG_SECRET](#searxng_secret) below):

   ```bash
   openssl rand -hex 32
   ```

3. Pull the embedding model and a chat model. Pick the chat model based on your machine's memory (see [Choosing a chat model](#choosing-a-chat-model)); the example below is about 35 GB:

   ```bash
   ollama pull bge-m3
   ollama pull qwen4:35b-a3b-nvfp4   # Model list: https://ollama.com/models
   ```

4. Start the services:

   ```bash
   docker compose up -d
   ```

5. Open <http://localhost:3000> and create an admin account. If the page doesn't come up, follow the startup progress with `docker logs -f open-webui`.

The web search and embedding settings are already in `docker-compose.yaml` and are picked up automatically on a fresh install, so no admin panel configuration is needed. After installing, it's worth asking one question that requires web access and uploading a small document to ask about, to confirm both work.

## Choosing a chat model

The download size is the first number to check: it is the memory the weights occupy while the model runs. As a rule of thumb, a Q4-quantized model needs roughly 0.6–0.7 GB per billion parameters, plus 1–3 GB for the context (KV cache). The download size is not the total memory either—add 20–30% for the context and keep room for your OS and other apps.

Picks by memory (download sizes from the Ollama library, checked December 2026—verify on the [model list](https://ollama.com/models) before a large download):

| RAM | Everyday chat | Coding | Notes |
| --- | --- | --- | --- |
| 16 GB | `qwen3.5:9b` (~6.6–7.6 GB) | `qwen2.5-coder:14b` (~9 GB, Q4) | `gpt-oss:20b` (~14 GB) is a stretch—close other apps first |
| 32 GB | `qwen3.8:27b` (~18 GB) or `gemma4:31b` (~19–20 GB) | `qwen3-coder:30b` (~19 GB) | `devstral-small-2` (~15 GB) is also good for code |
| 64 GB | `qwen4:35b-a3b-nvfp4` (~36 GB) | same (qwen4 is strong at coding/agents) | `deepseek-r1:70b` (~43 GB) for reasoning |
| 128 GB | `qwen3.5:122b` (~81 GB) | `gpt-oss:120b` (~65 GB) | both need well more memory than their download size |

Notes:

- **MoE speed**: `qwen3-coder:30b` and `qwen4:35b-a3b` are mixture-of-experts (MoE) models—they pay the memory of the total parameters but generate at the speed of the active ones, so they feel like a small model with the judgment of a large one.
- **Qwen generations move fast**: the library currently has `qwen3`, `3.5`, `3.6`, `3.8`, and `4` side by side. Start with the newest that fits; this table is a starting point, not a verdict.
- **Download size ≠ memory used**: confusing the two is the number-one reason people download a model and conclude local models are weak.

## SEARXNG_SECRET

You don't need to request it from any service: it's a random string you generate yourself, and SearXNG uses it for internal signing. It just needs to be long enough, random enough, and kept private.

Generate it with:

```bash
openssl rand -hex 32
```

Paste the output into `.env` (if you don't have the file yet, run `cp .env.example .env` first):

```
SEARXNG_SECRET=<the string you just generated>
```

The `change-me` in `.env.example` is only a placeholder. Keep the real value in `.env` (git-ignored) only; don't write it into `.env.example`.

To rotate it later, change the value and apply with:

```bash
docker compose up -d searxng
```

## Skip downloading the embedding model from Hugging Face

By default, Open WebUI downloads the embedding model `all-MiniLM-L6-v2` from Hugging Face on first startup (used for document Q&A, knowledge bases, and other RAG features); the web page won't load until the download finishes. This project uses Ollama on the host for embeddings instead, so nothing is downloaded at startup.

### Setup

1. Install and start Ollama, and pull the embedding model (about 1.2 GB):

   ```bash
   ollama pull bge-m3
   ```

2. Start the services:

   ```bash
   docker compose up -d
   ```

`docker-compose.yaml` already sets the following defaults; override them in `.env` if needed:

```
RAG_EMBEDDING_ENGINE=ollama
RAG_EMBEDDING_MODEL=bge-m3
RAG_OLLAMA_BASE_URL=http://host.docker.internal:11434
```

`host.docker.internal` lets the container reach the host; `11434` is Ollama's default port.

### Installations already started

Settings are stored in the `open-webui` volume, so changing environment variables later may not take effect. Go to the admin panel's "Documents" section, set the embedding engine to Ollama, enter `bge-m3` as the model, and save. After changing the model, previously uploaded documents must be re-indexed.

## Web search speedup: skip embeddings

`docker-compose.yaml` enables the following two options by default: web search only fetches search snippets and passes them directly to the chat model, without going through the embedding model:

```
BYPASS_WEB_SEARCH_WEB_LOADER=true
BYPASS_WEB_SEARCH_EMBEDDING_AND_RETRIEVAL=true
```

The trade-off is that answers contain fewer details. If you set `BYPASS_WEB_SEARCH_WEB_LOADER` to `false` to fetch full pages, also set `BYPASS_WEB_SEARCH_EMBEDDING_AND_RETRIEVAL` back to `false`; otherwise the content easily exceeds the model's context.

Apply the settings:

```bash
docker compose up -d
```

For installations already started, the settings live in the `open-webui` volume and changing environment variables may not take effect. Go to the admin panel's "Web Search", turn on **Bypass Embedding and Retrieval** and **Bypass Web Loader**, and save.

## Web search speedup: disable engines that often fail

SearXNG queries multiple search engines at once. During testing the following engines often failed and slowed searches down, so they are disabled in `searxng/config/settings.yml`:

| Engine       | Error at the time  |
| ------------ | ------------------ |
| `brave`      | Timeouts           |
| `duckduckgo` | Blocked by CAPTCHA |
| `wikidata`   | Access denied      |

```yaml
engines:
  - name: brave
    disabled: true
  - name: duckduckgo
    disabled: true
  - name: wikidata
    disabled: true
```

After changing, restart SearXNG to apply:

```bash
docker compose restart searxng
```

To re-enable an engine, delete its entry and restart.

Note: in a small test after disabling, all results came from `google cse`. If search suddenly returns no results, re-enable the disabled engines or enable other engines first.

## Updating versions

Image versions are controlled by `OPEN_WEBUI_VERSION` (default `main`) and `SEARXNG_VERSION` (default `latest`) in `.env`. Update procedure:

1. (Recommended) First check the new versions at [Open WebUI releases](https://github.com/open-webui/open-webui/releases) and [SearXNG releases](https://github.com/searxng/searxng/releases), then update the version variables in `.env`.
2. Pull the new images and recreate the containers:

   ```bash
   docker compose pull
   docker compose up -d
   ```

3. Check the status: `docker compose ps` should show both services as `healthy`, then open <http://localhost:3000> to confirm everything works.

If something goes wrong, revert the version variables and run `docker compose pull && docker compose up -d` again to roll back.

## OpenCode chat model (optional)

`qwen4-coder.Modelfile` builds `qwen4-coder`, a chat model tuned for coding agents like OpenCode, on top of `qwen4:35b-a3b-nvfp4`: 64K context, the official thinking-mode sampling parameters, and a software-engineering system prompt.

Build it with:

```bash
ollama create qwen4-coder -f qwen4-coder.Modelfile
```

Then pick `qwen4-coder` in OpenCode. 64K context is a starting point: if OpenCode triggers compaction often, raise `num_ctx` in the Modelfile (check memory with `ollama ps` first) and rebuild.

## Backup and restore

Open WebUI's accounts, chat history, and knowledge base are stored in a volume named `local-llm-stack_open-webui` (the actual name may differ; check with `docker volume ls`).

Backup (can be done while the services are running):

```bash
docker run --rm -v local-llm-stack_open-webui:/data -v "$PWD":/backup alpine \
  tar czf /backup/open-webui-backup.tar.gz -C /data .
```

Restore (stop the services first):

```bash
docker compose down
docker run --rm -v local-llm-stack_open-webui:/data -v "$PWD":/backup alpine \
  sh -c 'find /data -mindepth 1 -delete && tar xzf /backup/open-webui-backup.tar.gz -C /data'
docker compose up -d
```

SearXNG only holds a search cache; no backup needed.

## Troubleshooting

### The web page won't open (http://localhost:3000)

1. Run `docker compose ps` and confirm both services are running and `healthy`.
2. Check the startup logs with `docker logs open-webui`; the first start or an update takes longer.
3. Confirm Ollama is running and the models are downloaded: `ollama list` should show `bge-m3` (and the chat model).

### Web search returns no results

1. Test SearXNG directly first: open <http://localhost:8080/search?q=test> and confirm there are results.
2. If there are results, the problem is in Open WebUI: go to the admin panel's "Web Search" and confirm the engine is searxng and the query URL is correct.
3. Disabled engines may reduce the number of results (see "disable engines that often fail" above); re-enable them or enable other engines if needed.

### Document Q&A / embedding failures

1. Confirm Ollama is running and `bge-m3` is downloaded (`ollama list`).
2. The container reaches the host's Ollama via `host.docker.internal:11434`; confirm `RAG_OLLAMA_BASE_URL` in `.env` is correct.
3. For installations already started, settings live in the volume and changing environment variables may not take effect: go to the admin panel's "Documents" and confirm the embedding engine is Ollama and the model is `bge-m3` (see "skip downloading the embedding model from Hugging Face" above).
