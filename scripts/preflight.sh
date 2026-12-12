#!/usr/bin/env bash
#
# preflight.sh — check that this machine is ready for the local LLM stack.
#
# Run this BEFORE `docker compose up -d`. It is read-only: it reports what is
# missing so you can fix it, and it never changes anything.
#
# Usage:
#   ./scripts/preflight.sh                # check the basics
#   ./scripts/preflight.sh qwen4-coder    # also check that this chat model is pulled
#
set -uo pipefail

# Use colors only when writing to a terminal.
if [ -t 1 ]; then
  GREEN=$'\033[32m'; RED=$'\033[31m'; RESET=$'\033[0m'
else
  GREEN=""; RED=""; RESET=""
fi

PASS=0
FAIL=0
ok()   { printf '  %s[ ok ]%s  %s\n' "$GREEN" "$RESET" "$1"; PASS=$((PASS+1)); }
bad()  { printf '  %s[FAIL]%s  %s\n' "$RED" "$RESET" "$1"; FAIL=$((FAIL+1)); }
note() { printf '  [note]  %s\n' "$1"; }

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ENV_FILE="$ROOT/.env"

echo
echo "Local LLM stack — preflight"
echo "==========================="
echo

# --- Docker ---
if command -v docker >/dev/null 2>&1; then
  ok "Docker is installed"
  if docker info >/dev/null 2>&1; then
    ok "Docker daemon is running"
  else
    bad "Docker daemon is not running — start Docker, then re-run"
  fi
else
  bad "Docker is not installed — install Docker Desktop or OrbStack"
fi

# --- Ollama ---
if command -v ollama >/dev/null 2>&1; then
  if curl -fsS --max-time 3 http://127.0.0.1:11434/api/version >/dev/null 2>&1; then
    ok "Ollama is running (port 11434)"
  else
    bad "Ollama is installed but not responding — run 'ollama serve'"
  fi
else
  bad "Ollama is not installed — install it from https://ollama.com"
fi

# --- .env ---
if [ -f "$ENV_FILE" ]; then
  ok ".env is present"
  secret="$(sed -n 's/^SEARXNG_SECRET=//p' "$ENV_FILE" | head -n1)"
  if [ -z "$secret" ] || [ "$secret" = "change-me" ]; then
    bad "SEARXNG_SECRET is not set — run 'openssl rand -hex 32' and paste it into .env"
  else
    ok "SEARXNG_SECRET is set"
  fi
else
  bad ".env is missing — run 'cp .env.example .env'"
fi

# --- Embedding model ---
if command -v ollama >/dev/null 2>&1 && [ -f "$ENV_FILE" ]; then
  emb="$(sed -n 's/^RAG_EMBEDDING_MODEL=//p' "$ENV_FILE" | head -n1)"
  emb="${emb:-bge-m3}"
  if ollama list 2>/dev/null | awk 'NR>1{print $1}' | grep -q "^${emb}"; then
    ok "Embedding model '${emb}' is pulled"
  else
    bad "Embedding model '${emb}' is not pulled — run 'ollama pull ${emb}'"
  fi
fi

# --- Optional chat model (pass it as the first argument) ---
chat_model="${1:-}"
if [ -n "$chat_model" ] && command -v ollama >/dev/null 2>&1; then
  if ollama list 2>/dev/null | awk 'NR>1{print $1}' | grep -q "^${chat_model}"; then
    ok "Chat model '${chat_model}' is pulled"
  else
    bad "Chat model '${chat_model}' is not pulled — run 'ollama pull ${chat_model}'"
  fi
fi

# --- Memory ---
if [ "$(uname -s)" = "Darwin" ]; then
  mem_bytes="$(sysctl -n hw.memsize 2>/dev/null || echo 0)"
  mem_gb=$(( mem_bytes / 1024 / 1024 / 1024 ))
  if [ "$mem_gb" -gt 0 ]; then
    note "Total RAM: ${mem_gb} GB — choose a chat model that fits"
  fi
fi

echo
echo "==========================="
if [ "$FAIL" -gt 0 ]; then
  printf '%s%d check(s) failed.%s Fix the [FAIL] items above, then re-run.\n' "$RED" "$FAIL" "$RESET"
  exit 1
fi
printf '%sAll %d checks passed.%s You can run: docker compose up -d\n' "$GREEN" "$PASS" "$RESET"