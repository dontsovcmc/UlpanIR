/* Code flash layout (openspec/changes/archive/2026-12-16-add-web-fw-update/design.md): boot 0x00000, slot A 0x04000, slot B 0x38000.
 * This script: application in slot A. Addresses must match src/slot.h. */
MEMORY
{
	FLASH (rx) : ORIGIN = 0x04000, LENGTH = 208K
	RAM (xrw) : ORIGIN = 0x20000000, LENGTH = 26K
}
INCLUDE sections.ld
