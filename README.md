## 第一次安裝

需要先安裝 Docker（例如 OrbStack 或 Docker Desktop）和 [Ollama](https://ollama.com)，並確認兩者都已啟動。

1. 建立 `.env`：

   ```bash
   cp .env.example .env
   ```

2. 產生一組 secret，把 `.env` 裡 `SEARXNG_SECRET=` 後面的 `change-me` 換掉（說明見下方 [SEARXNG_SECRET](#searxng_secret)）：

   ```bash
   openssl rand -hex 32
   ```

3. 下載 embedding 模型和聊天模型。聊天模型依電腦記憶體挑選，下例約 18 GB：

   ```bash
   ollama pull bge-m3
   ollama pull qwen3.8:27b-mlx   # Apple Silicon 用
   ```

4. 啟動服務：

   ```bash
   docker compose up -d
   ```

5. 打開 <http://localhost:3000>，建立管理員帳號。畫面還沒出來的話，用 `docker logs -f open-webui` 看啟動進度。

網路搜尋和 embedding 的設定已寫在 `docker-compose.yaml`，全新安裝時會自動帶入，不用到管理員面板設定。裝好後建議問一題需要上網的問題、上傳一份小文件提問，確認兩者都正常。

## SEARXNG_SECRET

不用跟任何服務申請，這是自己產生的一串隨機字串，SearXNG 用它來做內部簽章。只要夠長、夠隨機、不公開即可。

產生方法：

```bash
openssl rand -hex 32
```

把輸出貼到 `.env`（還沒有這個檔案的話，先執行 `cp .env.example .env`）：

```
SEARXNG_SECRET=剛剛產生的那串
```

`.env.example` 裡的 `change-me` 只是佔位用。真正的值只放在 `.env`（已被 git 忽略），不要寫進 `.env.example`。

之後要換一組新的，改完執行以下指令套用：

```bash
docker compose up -d searxng
```

## 不從 Hugging Face 下載 embedding 模型

Open WebUI 預設會在第一次啟動時，從 Hugging Face 下載 embedding 模型 `all-MiniLM-L6-v2`（用於文件問答、知識庫等 RAG 功能），下載完成前網頁打不開。本專案改用主機上的 Ollama 做 embedding，啟動時就不用下載它。

### 設定

1. 安裝並啟動 Ollama，下載 embedding 模型（約 1.2 GB）：

   ```bash
   ollama pull bge-m3
   ```

2. 啟動服務：

   ```bash
   docker compose up -d
   ```

`docker-compose.yaml` 已經設好以下預設值，要改的話寫在 `.env`：

```
RAG_EMBEDDING_ENGINE=ollama
RAG_EMBEDDING_MODEL=bge-m3
RAG_OLLAMA_BASE_URL=http://host.docker.internal:11434
```

`host.docker.internal` 讓容器連到主機，`11434` 是 Ollama 的預設連接埠。

### 已經啟動過的安裝

設定會存進 `open-webui` volume，之後改環境變數可能不會生效。請到管理員面板的「Documents（文件）」，把 embedding 引擎改成 Ollama、模型填 `bge-m3`，然後儲存。換模型後，之前上傳的文件要重新索引。

## Web Search 加速：略過 embedding

`docker-compose.yaml` 預設開啟以下兩項，網頁搜尋只拿搜尋摘要，直接交給聊天模型，不經過 embedding 模型：

```
BYPASS_WEB_SEARCH_WEB_LOADER=true
BYPASS_WEB_SEARCH_EMBEDDING_AND_RETRIEVAL=true
```

代價是回答的細節較少。如果把 `BYPASS_WEB_SEARCH_WEB_LOADER` 改成 `false` 抓網頁全文，建議 `BYPASS_WEB_SEARCH_EMBEDDING_AND_RETRIEVAL` 也改回 `false`，否則內容容易超出模型的 context。

套用設定：

```bash
docker compose up -d
```

已經啟動過的安裝，設定存在 `open-webui` volume 裡，改環境變數可能不會生效。請到管理員面板的「Web Search」，打開 **Bypass Embedding and Retrieval** 和 **Bypass Web Loader**，然後儲存。

## Web Search 加速：停用常失敗的搜尋引擎

SearXNG 會同時詢問多個搜尋引擎。測試時以下引擎常失敗，拖慢搜尋，所以在 `searxng/config/settings.yml` 停用：

| 引擎 | 當時的錯誤 |
|---|---|
| `brave` | 逾時 |
| `duckduckgo` | 被 CAPTCHA 擋 |
| `wikidata` | 拒絕存取 |

```yaml
engines:
  - name: brave
    disabled: true
  - name: duckduckgo
    disabled: true
  - name: wikidata
    disabled: true
```

修改後重啟 SearXNG 套用：

```bash
docker compose restart searxng
```

要恢復某個引擎，刪掉對應的項目再重啟。

注意：停用後的少量測試中，結果全部來自 `google cse`。如果搜尋突然沒有結果，先把停用的引擎開回來，或啟用其他引擎。

## 更新版本

映像版本由 `.env` 的 `OPEN_WEBUI_VERSION`（預設 `main`）和 `SEARXNG_VERSION`（預設 `latest`）控制。更新流程：

1. （建議）先到 [Open WebUI releases](https://github.com/open-webui/open-webui/releases) 和 [SearXNG releases](https://github.com/searxng/searxng/releases) 確認新版本，再更新 `.env` 裡的版本變數。
2. 拉新映像並重建容器：

   ```bash
   docker compose pull
   docker compose up -d
   ```

3. 確認狀態：`docker compose ps` 兩個服務都應是 `healthy`，再打開 <http://localhost:3000> 檢查是否正常。

出問題時把版本變數改回舊值，再執行一次 `docker compose pull && docker compose up -d` 即可回退。

## 備份與還原

Open WebUI 的帳號、聊天記錄、知識庫都存在名為 `local-llm_open-webui` 的 volume（實際名稱以 `docker volume ls` 為準）。

備份（服務執行中也可以做）：

```bash
docker run --rm -v local-llm_open-webui:/data -v "$PWD":/backup alpine \
  tar czf /backup/open-webui-backup.tar.gz -C /data .
```

還原（先停止服務）：

```bash
docker compose down
docker run --rm -v local-llm_open-webui:/data -v "$PWD":/backup alpine \
  sh -c 'find /data -mindepth 1 -delete && tar xzf /backup/open-webui-backup.tar.gz -C /data'
docker compose up -d
```

SearXNG 只有搜尋快取，不需要備份。

## 疑難排解

### 網頁打不開（http://localhost:3000）

1. `docker compose ps` 確認兩個服務都在執行且狀態是 `healthy`。
2. `docker logs open-webui` 看啟動日誌；第一次啟動或更新版本後需要較多時間。
3. 確認 Ollama 有在執行且模型已下載：`ollama list` 應看到 `bge-m3`（以及聊天模型）。

### Web search 沒有結果

1. 先直接測 SearXNG：打開 <http://localhost:8080/search?q=test>，確認有結果。
2. 有結果的話，問題在 Open WebUI：到管理員面板的「Web Search」確認引擎選 searxng、query URL 正確。
3. 停用的搜尋引擎可能讓結果變少（見上方「停用常失敗的搜尋引擎」）；必要時把引擎開回來或啟用其他引擎。

### 文件問答 / embedding 失敗

1. 確認 Ollama 在執行、`bge-m3` 已下載（`ollama list`）。
2. 容器是透過 `host.docker.internal:11434` 連到主機的 Ollama；確認 `.env` 的 `RAG_OLLAMA_BASE_URL` 正確。
3. 已啟動過的安裝，設定存在 volume 裡，改環境變數可能不生效：到管理員面板的「Documents」確認 embedding 引擎是 Ollama、模型是 `bge-m3`（見上方「不從 Hugging Face 下載 embedding 模型」）。
