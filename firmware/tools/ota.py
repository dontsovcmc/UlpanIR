#!/usr/bin/env python3
"""Update the remote over Bluetooth from a computer, without the page and without GitHub.

    make -C firmware ota            # builds the release, waits for the remote, writes it
    python3 tools/ota.py build/release [--wait 600] [--force]

The remote must be in the config mode (both buttons 4 s): only there it has the `ota` characteristic. The tool
waits for it in the air, reads `status`, writes the image of the slot the remote does not run from (commands
begin / data / end, docs/ble_protocol.md, «ota»), and the remote checks SHA-256 and switches itself off. The next
start runs the new firmware. Needs bleak (`uv run --with bleak ...`, as in the Makefile).
"""
import argparse
import asyncio
import hashlib
import json
import pathlib
import struct
import sys
import time

from bleak import BleakClient, BleakScanner

UUID = lambda n: f"d5e8000{n}-b2f6-4b31-98c6-7923e11860fc"  # noqa: E731 — the same as web/protocol.js
SERVICE, STATUS, PING, OTA = UUID(1), UUID(3), UUID(4), UUID(6)
BEGIN, DATA, END = 0x01, 0x02, 0x03
CHUNK = 236          # 3 + 5 + 236 = 244 bytes fit ATT MTU 247 (the remote asks for 247 since 0.6.1)
MIN_BATTERY_MV = 2700
SLOTS = ("A", "B")


def log(msg):
    print(time.strftime("%H:%M:%S"), msg, flush=True)


def version_tuple(v):
    return tuple(int(x) for x in v.split("."))


def load_release(folder):
    folder = pathlib.Path(folder)
    latest = json.loads((folder / "latest.json").read_text())
    images = {}
    for name in SLOTS:
        e = latest["slots"][name]
        data = (folder / e["file"]).read_bytes()
        if len(data) != e["size"] or hashlib.sha256(data).hexdigest() != e["sha256"]:
            sys.exit(f"{e['file']}: size or SHA-256 differs from latest.json — rebuild: make -C firmware release")
        images[name] = (data, e["sha256"])
    return latest["version"], images


async def find_remote(wait_s):
    log(f"жду пульт в режиме настройки (обе кнопки 4 с), до {wait_s} с…")
    dev = await BleakScanner.find_device_by_filter(
        lambda d, adv: SERVICE in [u.lower() for u in adv.service_uuids], timeout=wait_s)
    if not dev:
        sys.exit("пульт в режиме настройки не появился")
    log(f"нашёл {dev.name or dev.address}")
    return dev


async def write(client, data):
    await asyncio.wait_for(client.write_gatt_char(OTA, data, response=True), 10)


async def update(args):
    version, images = load_release(args.release)
    dev = await find_remote(args.wait)
    async with BleakClient(dev, timeout=20) as client:
        st = await client.read_gatt_char(STATUS)
        if len(st) < 7:
            sys.exit(f"status {len(st)} байт: прошивка до 0.5.0 без обновления по Bluetooth — шить кабелем")
        _, ma, mi, pa, mv, active = struct.unpack_from("<BBBBHB", st)
        current = f"{ma}.{mi}.{pa}"
        log(f"пульт: прошивка {current}, слот {SLOTS[active]}, батарея {mv / 1000:.2f} В, MTU {client.mtu_size}")
        if version_tuple(version) <= version_tuple(current) and not args.force:
            log(f"на пульте уже {current}, образ {version} — не новее; --force, чтобы залить всё равно")
            await client.write_gatt_char(PING, b"\x01", response=True)  # end the config mode
            return
        if mv < MIN_BATTERY_MV and not args.low_battery:
            sys.exit(f"батарея {mv / 1000:.2f} В ниже 2,7 В — замените батарейку (или --low-battery, если владелец разрешил)")
        if client.mtu_size < 3 + 5 + CHUNK:
            sys.exit(f"MTU {client.mtu_size}: кусок {CHUNK} байт не влезет; прошивка до 0.6.1 — шить кабелем")
        slot = 1 - active
        image, sha = images[SLOTS[slot]]
        log(f"пишу {version} в слот {SLOTS[slot]}: {len(image)} байт")
        await write(client, struct.pack("<BBI", BEGIN, slot, len(image)) + bytes.fromhex(sha))
        t0, shown = time.time(), -1
        for off in range(0, len(image), CHUNK):
            await write(client, struct.pack("<BI", DATA, off) + image[off:off + CHUNK])
            pct = (off + CHUNK) * 100 // len(image)
            if pct // 10 != shown:
                shown = pct // 10
                log(f"  {min(pct, 100)} %")
        await write(client, bytes([END]))
        log(f"готово за {time.time() - t0:.0f} с: пульт сверил SHA-256 и выключается; следующий запуск — {version}")


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("release", help="папка релиза: latest.json и образы слотов (make -C firmware release)")
    p.add_argument("--wait", type=int, default=600, help="сколько секунд ждать пульт в эфире")
    p.add_argument("--low-battery", action="store_true",
                   help="заливать и ниже 2,7 В (порог владельца; сбой посреди записи не портит пульт: пишется другой слот)")
    p.add_argument("--force", action="store_true", help="заливать, даже если версия на пульте не старше")
    asyncio.run(update(p.parse_args()))


if __name__ == "__main__":
    main()
