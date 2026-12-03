/*
 * Read-only diagnostic probe for PS5 firmware 11.20 non-XOM kernel .data.
 * Reads known .data symbols from kstuff-lite (T_OFFSET = 0xD30000) and scans
 * .data for an aligned 64 KB zeroed region, writing results to stdout and
 * /data/probe_1120.txt. Does not modify kernel memory or execute .text gadgets.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <ps5/kernel.h>

#define FW_1120_MASK       0xFFFF0000U
#define FW_1120_VER        0x11200000U

#define OFF_SYSENT_1120    0xEE0B70ULL
#define SYSENT_STRIDE      0x30ULL
#define SYS_GETUID_NUM     24ULL

#define OFF_ALLPROC_1120   0x35A5D70ULL
#define OFF_PMAP_1120      0x3B34F18ULL
#define OFF_IDT_1120       0x3BA0300ULL
#define OFF_TSS_1120       0x3BA2FE0ULL

#define CAVE_SCAN_START    0x2000000ULL
#define CAVE_SCAN_END      0x3500000ULL
#define CAVE_SCAN_STEP     0x1000ULL
#define CAVE_TARGET_SIZE   0x10000ULL

static int is_all_zero(const uint8_t *buf, size_t len)
{
  for (size_t i = 0; i < len; i++) {
    if (buf[i] != 0)
      return 0;
  }
  return 1;
}

int main(void)
{
  uint32_t fw = kernel_get_fw_version();
  uint64_t ktext_base = KERNEL_ADDRESS_TEXT_BASE;
  uint64_t kdata_base = KERNEL_ADDRESS_DATA_BASE;

  FILE *out = fopen("/data/probe_1120.txt", "w");

  printf("[probe_1120] fw=0x%08x ktext=0x%016lx kdata=0x%016lx\n",
         fw, ktext_base, kdata_base);
  if (out) {
    fprintf(out, "fw=0x%08x\nktext=0x%016lx\nkdata=0x%016lx\n",
            fw, ktext_base, kdata_base);
  }

  if ((fw & FW_1120_MASK) != FW_1120_VER) {
    printf("[probe_1120] Not FW 11.20 (got 0x%08x), aborting safely.\n", fw);
    if (out) {
      fprintf(out, "error=wrong_fw\n");
      fclose(out);
    }
    return 1;
  }

  uint64_t sys_getuid_sy_call = 0;
  uint64_t sysent_24_addr = ktext_base + OFF_SYSENT_1120 + SYS_GETUID_NUM * SYSENT_STRIDE + 8;
  if (kernel_copyout(sysent_24_addr, &sys_getuid_sy_call, sizeof(sys_getuid_sy_call)) == 0) {
    printf("[probe_1120] SYSENT[24].sy_call = 0x%016lx (off=0x%lx)\n",
           sys_getuid_sy_call, sys_getuid_sy_call - ktext_base);
    if (out) {
      fprintf(out, "SYS_GETUID=0x%lx\n", sys_getuid_sy_call - ktext_base);
    }
  } else {
    printf("[probe_1120] Failed reading SYSENT[24]\n");
  }

  uint64_t pmap_cr3 = 0;
  if (kernel_copyout(ktext_base + OFF_PMAP_1120 + 0x28, &pmap_cr3, sizeof(pmap_cr3)) == 0) {
    printf("[probe_1120] PMAP_STORE.pm_cr3 = 0x%016lx\n", pmap_cr3);
    if (out) {
      fprintf(out, "PMAP_STORE_CR3=0x%016lx\n", pmap_cr3);
    }
  }

  uint64_t pmap_pml4 = 0;
  if (kernel_copyout(ktext_base + OFF_PMAP_1120 + 0x20, &pmap_pml4, sizeof(pmap_pml4)) == 0) {
    uint64_t dmap_base = pmap_pml4 - pmap_cr3;
    uint64_t dmpml4i = (dmap_base >> 39) & 0x1FF;
    uint64_t dmpdpi  = (dmap_base >> 30) & 0x1FF;
    printf("[probe_1120] PMAP_STORE.pm_pml4 = 0x%016lx dmap=0x%016lx (dmpml4i=0x%lx dmpdpi=0x%lx)\n",
           pmap_pml4, dmap_base, dmpml4i, dmpdpi);
    if (out) {
      fprintf(out, "PMAP_STORE_PML4=0x%016lx\nDMAP_BASE=0x%016lx\nDMPML4I=0x%lx\nDMPDPI=0x%lx\n",
              pmap_pml4, dmap_base, dmpml4i, dmpdpi);
    }
  }

  uint64_t idt0[2] = {0};
  if (kernel_copyout(ktext_base + OFF_IDT_1120, idt0, sizeof(idt0)) == 0) {
    printf("[probe_1120] IDT[0] = 0x%016lx 0x%016lx\n", idt0[0], idt0[1]);
    if (out) {
      fprintf(out, "IDT0_LO=0x%016lx\nIDT0_HI=0x%016lx\n", idt0[0], idt0[1]);
    }
  }

  uint64_t idt1[2] = {0};
  if (kernel_copyout(ktext_base + OFF_IDT_1120 + 16, idt1, sizeof(idt1)) == 0) {
    uint64_t db_handler = (idt1[0] & 0xFFFFULL) |
                          (((idt1[0] >> 48) & 0xFFFFULL) << 16) |
                          ((idt1[1] & 0xFFFFFFFFULL) << 32);
    uint32_t db_ist = (uint32_t)((idt1[0] >> 32) & 7);
    printf("[probe_1120] IDT[1] (#DB) = 0x%016lx 0x%016lx (handler_off=0x%lx ist=%u)\n",
           idt1[0], idt1[1], db_handler - ktext_base, db_ist);
    if (out) {
      fprintf(out, "IDT1_HANDLER_OFF=0x%lx\nIDT1_IST=%u\n", db_handler - ktext_base, db_ist);
    }
  }

  uint32_t dmpml4i_val = 0, dmpdpi_val = 0, pml4pml4i_val = 0;
  if (kernel_copyout(ktext_base + OFF_PMAP_1120 + 0x29C, &dmpml4i_val, 4) == 0 &&
      kernel_copyout(ktext_base + OFF_PMAP_1120 + 0x2A0, &dmpdpi_val, 4) == 0 &&
      kernel_copyout(ktext_base + OFF_PMAP_1120 - 0x11AC, &pml4pml4i_val, 4) == 0) {
    printf("[probe_1120] globals: dmpml4i=0x%x dmpdpi=0x%x pml4pml4i=0x%x\n",
           dmpml4i_val, dmpdpi_val, pml4pml4i_val);
    if (out) {
      fprintf(out, "GLOBAL_DMPML4I=0x%x\nGLOBAL_DMPDPI=0x%x\nGLOBAL_PML4PML4I=0x%x\n",
              dmpml4i_val, dmpdpi_val, pml4pml4i_val);
    }
  }

  uint64_t tss0_rsp0 = 0;
  if (kernel_copyout(ktext_base + OFF_TSS_1120 + 4, &tss0_rsp0, sizeof(tss0_rsp0)) == 0) {
    printf("[probe_1120] TSS[0].rsp0 = 0x%016lx\n", tss0_rsp0);
    if (out) {
      fprintf(out, "TSS0_RSP0=0x%016lx\n", tss0_rsp0);
    }
  }

  uint64_t allproc = 0;
  if (kernel_copyout(ktext_base + OFF_ALLPROC_1120, &allproc, sizeof(allproc)) == 0) {
    printf("[probe_1120] allproc = 0x%016lx\n", allproc);
    if (out) {
      fprintf(out, "ALLPROC=0x%016lx\n", allproc);
    }
  }

  /* Scan .data for an aligned 64 KB zeroed candidate cave */
  uint8_t page[CAVE_SCAN_STEP];
  uint64_t run_start = 0;
  uint64_t run_len = 0;
  int found_caves = 0;

  for (uint64_t off = CAVE_SCAN_START; off < CAVE_SCAN_END; off += CAVE_SCAN_STEP) {
    if (kernel_copyout(ktext_base + off, page, sizeof(page)) != 0) {
      run_len = 0;
      continue;
    }
    if (is_all_zero(page, sizeof(page))) {
      if (run_len == 0)
        run_start = off;
      run_len += CAVE_SCAN_STEP;
      if (run_len >= CAVE_TARGET_SIZE && found_caves < 5) {
        printf("[probe_1120] DATA_CAVE candidate #%d: off=0x%lx (size >= 0x%lx)\n",
               found_caves + 1, run_start, run_len);
        if (out) {
          fprintf(out, "DATA_CAVE_%d=0x%lx\n", found_caves + 1, run_start);
        }
        found_caves++;
        run_len = 0;
      }
    } else {
      run_len = 0;
    }
  }

  if (out)
    fclose(out);

  printf("[probe_1120] Done. Output written to /data/probe_1120.txt\n");
  return 0;
}
