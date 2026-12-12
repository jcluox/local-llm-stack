# Local LLM Stack

[English](README.md) | 繁體中文

本地 LLM 基礎設施：用 Docker Compose 執行 Open WebUI 與 SearXNG；聊天模型與 embedding 由主機上的 Ollama 提供。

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

3. 下載 embedding 模型和聊天模型。聊天模型依電腦記憶體挑選（見下方[挑選聊天模型](#挑選聊天模型)），下例約 35 GB：

   ```bash
   ollama pull bge-m3
   ollama pull qwen4:35b-a3b-nvfp4   # 模型清單：https://ollama.com/models
   ```

4. 啟動服務：

   ```bash
   docker compose up -d
   ```

5. 打開 <http://localhost:3000>，建立管理員帳號。畫面還沒出來的話，用 `docker logs -f open-webui` 看啟動進度。

網路搜尋和 embedding 的設定已寫在 `docker-compose.yaml`，全新安裝時會自動帶入，不用到管理員面板設定。裝好後建議問一題需要上網的問題、上傳一份小文件提問，確認兩者都正常。

## 挑選聊天模型

下載尺寸是第一個要看的數字：模型執行時，權重會佔用相應的記憶體。經驗法則：Q4 量化的模型約每 10 億參數需要 0.6–0.7 GB，再預留 1–3 GB 給 context（KV cache）。下載尺寸也不等於總記憶體占用——請再加 20–30% 給 context，並留空間給系統和其他程式。

依記憶體建議如下（尺寸為 2026 年 12 月查驗的 Ollama library 下載尺寸——大下載前請先到[模型清單](https://ollama.com/models)確認）：

| RAM | 日常對話 | 寫程式 | 備註 |
| --- | --- | --- | --- |
| 16 GB | `qwen3.5:9b`（~6.6–7.6 GB） | `qwen2.5-coder:14b`（~9 GB，Q4） | `gpt-oss:20b`（~14 GB）勉強可跑，請先關掉其他程式 |
| 32 GB | `qwen3.8:27b`（~18 GB）或 `gemma4:31b`（~19–20 GB） | `qwen3-coder:30b`（~19 GB） | `devstral-small-2`（~15 GB）也很適合程式開發 |
| 64 GB | `qwen4:35b-a3b-nvfp4`（~36 GB） | 同左（qwen4 本身擅長 coding/agent） | 推理可試 `deepseek-r1:70b`（~43 GB） |
| 128 GB | `qwen3.5:122b`（~81 GB） | `gpt-oss:120b`（~65 GB） | 兩者都需比下載尺寸更多的記憶體，請留足夠 headroom |

注意：

- **MoE 的速度特性**：`qwen3-coder:30b`、`qwen4:35b-a3b` 這類 mixture-of-experts（MoE）模型，記憶體按總參數計、生成速度按啟動參數跑，因此「像小模型一樣快、像大模型一樣聰明」。
- **Qwen 世代更新很快**：library 目前同時有 `qwen3`、`3.5`、`3.6`、`3.8`、`4`。請從能跑的最新世代開始；這張表是起點，不是定論。
- **下載尺寸 ≠ 實際記憶體占用**：搞混這兩點，是新手覺得「本地模型不過如此」最常見的原因。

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

| 引擎         | 錯誤          |
| ------------ | ------------- |
| `brave`      | 逾時          |
| `duckduckgo` | 被 CAPTCHA 擋 |
| `wikidata`   | 拒絕存取      |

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

## OpenCode 聊天模型（選填）

`qwen4-coder.Modelfile` 以 `qwen4:35b-a3b-nvfp4` 為基礎 build 出 `qwen4-coder`，是針對 OpenCode 等編碼代理調整過的聊天模型：64K context、官方 thinking 模式的取樣參數、以及軟體工程用途的系統提示詞。

build 方式：

```bash
ollama create qwen4-coder -f qwen4-coder.Modelfile
```

之後在 OpenCode 選擇 `qwen4-coder` 即可。64K context 是起點：如果 OpenCode 經常觸發 compaction，把 Modelfile 裡的 `num_ctx` 調高（先用 `ollama ps` 確認記憶體用量）再重新 build。

## 備份與還原

Open WebUI 的帳號、聊天記錄、知識庫都存在名為 `local-llm-stack_open-webui` 的 volume（實際名稱以 `docker volume ls` 為準）。

備份（服務執行中也可以做）：

```bash
docker run --rm -v local-llm-stack_open-webui:/data -v "$PWD":/backup alpine \
  tar czf /backup/open-webui-backup.tar.gz -C /data .
```

還原（先停止服務）：

```bash
docker compose down
docker run --rm -v local-llm-stack_open-webui:/data -v "$PWD":/backup alpine \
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
