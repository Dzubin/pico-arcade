/* pf_save.c: saved data in the Pico's flash, for every board built on the
 * Pico SDK (PicoSystem and PicoCalc). Author: Thomas Dzubin.
 *
 * Flash is read like memory but must be erased a 4096 byte sector at a time
 * and written 256 bytes at a time. While it is being erased or written the
 * chip cannot also be read, so no program code may run from it: the SDK's
 * flash_safe_execute() stops the other core and switches interrupts off
 * first, and its erase and write routines run from RAM.
 */
#include <stdint.h>
#include <string.h>

#include "pico/flash.h"
#include "hardware/flash.h"

#include "platform.h"
#include "store_consts.h"
#include "pf_save_consts.h"

/* The end of the program in flash, set by the linker */
extern char __flash_binary_end;

/* The work for flash_safe_execute(): which slot and what to write */
typedef struct {
    uint32_t offset;            /* from the start of the flash chip */
    const unsigned char *data;
    size_t len;
} SaveJob;

/* Where a slot is, counted from the start of the flash chip */
static uint32_t slot_offset(int slot)
{
    return (uint32_t)PF_SAVE_OFFSET + (uint32_t)slot * STORE_SLOT_SIZE;
}

/* Runs with the other core stopped and interrupts off */
static void save_job(void *param)
{
    const SaveJob *job = (const SaveJob *)param;

    flash_range_erase(job->offset, STORE_SLOT_SIZE);
    flash_range_program(job->offset, job->data, job->len);
}

/* The flash chip appears in memory starting at XIP_BASE, so a slot can be
 * copied like any array */
void pf_save_read(int slot, void *buf, int len)
{
    memcpy(buf, (const void *)(XIP_BASE + slot_offset(slot)), (size_t)len);
}

int pf_save_write(int slot, const void *buf, int len)
{
    SaveJob job;

    /* Refuse anything that is not whole pages, or that would reach over the
     * program itself */
    if (len <= 0 || len > STORE_SLOT_SIZE || (len % STORE_PAGE) != 0 ||
        slot < 0 || slot >= STORE_SLOTS) {
        return 0;
    }
    if ((uintptr_t)&__flash_binary_end - XIP_BASE > PF_SAVE_OFFSET) {
        return 0;
    }
    job.offset = slot_offset(slot);
    job.data = (const unsigned char *)buf;
    job.len = (size_t)len;
    return flash_safe_execute(save_job, &job, PF_SAVE_LOCK_MS) == PICO_OK;
}
