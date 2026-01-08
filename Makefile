# Configuration
USER = administrator
HOST = remote-builder.local
DIR  = ~/pio_stm32
ENV  = disco_f746ng

# Colors
GREEN  := $(shell tput -Txterm setaf 2)
YELLOW := $(shell tput -Txterm setaf 3)
BLUE   := $(shell tput -Txterm setaf 4)
CYAN   := $(shell tput -Txterm setaf 6)
RESET  := $(shell tput -Txterm sgr0)

# Commands

# Build, flash and monitor
all: flash monitor

# Sync code to server
push:
	@echo "${BLUE} [Sync] Pushing code to server...${RESET}"
	@rsync -az --delete --exclude '.pio' --exclude '.git' --exclude '.venv' --exclude '.vscode' ./ $(USER)@$(HOST):$(DIR)/

# Compile on remote server
build: push
	@echo "${YELLOW} [Build] Compiling version: $(GIT_VERSION)...${RESET}"
	@ssh $(USER)@$(HOST) "cd $(DIR) && .venv/bin/pio run -e $(ENV)"

# Pull binaries from server
pull: build
	@echo "${BLUE} [Sync] Pulling binaries...${RESET}"
	@mkdir -p .pio/build/$(ENV)
	@rsync -az $(USER)@$(HOST):$(DIR)/.pio/build/$(ENV)/*.bin .pio/build/$(ENV)/
	@rsync -az $(USER)@$(HOST):$(DIR)/.pio/build/$(ENV)/*.elf .pio/build/$(ENV)/

# Flash firmware locally
flash: pull
	@echo "${GREEN} [Flash] Burning firmware...${RESET}"
	@~/.platformio/packages/tool-openocd/bin/openocd -s ~/.platformio/packages/tool-openocd/scripts -f board/stm32f7discovery.cfg -c "program .pio/build/$(ENV)/firmware.elf verify reset exit"

# Open serial monitor
monitor:
	@echo "${CYAN} [Monitor] Starting Serial Monitor...${RESET}"
	@pio device monitor -b 921600

# Open remote menuconfig
menuconfig: push
	@echo "${YELLOW} [Config] Opening Menuconfig...${RESET}"
	@ssh -t $(USER)@$(HOST) "cd $(DIR) && .venv/bin/pio run -e $(ENV) -t menuconfig"

# Generate IntelliSense config
init:
	@echo "${YELLOW} [Init] Generating Clangd map...${RESET}"
	@pio run -t compiledb

# Clean build artifacts
clean:
	@echo "${YELLOW} [Clean] Wiping remote build files...${RESET}"
	@ssh $(USER)@$(HOST) "cd $(DIR) && .venv/bin/pio run -e $(ENV) -t clean"
	@echo "${YELLOW} [Clean] Removing local binaries...${RESET}"
	@rm -rf .pio/build/$(ENV)
	@echo "${GREEN} [Clean] All clear.${RESET}"

gitingest:
	uvx gitingest . -e "compile_commands.json" -e "sdkconfig*" -e ".vscode/*" -e ".pio/*" -e ".cache/*" -e ".venv/*" -e "uv.lock"
