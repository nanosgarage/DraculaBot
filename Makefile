# DraculaBot — Docker helper targets
#
# Config comes from the .env file (see .env.example). Copy it first:
#   cp .env.example .env  &&  edit .env

COMPOSE ?= docker compose

.DEFAULT_GOAL := help

.PHONY: help
help: ## Show this help
	@grep -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) \
		| awk 'BEGIN {FS = ":.*?## "}; {printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2}'

.PHONY: build
build: ## Build the bot image
	$(COMPOSE) build

.PHONY: up
up: ## Start the bot in the background
	$(COMPOSE) up -d

.PHONY: run
run: ## Build and start the bot
	$(COMPOSE) up -d --build

.PHONY: down
down: ## Stop and remove the container
	$(COMPOSE) down

.PHONY: logs
logs: ## Follow the bot logs
	$(COMPOSE) logs -f bot

.PHONY: restart
restart: ## Restart the bot
	$(COMPOSE) restart bot

.PHONY: ps
ps: ## Show container status
	$(COMPOSE) ps
