# Target build for WCH CH592F with xPack riscv-none-elf-gcc (no MounRiver Studio).
#   make                      -> build/ulpanir/remote.{bin,hex}: full flash image from 0x0 = bootloader + slot A,
#                                0xFF up to 0x39000 (erases the first block of slot B)
#                                (also boot.bin, remote-A.bin, remote-B.bin; layout in src/slot.h)
#   make BOARD=weact APP=blink
#   make APP=pocket           -> build/ulpanir/pocket.bin: pocket firmware (built-in codes, no Bluetooth); arguments
#                                CODE_A_PROTO/ADDR/CMD, CODE_B_PROTO/ADDR/CMD, STUCK_MS (README «Прошивка „в кармане“»)
#   make LOG=0                -> without the UART log (src/log.h)
#   make SLEEP=0              -> Bluetooth session without sleep (debugger attaches; the current is milliamps)
#   make HID_IDLE_MS=120000   -> Bluetooth session ends after 2 min without presses instead of 60 (power check)
#   make test                 -> host unit tests (no hardware)
#   make release              -> build/release/: slot images, full image, .sha256, latest.json (tools/release.py)
#   make web-fw               -> release files copied to ../web/fw/ to try the update page locally
#   make flash-isp            -> USB bootloader (wchisp), board held in BOOT
#   make flash-link           -> WCH-LinkE over SWD (wlink)
#   make stand-fw             -> build the stand firmware with PlatformIO and flash the ESP32-C6 Super Mini over USB
#   make stand-flash          -> test stand on ESP32-C6 (../stand), RVSWD through header J1
#   make stand                -> stand: flash, erase settings, run the board checks (GOOD / REJECT)
#   make stand LONG=1         -> the same, plus check 6: wait for config mode to time out by itself (60 s)
TOOLCHAIN ?= $(HOME)/tools/xpack-riscv-none-elf-gcc-15.2.0-1/bin/riscv-none-elf-
WCHISP    ?= $(HOME)/tools/bin/wchisp-macos-arm64/wchisp
WLINK     ?= $(HOME)/tools/bin/wlink-macos-arm64/wlink
BOARD     ?= ulpanir
APP       ?= remote
LOG       ?= 1
SLEEP     ?= 1

CC      = $(TOOLCHAIN)gcc
OBJCOPY = $(TOOLCHAIN)objcopy
SIZE    = $(TOOLCHAIN)size

SDK = vendor/ch592
BUILD = build/$(BOARD)$(if $(filter 0,$(LOG)),-nolog)$(if $(filter 0,$(SLEEP)),-nosleep)$(if $(HID_IDLE_MS),-idle$(HID_IDLE_MS))
LOG_DEF = $(if $(filter 1,$(LOG)),-DDEBUG=Debug_UART1)   # printf -> UART1 TX (PA9), src/log.h
BOARD_DEF = $(if $(filter ulpanir,$(BOARD)),BOARD_ULPANIR,$(if $(filter weact,$(BOARD)),BOARD_WEACT,$(error BOARD must be ulpanir or weact)))

BLE = $(SDK)/BLE
BLE_INC = -I$(BLE)/LIB -I$(BLE)/HAL/include -I$(BLE)/Profile/include
# Bond of the Bluetooth mode in DataFlash: SDK default place, offset 0x7000 = the last 4 KB block (design.md
# decision 6), 256-byte block as in the SDK HID examples (on a CH592A the SDK erases the whole 4 KB block around it).
# Internal 32 kHz RC (no 32 kHz crystal on our PCB), calibrated by the HAL; sleep between radio events, switched on
# only in the Bluetooth session (src/hal_sleep.c); ATT MTU up to 247 for the OTA chunks (SDK BLE/BackupUpgrade_OTA).
BLE_DEFS = -DBLE_SNV=1 -DCLK_OSC32K=1 -DBLE_BUFF_MAX_LEN=251 -DHAL_SLEEP=$(SLEEP) $(if $(HID_IDLE_MS),-DHID_IDLE_MS=$(HID_IDLE_MS))

ARCH    = -march=rv32imac_zicsr_zifencei -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore
CFLAGS  = $(ARCH) -Os -std=gnu11 -Wall -Wextra -Wno-unused-parameter -ffunction-sections -fdata-sections -fno-common \
          -D$(BOARD_DEF) $(LOG_DEF) -DINT_SOFT $(BLE_DEFS) -Isrc -I$(SDK)/StdPeriphDriver/inc -I$(SDK)/RVMSIS $(BLE_INC)
SDKFLAGS = $(ARCH) -Os -std=gnu11 -w -ffunction-sections -fdata-sections -fno-common -DINT_SOFT $(LOG_DEF) $(BLE_DEFS) \
          -I$(SDK)/StdPeriphDriver/inc -I$(SDK)/RVMSIS $(BLE_INC)
LDFLAGS = $(ARCH) -nostartfiles -Wl,--gc-sections --specs=nano.specs --specs=nosys.specs -L$(SDK)/StdPeriphDriver \
          -Lld -Wl,--print-memory-usage

ifeq ($(APP),remote)
APP_SRC = src/main.c src/ir_frame.c src/ir_protocols.c src/ir_encode.c src/toggle_log.c src/toggle_store.c src/remote.c src/config_buttons.c src/ir_out.c src/ir_timing.c src/ir_tx.c src/settings.c src/settings_store.c src/dispatch.c src/proto.c src/ble_config.c src/log.c src/battery.c src/power.c \
          src/slot.c src/slot_store.c src/ota.c src/sha256.c \
          src/hid_keys.c src/hid_buttons.c src/hid_session.c src/hid_service.c src/ble_hid.c src/hal_sleep.c
else ifeq ($(APP),pocket)
# Pocket firmware: built-in codes, no Bluetooth (src/main_pocket.c, README «Прошивка „в кармане“»).
APP_SRC = src/main_pocket.c src/pocket.c src/ir_frame.c src/ir_protocols.c src/ir_encode.c src/toggle_log.c \
          src/toggle_store.c src/remote.c src/ir_out.c src/ir_timing.c src/ir_tx.c src/settings.c src/dispatch.c \
          src/log.c src/battery.c src/proto.c src/hid_keys.c src/power.c src/slot.c src/slot_store.c
else ifeq ($(APP),blink)
APP_SRC = src/blink.c
else
$(error APP must be remote, pocket or blink)
endif
SDK_SRC = $(SDK)/StdPeriphDriver/CH59x_clk.c $(SDK)/StdPeriphDriver/CH59x_gpio.c $(SDK)/StdPeriphDriver/CH59x_sys.c \
          $(SDK)/StdPeriphDriver/CH59x_timer0.c $(SDK)/StdPeriphDriver/CH59x_timer1.c $(SDK)/StdPeriphDriver/CH59x_pwr.c \
          $(SDK)/RVMSIS/core_riscv.c
ifeq ($(APP),remote)
SDK_SRC += $(SDK)/StdPeriphDriver/CH59x_adc.c $(SDK)/StdPeriphDriver/CH59x_flash.c $(SDK)/StdPeriphDriver/CH59x_uart1.c \
           $(BLE)/HAL/MCU.c $(BLE)/HAL/RTC.c $(BLE)/HAL/LED.c $(BLE)/HAL/KEY.c \
           $(BLE)/Profile/hiddev.c $(BLE)/Profile/battservice.c $(BLE)/Profile/devinfoservice.c \
           $(BLE)/Profile/scanparamservice.c
# HAL/SLEEP.c is replaced by src/hal_sleep.c (sleep only in the Bluetooth session)
endif
ifeq ($(APP),pocket)
SDK_SRC += $(SDK)/StdPeriphDriver/CH59x_adc.c $(SDK)/StdPeriphDriver/CH59x_flash.c $(SDK)/StdPeriphDriver/CH59x_uart1.c
# Built-in codes and the hold time (src/pocket.h). A protocol is named as in ir_protocols.h without IRP_: NEC, NECEXT,
# SAMSUNG32, RC5, RC6, SIRC, KASEIKYO... The stamp file changes with the arguments, so the objects are rebuilt.
CODE_A_PROTO ?= NEC
CODE_A_ADDR  ?= 0x32
CODE_A_CMD   ?= 0x81
CODE_B_PROTO ?= NEC
CODE_B_ADDR  ?= 0x32
CODE_B_CMD   ?= 0x8A
STUCK_MS     ?= 3000
POCKET_DEFS = -DPOCKET_A_PROTOCOL=IRP_$(CODE_A_PROTO) -DPOCKET_A_ADDRESS=$(CODE_A_ADDR) -DPOCKET_A_COMMAND=$(CODE_A_CMD) \
              -DPOCKET_B_PROTOCOL=IRP_$(CODE_B_PROTO) -DPOCKET_B_ADDRESS=$(CODE_B_ADDR) -DPOCKET_B_COMMAND=$(CODE_B_CMD) \
              -DPOCKET_STUCK_MS=$(STUCK_MS)
CFLAGS += $(POCKET_DEFS)
POCKET_STAMP = $(BUILD)/pocket/flags
$(shell mkdir -p $(BUILD)/pocket; echo '$(POCKET_DEFS)' | cmp -s - $(POCKET_STAMP) || echo '$(POCKET_DEFS)' > $(POCKET_STAMP))
endif

APP_OBJ = $(patsubst src/%.c,$(BUILD)/$(APP)/%.o,$(APP_SRC))
SDK_OBJ = $(patsubst $(SDK)/%.c,$(BUILD)/sdk/%.o,$(SDK_SRC)) $(BUILD)/sdk/startup.o
ifeq ($(APP),remote)
SDK_OBJ += $(BUILD)/sdk/ble_task_scheduler.o
# The WCH file name is upper case (LIBCH59xBLE.a): -lCH59xBLE finds it only on case-insensitive disks (macOS), not on
# Linux (CI), so it goes in by path.
LIBS = $(BLE)/LIB/LIBCH59xBLE.a -lISP592
else
LIBS = -lISP592
endif
OUT = $(BUILD)/$(APP)

ifneq ($(filter remote pocket,$(APP)),)
# Application linked twice: for slot A and for slot B (code is not position independent, design.md decision 2).
# remote.bin is what the cable writes from address 0: bootloader padded to 16 KB + slot A.
# Own startup (boot/start.S): main in machine mode, so the application's startup may write its CSRs.
BOOT_OBJ = $(BUILD)/boot/start.o $(BUILD)/boot/boot.o $(BUILD)/$(APP)/slot.o $(BUILD)/$(APP)/settings.o \
           $(BUILD)/sdk/StdPeriphDriver/CH59x_sys.o

all: $(OUT).bin $(OUT).hex $(OUT)-B.bin
	@$(SIZE) $(BUILD)/boot.elf $(OUT)-A.elf $(OUT)-B.elf

$(BUILD)/boot/%.o: boot/%.c src/slot.h Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/boot/start.o: boot/start.S Makefile
	@mkdir -p $(dir $@)
	$(CC) $(ARCH) -x assembler-with-cpp -c $< -o $@
$(BUILD)/boot.elf: $(BOOT_OBJ) ld/boot.ld ld/sections.ld
	$(CC) $(LDFLAGS) -T boot.ld -Wl,-Map=$(BUILD)/boot.map $(BOOT_OBJ) -o $@ -lISP592
# Only the flash sections: an empty .data keeps its RAM address as load address and objcopy would pad up to it.
# So the bootloader must not have initialised data (checked here).
$(BUILD)/boot-pad.bin: $(BUILD)/boot.elf
	@$(SIZE) -A $< | awk '$$1 == ".data" && $$2 != 0 { print "boot: .data must be empty"; exit 1 }'
	$(OBJCOPY) -O binary -j .init -j .highcode -j .text -j .fini --gap-fill 0xff --pad-to 0x4000 $< $@
$(OUT)-%.elf: $(APP_OBJ) $(SDK_OBJ) ld/slot%.ld ld/sections.ld
	$(CC) $(LDFLAGS) -T slot$*.ld -Wl,-Map=$(OUT)-$*.map $(APP_OBJ) $(SDK_OBJ) -o $@ $(LIBS)
$(OUT)-%.bin: $(OUT)-%.elf
	$(OBJCOPY) -O binary $< $@
# Padded with 0xFF over the first 4 KB block of slot B (to 0x39000): flashing by cable erases B's first word, so the
# bootloader cannot start an older image left in B by an update over the air (the slot record may say B) -> A runs
# and confirms itself.
$(OUT).bin: $(BUILD)/boot-pad.bin $(OUT)-A.bin
	cat $^ > $@.tmp
	$(OBJCOPY) -I binary -O binary --gap-fill 0xff --pad-to 0x39000 $@.tmp $@
	rm -f $@.tmp
$(OUT).hex: $(OUT).bin
	$(OBJCOPY) -I binary -O ihex $< $@
else
all: $(OUT).hex $(OUT).bin
	@$(SIZE) $(OUT).elf
$(OUT).elf: $(APP_OBJ) $(SDK_OBJ)
	$(CC) $(LDFLAGS) -T $(CURDIR)/$(SDK)/Ld/Link.ld -Wl,-Map=$(OUT).map $^ -o $@ $(LIBS)
$(OUT).hex: $(OUT).elf
	$(OBJCOPY) -O ihex $< $@
$(OUT).bin: $(OUT).elf
	$(OBJCOPY) -O binary $< $@
endif

$(BUILD)/$(APP)/%.o: src/%.c $(wildcard src/*.h) Makefile $(POCKET_STAMP)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/sdk/%.o: $(SDK)/%.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(SDKFLAGS) -c $< -o $@
$(BUILD)/sdk/startup.o: $(SDK)/Startup/startup_CH592.S
	@mkdir -p $(dir $@)
	$(CC) $(ARCH) -x assembler-with-cpp -c $< -o $@
$(BUILD)/sdk/ble_task_scheduler.o: $(BLE)/LIB/ble_task_scheduler.S
	@mkdir -p $(dir $@)
	$(CC) $(ARCH) -x assembler-with-cpp -c $< -o $@

test:
	$(MAKE) -C test

# Release files for the update page: always our board, built as `make` builds it (CI: .github/workflows/release.yml).
# VERSION (optional) must match src/config.h; NOTES (optional) is a file with the release notes.
RELEASE_DIR = build/release
release:
	$(MAKE) BOARD=ulpanir APP=remote LOG=1 all
	rm -rf $(RELEASE_DIR)
	python3 tools/release.py --build build/ulpanir --out $(RELEASE_DIR) $(if $(VERSION),--version $(VERSION)) \
	  $(if $(NOTES),--notes $(NOTES))
# Update the remote over Bluetooth from this computer, without the page and GitHub: waits for the remote in the config
# mode (both buttons 4 s) and writes the release (tools/ota.py). OTA_ARGS=--force — even if the remote is not older.
ota: release
	uv run -q --with bleak python3 tools/ota.py $(RELEASE_DIR) $(OTA_ARGS)

web-fw: release
	mkdir -p ../web/fw
	cp $(RELEASE_DIR)/* ../web/fw/

flash-isp: $(OUT).bin
	$(WCHISP) flash $(OUT).bin
# WCH-LinkE: chip type given explicitly and retried — running firmware sleeps, the chip answers only now and then.
# `wlink status` is no check here: it keeps answering "protocol error 0x55" while `flash` attaches (15.12.2026).
flash-link: $(OUT).bin
	$(WLINK) set-power enable3v3
	@for i in $$(seq 1 60); do \
	  if $(WLINK) --chip CH59X flash $(OUT).bin; then echo "flash-link: done (try $$i)"; exit 0; fi; sleep 0.5; \
	done; echo "flash-link: chip did not attach in 60 tries (wires J1.3/4/5/8, LinkE in RISC-V mode)"; exit 1

STAND = uv run ../stand/host/stand.py
stand-fw:
	$(MAKE) -C ../stand flash
stand-flash: $(OUT).bin
	$(STAND) flash $(OUT).bin
stand: $(OUT).bin
	$(STAND) run $(if $(LONG),--long) $(OUT).bin

clean:
	rm -rf build
	$(MAKE) -C test clean
.SECONDARY:
.PHONY: ota all test release web-fw flash-isp flash-link stand-fw stand-flash stand clean
