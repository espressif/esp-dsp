# Write Instructions

## Summary

This section groups write instructions by their primary function. All instructions store data to memory with various addressing modes and data transformations.

### Store from Special Registers (ESP.ST)
Stores data from special registers (QACC, XACC, UA_STATE) to memory with optional post-increment addressing.
- **Source Registers:** QACC_H/L (Quadratic Accumulator), XACC, UA_STATE
- **Variants:**
  - `.128`: 128-bit store
  - `.S` / `.U`: Sign-extend or zero-extend XACC before storing
  - `.IP`: Immediate post-increment (address += immediate value)
- **Examples:** `ESP.ST.QACC.H.H.128.IP`, `ESP.ST.U.XACC.IP`, `ESP.ST.UA.STATE.IP`

### Indexed Store (ESP.STXQ)
Stores data using indexed addressing with selectable segments from vector registers.
- **Features:** Uses 16-bit segment from qw register (selected by sel8) as offset, adds to address register; stores 32-bit segment from qw (selected by sel4)
- **Example:** `ESP.STXQ.32`

### Vector Stores (ESP.VST)
Stores data from 128-bit vector registers to memory with various sizes and addressing modes.
- **Sizes:**
  - `.128`: Full 128-bit store
  - `.H.64` / `.L.64`: Store from upper/lower 64 bits of register
- **Addressing:** `.IP` (immediate post-increment) or `.XP` (register post-increment)
- **Examples:** `ESP.VST.128.IP`, `ESP.VST.H.64.XP`

## ESP.ST.QACC.H.H.128.IP

**Syntax:** `ESP.ST.QACC.H.H.128.IP rs1,imm`

**Description:**

This instruction stores the upper 128 bits in the special register `QACC_H` to memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.ST.QACC.H.L.128.IP

**Syntax:** `ESP.ST.QACC.H.L.128.IP rs1,imm`

**Description:**

This instruction stores the lower 128 bits in the special register `QACC_H` to memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.ST.QACC.L.H.128.IP

**Syntax:** `ESP.ST.QACC.L.H.128.IP rs1,imm`

**Description:**

This instruction stores the upper 128 bits in the special register `QACC_L` to memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.ST.QACC.L.L.128.IP

**Syntax:** `ESP.ST.QACC.L.L.128.IP rs1,imm`

**Description:**

This instruction stores the lower 128 bits in the special register `QACC_L` to memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.ST.S.XACC.IP

**Syntax:** `ESP.ST.S.XACC.IP rs1,imm`

**Description:**

This instruction sign-extends the special register `XACC` to 64 bits and stores the result in memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 3.\\

imm starts at -1024, ends at 1016, and steps by 8.

## ESP.ST.U.XACC.IP

**Syntax:** `ESP.ST.U.XACC.IP rs1,imm`

**Description:**

This instruction zero-extends the special register `XACC` to 64 bits and stores the result in memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 3.\\

imm starts at -1024, ends at 1016, and steps by 8.

## ESP.ST.UA.STATE.IP

**Syntax:** `ESP.ST.UA.STATE.IP rs1,imm`

**Description:**

This instruction stores the 128-bit data in the special register `UA_STATE` to memory. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.STXQ.32

**Syntax:** `ESP.STXQ.32 qu,qw,rs1,sel4,sel8`

**Description:**

This instruction selects one of the four 32-bit data segments in the register `qw` according to the immediate number `sel4`. Then, it selects an addend from the eight 16-bit data segments in the register `qw` according to the immediate number `sel8`, adds the addend left-shifted by 2 bits to the value of the address register `rs1`, and uses the result as the write address.\\

## ESP.VST.128.IP

**Syntax:** `ESP.VST.128.IP qu,rs1,imm`

**Description:**

This instruction stores the 128 bits in the register `qu` to memory, with the pointer incremented by an immediate.\\

imm starts at -2048, ends at 2032, and steps in increments of 16.

## ESP.VST.128.XP

**Syntax:** `ESP.VST.128.XP qu,rs1,rs2`

**Description:**

This instruction stores the 128 bits in the register `qu` to memory, with the pointer incremented by the value in the register `rs2`.\\

## ESP.VST.H.64.IP

**Syntax:** `ESP.VST.H.64.IP qu,rs1,imm`

**Description:**

This instruction stores the 64 bits in the upper 64 bits of the register `qu` to memory, with the pointer incremented by an immediate.\\

imm starts at -1024, ends at 1016, and steps by 8.

## ESP.VST.H.64.XP

**Syntax:** `ESP.VST.H.64.XP qu,rs1,rs2`

**Description:**

This instruction stores the 64 bits in the upper 64 bits of the register `qu` to memory, with the pointer incremented by the value in the register `rs2`.\\

## ESP.VST.L.64.IP

**Syntax:** `ESP.VST.L.64.IP qu,rs1,imm`

**Description:**

This instruction stores the 64 bits in the lower 64 bits of the register `qu` to memory, with the pointer incremented by an immediate.\\

imm starts at -1024, ends at 1016, and steps by 8.

## ESP.VST.L.64.XP

**Syntax:** `ESP.VST.L.64.XP qu,rs1,rs2`

**Description:**

This instruction stores the 64 bits in the lower 64 bits of the register `qu` to memory, with the pointer incremented by the value in the register `rs2`.\\
