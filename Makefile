#   Copyright (C) 2023 John Törnblom
#
# This file is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; see the file COPYING. If not see
# <http://www.gnu.org/licenses/>.

PS5_HOST ?= ps5
PS5_PORT ?= 9021

ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
else
    $(error PS5_PAYLOAD_SDK is undefined)
endif

ELF := byepervisor_reborn.elf
PROBE_ELF := probe_1120.elf

PAYLOAD_DIR := break_hv_payload
PAYLOAD_HDR := $(PAYLOAD_DIR)/break_hv.h
PAYLOAD_1001_DIR := break_hv_payload_1001
PAYLOAD_1001_HDR := $(PAYLOAD_1001_DIR)/break_hv_1001.h

CFLAGS := -Wall -Werror -Wno-unused-function -Wno-unused-const-variable -g -O0 -I./include -lSceSystemService

all: $(ELF) $(PROBE_ELF)

$(PAYLOAD_HDR): $(PAYLOAD_DIR)/break_hv.c $(PAYLOAD_DIR)/entry.S $(PAYLOAD_DIR)/link.ld
	sh $(PAYLOAD_DIR)/build.sh

$(PAYLOAD_1001_HDR): $(PAYLOAD_1001_DIR)/break_hv.c $(PAYLOAD_1001_DIR)/entry.S $(PAYLOAD_1001_DIR)/link.ld
	sh $(PAYLOAD_1001_DIR)/build.sh

$(ELF): $(PAYLOAD_HDR) $(PAYLOAD_1001_HDR) main.c fw_1001.c fw_1001_textmap.c hv_1060.c kdlsym.c khook.c resume_hook_1140.c resume_hook_1160.c paging.c util.c
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^)

$(PROBE_ELF): tools/probe_1120_data.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(ELF) $(PROBE_ELF)
	rm -f $(PAYLOAD_DIR)/break_hv.h $(PAYLOAD_DIR)/break_hv.bin $(PAYLOAD_DIR)/break_hv.elf $(PAYLOAD_DIR)/*.o
	rm -f $(PAYLOAD_1001_DIR)/break_hv_1001.h $(PAYLOAD_1001_DIR)/break_hv_1001.bin $(PAYLOAD_1001_DIR)/break_hv_1001.elf $(PAYLOAD_1001_DIR)/*.o

test: $(ELF)
	$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $^

debug: $(ELF)
	gdb-multiarch \
	-ex "set architecture i386:x86-64" \
	-ex "target extended-remote $(PS5_HOST):2159" \
	-ex "file $(ELF)" \
	-ex "remote put $(ELF) /data/$(ELF)" \
	-ex "set remote exec-file /data/$(ELF)" \
	-ex "start"

audit-11.60: $(ELF)
	python3 scripts/audit_11_60.py --objdump "$${OBJDUMP:-llvm-objdump}"
