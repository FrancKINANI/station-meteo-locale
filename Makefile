.PHONY: help setup up down passwd db ingest api frontend-dev sim test test-js lint backup clean sensors-build sensors-upload sensors-monitor sensors-run firmware-build firmware-build-sim

SIM_SCENARIO ?= rain_front
SIM_SEED ?= 42
SIM_CSV := data/sim/$(SIM_SCENARIO)_$(SIM_SEED).csv
SENSOR_PROJECT := firmware/test-capteurs
FIRMWARE_PROJECT := firmware
SERIAL_BAUD ?= 115200
PIO ?= uv tool run --from platformio pio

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
	@echo "sensors-build    compile le test capteurs (PlatformIO)"
	@echo "sensors-upload   compile + téléverse sur l'ESP32 (PORT=/dev/ttyUSB0)"
	@echo "sensors-monitor  moniteur série 115200 + nouveau log par exécution"
	@echo "sensors-run      téléverse puis ouvre le moniteur"
	@echo "firmware-build   compile le firmware intégré (mode réel)"
	@echo "firmware-build-sim compile le firmware intégré (SIM_MODE=1, src=sim)"

setup:
	uv sync --extra dev
	test -f .env || cp .env.example .env

up:
	@test -f deploy/mosquitto/passwd || { echo "Identifiants manquants : lancez make passwd d'abord."; exit 1; }
	docker compose up -d mosquitto

down:
	docker compose down

passwd:
	@set -eu; mkdir -p deploy/mosquitto; \
	trap 'stty echo 2>/dev/null || true' EXIT; \
	for spec in "station:$${STATION_PW:-}" "platform:$${PLATFORM_PW:-}"; do \
		u=$${spec%%:*}; pw=$${spec#*:}; \
		if [ -z "$$pw" ]; then \
			if [ ! -t 0 ]; then \
				echo "Définissez STATION_PW et PLATFORM_PW ou lancez make passwd dans un terminal." >&2; exit 1; \
			fi; \
			printf "Mot de passe %s : " "$$u"; \
			stty -echo; IFS= read -r pw; stty echo; printf "\n"; \
		fi; \
		test -n "$$pw" || { echo "Mot de passe vide refusé pour $$u." >&2; exit 1; }; \
		flags="-b"; [ "$$u" = station ] && flags="-c -b"; \
		docker run --rm -v "$$PWD/deploy/mosquitto:/mosquitto/config" eclipse-mosquitto:2 \
			mosquitto_passwd $$flags /mosquitto/config/passwd "$$u" "$$pw"; \
	done; \
	docker run --rm -v "$$PWD/deploy/mosquitto:/mosquitto/config" eclipse-mosquitto:2 \
		sh -c 'chown 1883:1883 /mosquitto/config/passwd && chmod 600 /mosquitto/config/passwd'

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

sensors-build:
	$(PIO) run --project-dir $(SENSOR_PROJECT)

sensors-upload:
	$(PIO) run --project-dir $(SENSOR_PROJECT) --target upload $(if $(PORT),--upload-port $(PORT))

sensors-monitor:
	@mkdir -p data/logs; \
	log="data/logs/esp32-$$(date +%Y%m%d-%H%M%S).log"; \
	echo "Log série : $$log"; \
	script -q -e -f -c '$(PIO) device monitor --project-dir $(SENSOR_PROJECT) --baud $(SERIAL_BAUD) $(if $(PORT),--port $(PORT))' "$$log"

sensors-run:
	@$(MAKE) --no-print-directory sensors-upload
	@$(MAKE) --no-print-directory sensors-monitor

firmware-build:
	$(PIO) run --project-dir $(FIRMWARE_PROJECT)

firmware-build-sim:
	$(PIO) run --project-dir $(FIRMWARE_PROJECT) --environment wokwi
