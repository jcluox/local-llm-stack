# Project instructions

本專案是本地 LLM 基礎設施：用 Docker Compose 執行 Open WebUI 與 SearXNG；聊天模型與 embedding 由主機上的 Ollama 提供。

## 結構

- `docker-compose.yaml`：`open-webui`（host port 3000）與 `searxng`（host port 8080）兩個服務
- `.env`：本機設定與 secrets（已被 git 忽略）；`.env.example` 是範本
- `searxng/config/settings.yml`：SearXNG 搜尋引擎設定
- `scratch/quicksort.cpp`：與本專案主題無關的演算法練習

## 規則

- README 與文件以繁體中文書寫；新增內容跟隨所在檔案的既有語言。
- Secrets（如 `SEARXNG_SECRET`）只放在 `.env`，不要寫進 `.env.example`，也不要 commit 進 git。
- 映像版本由 `.env` 的 `OPEN_WEBUI_VERSION` / `SEARXNG_VERSION` 控制；升級時有意識地更新版本號，不要直接依賴浮動 tag 的預設行為。
- 服務埠只綁 `127.0.0.1`，不要暴露到區網。

## 驗證

- 改 `docker-compose.yaml` 或 `.env` 後，先跑 `docker compose config` 確認能正確解析。
- 套用變更：`docker compose up -d`；searxng 有 healthcheck，open-webui 會等它就緒才啟動。
- 注意：Open WebUI 的部分設定存進 volume，改環境變數可能不生效，要到管理員面板確認（細節見 README）。
