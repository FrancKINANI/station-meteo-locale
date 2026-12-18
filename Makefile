.PHONY: help setup up down passwd db ingest api frontend-dev sim test test-js lint backup clean

SIM_SCENARIO ?= rain_front
SIM_SEED ?= 42
SIM_CSV := data/sim/$(SIM_SCENARIO)_$(SIM_SEED).csv

help:
	@echo "setup   uv sync + .env depuis .env.example"
	@echo "up      démarre le broker MQTT (docker compose)"
	@echo "down    arrête le broker"
	@echo "passwd  crée deploy/mosquitto/passwd (interactif)"
	@echo "db      initialise la base SQLite"
	@echo "ingest  worker MQTT → base"
	@echo "api     API + frontend sur :8000"
	@echo "frontend-dev  frontend seul sur :8080 (CORS requis)"
	@echo "sim     rejoue un historique simulé dans le broker"
	@echo "backup  copie cohérente de la base"
	@echo "clean   supprime base, données simulées et caches"
	@echo "test    pytest"
	@echo "lint    ruff check + format"

setup:
	uv sync --extra dev
	test -f .env || cp .env.example .env

up:
	docker compose up -d mosquitto

down:
	docker compose down

passwd:
	@read -p "utilisateur [station]: " u; u=$${u:-station}; \
	docker run --rm -it -v $$PWD/deploy/mosquitto:/mosquitto/config eclipse-mosquitto:2 \
	  mosquitto_passwd -b -c /mosquitto/config/passwd $$u
	@echo "Ajoutez le second compte (platform) sans -c : mosquitto_passwd -b passwd platform"

db:
	uv run python -m services.common.db init

ingest:
	uv run python -m services.ingest.worker

api:
	uv run uvicorn services.api.main:app --reload --port 8000

frontend-dev:
	uv run python -m http.server 8080 --directory frontend

test-js:
	node --test frontend/test

sim:
	@mkdir -p data/sim
	@test -f $(SIM_CSV) || uv run python -m sim generate --scenario $(SIM_SCENARIO) --days 21 --seed $(SIM_SEED)
	uv run python -m sim.replay $(SIM_CSV) --speed 43200

backup:
	@test -f data/meteo.db || { echo "Aucune base à sauvegarder : lancez make db d'abord."; exit 1; }
	@mkdir -p data/backups
	uv run python -m services.common.db backup data/backups/meteo-$$(date +%Y%m%d-%H%M%S).db

clean:
	rm -rf data/meteo.db data/meteo.db-wal data/meteo.db-shm data/sim data/backups .pytest_cache .ruff_cache

test:
	uv run pytest

lint:
	uv run ruff check . && uv run ruff format --check .
