# Host unit tests (clang/gcc on the development machine, no hardware).
CC ?= cc
CFLAGS = -std=c11 -Wall -Wextra -Werror -O1 -I../src -fsanitize=address,undefined
TESTS = test_hid_keys test_hid_buttons test_hid_session test_ir_encode test_toggle_log test_ir_timing test_remote test_config_buttons test_settings test_dispatch test_proto test_power test_pocket test_pocket_bad test_slot test_sha256 test_ota

all: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

test_hid_keys: test_hid_keys.c ../src/hid_keys.c ../src/hid_keys.h
	$(CC) $(CFLAGS) -o $@ test_hid_keys.c ../src/hid_keys.c
test_hid_buttons: test_hid_buttons.c ../src/hid_buttons.c ../src/hid_buttons.h
	$(CC) $(CFLAGS) -o $@ test_hid_buttons.c ../src/hid_buttons.c
test_hid_session: test_hid_session.c ../src/hid_session.c ../src/hid_session.h ../src/hid_buttons.h ../src/config.h
	$(CC) $(CFLAGS) -o $@ test_hid_session.c ../src/hid_session.c
test_ir_encode: test_ir_encode.c ../src/ir_encode.c ../src/ir_encode.h ../src/ir_frame.c ../src/ir_frame.h ../src/ir_protocols.c ../src/ir_protocols.h ../src/settings.h
	$(CC) $(CFLAGS) -o $@ test_ir_encode.c ../src/ir_encode.c ../src/ir_frame.c ../src/ir_protocols.c
test_toggle_log: test_toggle_log.c ../src/toggle_log.c ../src/toggle_log.h
	$(CC) $(CFLAGS) -o $@ test_toggle_log.c ../src/toggle_log.c
test_ir_timing: test_ir_timing.c ../src/ir_timing.c ../src/ir_timing.h
	$(CC) $(CFLAGS) -o $@ test_ir_timing.c ../src/ir_timing.c
test_remote: test_remote.c ../src/remote.c ../src/remote.h
	$(CC) $(CFLAGS) -o $@ test_remote.c ../src/remote.c
test_config_buttons: test_config_buttons.c ../src/config_buttons.c ../src/config_buttons.h ../src/remote.c ../src/dispatch.c ../src/settings.c
	$(CC) $(CFLAGS) -o $@ test_config_buttons.c ../src/config_buttons.c ../src/remote.c ../src/dispatch.c ../src/settings.c ../src/ir_protocols.c
test_settings: test_settings.c ../src/settings.c ../src/settings.h ../src/hid_keys.h
	$(CC) $(CFLAGS) -o $@ test_settings.c ../src/settings.c ../src/ir_protocols.c
test_dispatch: test_dispatch.c ../src/dispatch.c ../src/dispatch.h ../src/settings.c ../src/settings.h ../src/remote.h
	$(CC) $(CFLAGS) -o $@ test_dispatch.c ../src/dispatch.c ../src/settings.c ../src/ir_protocols.c
test_proto: test_proto.c ../src/proto.c ../src/proto.h ../src/settings.c ../src/settings.h ../src/config.h ../src/hid_keys.c ../src/hid_keys.h
	$(CC) $(CFLAGS) -o $@ test_proto.c ../src/proto.c ../src/settings.c ../src/ir_protocols.c ../src/hid_keys.c
test_power: test_power.c ../src/power.c ../src/power.h
	$(CC) $(CFLAGS) -o $@ test_power.c ../src/power.c
test_pocket: test_pocket.c ../src/pocket.c ../src/pocket.h ../src/settings.c ../src/settings.h
	$(CC) $(CFLAGS) -o $@ test_pocket.c ../src/pocket.c ../src/settings.c ../src/ir_protocols.c
test_pocket_bad: test_pocket.c ../src/pocket.c ../src/pocket.h ../src/settings.c ../src/settings.h
	$(CC) $(CFLAGS) -DPOCKET_BAD -DPOCKET_A_ADDRESS=0x1FF -o $@ test_pocket.c ../src/pocket.c ../src/settings.c ../src/ir_protocols.c

test_slot: test_slot.c ../src/slot.c ../src/slot.h ../src/settings.c ../src/settings.h
	$(CC) $(CFLAGS) -o $@ test_slot.c ../src/slot.c ../src/settings.c ../src/ir_protocols.c

test_sha256: test_sha256.c ../src/sha256.c ../src/sha256.h
	$(CC) $(CFLAGS) -o $@ test_sha256.c ../src/sha256.c

test_ota: test_ota.c ../src/ota.c ../src/ota.h ../src/sha256.c ../src/sha256.h ../src/slot.c ../src/slot.h ../src/settings.c
	$(CC) $(CFLAGS) -o $@ test_ota.c ../src/ota.c ../src/sha256.c ../src/slot.c ../src/settings.c ../src/ir_protocols.c

clean:
	rm -f $(TESTS)
.PHONY: all clean
