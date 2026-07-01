# DraculaBot — Docker helper targets
#
# Config comes from the .env file (see .env.example). Copy it first:
#   cp .env.example .env  &&  edit .env

COMPOSE       ?= docker compose
OLLAMA_MODEL  ?= $(shell . ./.env 2>/dev/null; echo $${OLLAMA_MODEL:-qwen3:8b})

.DEFAULT_GOAL := help

.PHONY: help
help: ## Show this help
	@grep -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) \
		| awk 'BEGIN {FS = ":.*?## "}; {printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2}'

.PHONY: build
build: ## Build the bot image
	$(COMPOSE) build

.PHONY: up
up: ## Start ollama + bot in the background
	$(COMPOSE) up -d

.PHONY: run
run: up pull-model ## Start the stack and ensure the model is pulled

.PHONY: pull-model
pull-model: ## Pull the Ollama model into the running ollama service
	$(COMPOSE) exec ollama ollama pull $(OLLAMA_MODEL)

.PHONY: down
down: ## Stop and remove the containers
	$(COMPOSE) down

.PHONY: logs
logs: ## Follow the bot logs
	$(COMPOSE) logs -f bot

.PHONY: restart
restart: ## Restart the bot service
	$(COMPOSE) restart bot

.PHONY: ps
ps: ## Show container status
	$(COMPOSE) ps

.PHONY: clean
clean: ## Stop everything and remove the ollama data volume
	$(COMPOSE) down -v
