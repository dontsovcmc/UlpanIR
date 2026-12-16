# Измеритель дальности Bluetooth (ESP32-C6 Super Mini): сборка, прошивка, страница.
#
#   make build   -> собрать
#   make flash   -> собрать и прошить Super Mini по USB
#   make serve   -> страница: http://localhost:8001/ (Web Serial — только https или localhost)

PIO ?= $(shell command -v pio 2>/dev/null || echo $(HOME)/.platformio/penv/bin/pio)
ENV = esp32c6

build:
	$(PIO) run -e $(ENV)

flash:
	$(PIO) run -e $(ENV) -t upload

serve:
	python3 -m http.server 8001 --bind 127.0.0.1 --directory web

.PHONY: build flash serve
