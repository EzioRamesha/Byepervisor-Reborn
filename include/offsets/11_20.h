#ifndef OFFSETS_11_20_H
#define OFFSETS_11_20_H

/*
 * Partial FW 11.20 (0x11200005) offset table.
 *
 * Verified on live 11.20 hardware via tools/probe_1120_data.c (T_OFFSET = 0xD30000):
 *   - SYS_GETUID, PMAP_STORE, DATA_CAVE, IDT_ARRAY, COMMON_TSS
 * From EchoStretch/kstuff-lite prosper0gdb/offsets/11_20.h:
 *   - IRETQ (doreti_iret: 0xD30000 - 0xa83993 = 0x2AC66D)
 *   - RET_TRAMP (nop_ret: 0xD30000 - 0xa8649a = 0x2A9B66)
 *
 * Remaining 0 entries (.text gadgets, HV_MP_STARTUP_CALL, MP_STARTUP_INIT_VECTOR)
 * cannot be read via kernel_copyout due to XOM and require an 11.20 kernel .text dump.
 */
static const uint64_t g_sym_map_1120[] = {
  0x3B351B4,  // KERNEL_SYM_DMPML4I         (pmap_store + 0x29C)
  0x3B351B8,  // KERNEL_SYM_DMPDPI          (pmap_store + 0x2A0)
  0x3B33D6C,  // KERNEL_SYM_PML4PML4I       (pmap_store - 0x11AC)
  0x30BE00,   // KERNEL_SYM_SYS_GETUID      (verified via SYSENT[24] on live 11.20)
  0,          // KERNEL_SYM_PRINTF          (requires .text dump)
  0,          // KERNEL_SYM_ACPI_SLEEP_MACHDEP_HOOK
  0,          // KERNEL_SYM_HV_MP_STARTUP_CALL     (requires .text dump)
  0,          // KERNEL_SYM_MP_STARTUP_INIT_VECTOR (requires .text dump)
  0x3B34F18,  // KERNEL_SYM_PMAP_STORE      (verified on live 11.20)
  0x20D6000,  // KERNEL_SYM_DATA_CAVE       (verified 320 KB zeroed .data on live 11.20)
  0x3BA0300,  // KERNEL_SYM_IDT_ARRAY       (verified on live 11.20)
  0x3BA2FE0,  // KERNEL_SYM_COMMON_TSS      (verified on live 11.20)
  0x83028,    // HV_SYM_HEAP_BASE           (constant across FW)
  0x82A60,    // HV_SYM_PCPUS               (constant across FW)
};

static const uint64_t g_gadget_map_1120[] = {
  0,          // KERNEL_GADGET_PIVOT_ADD_RSP28_RET (requires .text dump)
  0x2AC66D,   // KERNEL_GADGET_IRETQ               (kstuff-lite doreti_iret)
  0,          // KERNEL_GADGET_POP_RAX             (requires .text dump)
  0,          // KERNEL_GADGET_POP_RCX             (requires .text dump)
  0,          // KERNEL_GADGET_POP_RDI             (requires .text dump)
  0,          // KERNEL_GADGET_POP_RSI             (requires .text dump)
  0,          // KERNEL_GADGET_POP_RDX             (requires .text dump)
  0,          // KERNEL_GADGET_POP_R8
  0,          // KERNEL_GADGET_POP_RSP             (requires .text dump)
  0,          // KERNEL_GADGET_STORE_RCX_R8
  0,          // KERNEL_GADGET_STORE_RDI8_RCX      (requires .text dump)
  0,          // KERNEL_GADGET_OR_RCX_EAX
  0,          // KERNEL_GADGET_SET_DR7             (requires .text dump)
  0,          // KERNEL_GADGET_ST_RCX_RDX
  0,          // KERNEL_GADGET_ST_RCX_RAX          (requires .text dump)
  0,          // KERNEL_GADGET_MOV_RAX_RSI
  0,          // KERNEL_GADGET_MOV_RAX_RDI         (requires .text dump)
  0,          // KERNEL_GADGET_REP_MOVSB           (requires .text dump)
  0,          // KERNEL_GADGET_CLD                 (requires .text dump)
  0x2A9B66,   // KERNEL_GADGET_RET_TRAMP           (kstuff-lite nop_ret)
  0,          // KERNEL_GADGET_DBREG_RESUME        (requires .text dump)
};

#endif // OFFSETS_11_20_H
