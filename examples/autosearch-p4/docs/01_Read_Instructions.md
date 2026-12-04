# Read Instructions

## Summary

This section groups read instructions by their primary function. All instructions load data from memory with various addressing modes and data transformations.

### Load to Registers (ESP.LD)
Loads data from memory into general-purpose or special registers with optional post-increment addressing.
- **Target Registers:** General registers (qu), special registers (QACC_H/L, UA_STATE, XACC)
- **Variants:**
  - `.128`: 128-bit load
  - `.USAR`: Uses lower 4 bits of source register for SAR (Shift Amount Register)
  - `.IP`: Immediate post-increment (address += immediate value)
  - `.XP`: Register post-increment (address += register value)
- **Examples:** `ESP.LD.128.USAR.IP`, `ESP.LD.QACC.H.H.128.IP`, `ESP.LD.XACC.IP`

### Load with Quantization (ESP.LDQA)
Loads 128-bit data from memory and quantizes it by dividing into segments with sign or zero extension to different bit widths, storing results in QACC registers.
- **Data Types:**
  - `.S8/.S16`: Sign-extend 8-bit/16-bit segments to 32-bit/64-bit
  - `.U8/.U16`: Zero-extend 8-bit/16-bit segments to 32-bit/64-bit
- **Addressing:** `.IP` (immediate post-increment) or `.XP` (register post-increment)
- **Examples:** `ESP.LDQA.S16.128.IP`, `ESP.LDQA.U8.128.XP`

### Indexed Load (ESP.LDXQ)
Loads data using indexed addressing with selectable segments from vector registers.
- **Features:** Uses 16-bit segment from qw register (selected by sel8) as offset, adds to address register
- **Example:** `ESP.LDXQ.32`

### Vector Loads (ESP.VLD)
Loads data into 128-bit vector registers with various sizes and addressing modes.
- **Sizes:**
  - `.128`: Full 128-bit load
  - `.H.64` / `.L.64`: Load to upper/lower 64 bits of register
- **Addressing:** `.IP` (immediate post-increment) or `.XP` (register post-increment)
- **Examples:** `ESP.VLD.128.IP`, `ESP.VLD.H.64.XP`

### Vector Load with Broadcast (ESP.VLDBC)
Loads a single value from memory and broadcasts (replicates) it to fill the entire 128-bit vector register.
- **Data Sizes:** `.8`, `.16`, `.32` bits
- **Addressing:** `.IP` (immediate post-increment) or `.XP` (register post-increment)
- **Examples:** `ESP.VLDBC.16.IP`, `ESP.VLDBC.32.XP`

### Vector Load with Extension (ESP.VLDEXT)
Loads 128-bit data from memory and sign- or zero-extends each segment to larger bit widths within vector registers.
- **Extensions:**
  - `.S8` / `.U8`: 8-bit to 16-bit extension
  - `.S16` / `.U16`: 16-bit to 32-bit extension
- **Addressing:** `.IP` (immediate post-increment) or `.XP` (register post-increment)
- **Examples:** `ESP.VLDEXT.S16.IP`, `ESP.VLDEXT.U8.XP`

### Vector Load Half-Byte (ESP.VLDHBC)
Specialized 16-bit load instruction with automatic increment.
- **Features:** Loads 16-byte data with post-increment by 16
- **Example:** `ESP.VLDHBC.16.INCP`

## ESP.LD.128.USAR.IP

**Syntax:** `ESP.LD.128.USAR.IP qu,rs1,imm`

**Description:**

This instruction loads 16-byte data from memory to the register `qu`. Meanwhile, it saves the value of the lower 4 bits in the register `rs1` to the special register `SAR_BYTE`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LD.128.USAR.XP

**Syntax:** `ESP.LD.128.USAR.XP qu,rs1,rs2`

**Description:**

This instruction loads 16-byte data from memory into the register `qu`. Meanwhile, it saves the value of the lower 4 bits in `rs1` into the special register `SAR_BYTE`. After the access is completed, the value in the register `rs1` is incremented by the value in the register `rs2`.\\

## ESP.LD.QACC.H.H.128.IP

**Syntax:** `ESP.LD.QACC.H.H.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory into the special register `QACC_H[255:128]`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LD.QACC.H.L.128.IP

**Syntax:** `ESP.LD.QACC.H.L.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory into the special register `QACC_H[127:0]`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LD.QACC.L.H.128.IP

**Syntax:** `ESP.LD.QACC.L.H.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory into the special register `QACC_L[255:128]`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LD.QACC.L.L.128.IP

**Syntax:** `ESP.LD.QACC.L.L.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory into the special register `QACC_L[127:0]`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LD.UA.STATE.IP

**Syntax:** `ESP.LD.UA.STATE.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory into the special register `UA_STATE[127:0]`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LD.XACC.IP

**Syntax:** `ESP.LD.XACC.IP rs1,imm`

**Description:**

Loads 64-bit data from memory, and saves its lower 40 bits to the special register `XACC`. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment left-shifted by 3.\\

imm starts at -1024, ends at 1016, and the step is 8.

## ESP.LDQA.S16.128.IP

**Syntax:** `ESP.LDQA.S16.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory, divides it into 8 segments of 16 bits, sign-extends each segment to 64 bits, and then stores the results to the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, with a step of 16.

## ESP.LDQA.S16.128.XP

**Syntax:** `ESP.LDQA.S16.128.XP rs1,rs2`

**Description:**

This instruction loads 16-byte data from memory, divides it into 8 segments of 16 bits, sign-extends each segment to 64 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by the value in the register `rs2`.\\

## ESP.LDQA.S8.128.IP

**Syntax:** `ESP.LDQA.S8.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory, divides it into 16 segments of 8 bits, sign-extends each segment to 32 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by the 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, with a step of 16.

## ESP.LDQA.S8.128.XP

**Syntax:** `ESP.LDQA.S8.128.XP rs1,rs2`

**Description:**

This instruction loads 16-byte data from memory, divides it into 16 segments of 8 bits, sign-extends each segment to 32 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by the value in the register `rs2`.\\

## ESP.LDQA.U16.128.IP

**Syntax:** `ESP.LDQA.U16.128.IP rs1,imm`

**Description:**

This instruction loads 16-byte data from memory, divides it into 8 segments of 16 bits, zero-extends each segment to 64 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by an 8-bit sign-extended constant in the instruction code segment, left-shifted by 4.\\

imm starts at -2048, ends at 2032, with a step of 16.

## ESP.LDQA.U16.128.XP

**Syntax:** `ESP.LDQA.U16.128.XP rs1,rs2`

**Description:**

This instruction loads 16-byte data from memory, divides it into 8 segments of 16 bits, zero-extends each segment to 64 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by the value in the register `rs2`.\\

## ESP.LDQA.U8.128.IP

**Syntax:** `ESP.LDQA.U8.128.IP rs1,imm16`

**Description:**

This instruction loads 16-byte data from memory, divides it into 16 segments of 8 bits, zero-extends each segment to 32 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by the 8-bit sign-extended constant in the instruction code segment, which is left-shifted by 4.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.LDQA.U8.128.XP

**Syntax:** `ESP.LDQA.U8.128.XP rs1,rs2`

**Description:**

This instruction loads 16-byte data from memory, divides it into 16 segments of 8 bits, zero-extends each segment to 32 bits, and then stores the results in the 256-bit special registers `QACC_L` and `QACC_H` respectively. After the access is completed, the value in the register `rs1` is incremented by the value in the register `rs2`.\\

## ESP.LDXQ.32

**Syntax:** `ESP.LDXQ.32 qu,qw,rs1,sel4,sel8`

**Description:**

This instruction selects one of the 8 segments of 16-bit data in `qw` as the addend according to the immediate number `sel8`. It performs the addition of the addend left-shifted by 2 bits to the value of the address register `rs1`, uses the result as the access address, and stores the loaded data in a 32-bit data segment in the register `qu` according to the value of the immediate number `sel4`. \\

## ESP.VLD.128.IP

**Syntax:** `ESP.VLD.128.IP qu,rs1,imm`

**Description:**

This instruction loads 128-bit data from memory to the register `qu`, with the pointer incremented by an immediate.\\

imm starts at -2048, ends at 2032, and steps by 16.

## ESP.VLD.128.XP

**Syntax:** `ESP.VLD.128.XP qu,rs1,rs2`

**Description:**

This instruction loads 128-bit data from memory into the register `qu`, with the pointer incremented by the value of the register `rs2`.\\

## ESP.VLD.H.64.IP

**Syntax:** `ESP.VLD.H.64.IP qu,rs1,imm`

**Description:**

This instruction loads 64-bit data from memory to the upper 64-bit segment in the register `qu`, with the pointer incremented by an immediate.\\

imm starts at -1024, ends at 1016, and steps by 8.

## ESP.VLD.H.64.XP

**Syntax:** `ESP.VLD.H.64.XP qu,rs1,rs2`

**Description:**

This instruction loads 64-bit data from memory into the upper 64-bit segment of the register `qu`, with the pointer incremented by the value in the register `rs2`.\\

## ESP.VLD.L.64.IP

**Syntax:** `ESP.VLD.L.64.IP qu,rs1,imm`

**Description:**

This instruction loads 64-bit data from memory into the lower 64-bit segment of the register `qu`, with the pointer incremented by an immediate.\\

imm starts at -1024, ends at 1016, and steps by 8.

## ESP.VLD.L.64.XP

**Syntax:** `ESP.VLD.L.64.XP qu,rs1,rs2`

**Description:**

This instruction loads 64-bit data from memory into the lower 64-bit segment of the `qu` register, with the pointer incremented by the value in the `rs2` register.\\

## ESP.VLDBC.16.IP

**Syntax:** `ESP.VLDBC.16.IP qu,rs1,imm`

**Description:**

These instructions load 16-bit data from memory to the register `qu`, with the pointer updated post-loading by an immediate value.

imm starts at -256, ends at 254, and steps by 2.

**Operation:**

```c
qu[127:0] = {8{load16({rs1[31:0]})}}
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDBC.16.XP

**Syntax:** `ESP.VLDBC.16.XP qu,rs1,rs2`

**Description:**

These instructions load 16-bit data from memory to the register `qu`, with the pointer updated post-loading by the value in the register `rs2`.

**Operation:**

```c
qu[127:0] = {8{load16({rs1[31:0]})}}
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDBC.32.IP

**Syntax:** `ESP.VLDBC.32.IP qu,rs1,imm`

**Description:**

These instructions load 32-bit data from memory to the register `qu`, with the pointer post updated by an immediate value.

imm starts at -512, ends at 508, and steps by 4.

**Operation:**

```c
qu[127:0] = {4{load32({rs1[31:0]})}}
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDBC.32.XP

**Syntax:** `ESP.VLDBC.32.XP qu,rs1,rs2`

**Description:**

These instructions load 32 bits of data from memory to the register `qu`, with the pointer updated post-loading by the value in the register `rs2`.

**Operation:**

```c
qu[127:0] = {4{load32({rs1[31:0]})}}
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDBC.8.IP

**Syntax:** `ESP.VLDBC.8.IP qu,rs1,imm`

**Description:**

These instructions load 8 bits of data from memory to the register `qu` with a pointer post updated by an immediate value.

imm starts at -128, ends at 127, and the step is 1.

**Operation:**

```c
qu[127:0] = {16{load8({rs1[31:0]})}}
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDBC.8.XP

**Syntax:** `ESP.VLDBC.8.XP qu,rs1,rs2`

**Description:**

These instructions load 8 bits of data from memory to the register `qu`, with the pointer updated post-loading by the value in the register `rs2`.

**Operation:**

```c
qu[127:0] = {16{load8({rs1[31:0]})}}
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDEXT.S16.IP

**Syntax:** `ESP.VLDEXT.S16.IP qu,qz,rs1,imm`

**Description:**

This instruction loads 128 bit of data from memory, sign-extends each 16-bit segment to 32 bits, with pointer post update by immediate value.

imm is start at -2048, end at 2032, step is 16.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 31:  0] = { {16{DataIn[ 15]}}, DataIn[ 15:  0] }
    qu[ 63: 32] = { {16{DataIn[ 31]}}, DataIn[ 31: 16] }
    qu[ 95: 64] = { {16{DataIn[ 47]}}, DataIn[ 47: 32] }
    qu[127: 96] = { {16{DataIn[ 63]}}, DataIn[ 63: 48] }
    qv[ 31:  0] = { {16{DataIn[ 79]}}, DataIn[ 79: 64] }
    qv[ 63: 32] = { {16{DataIn[ 95]}}, DataIn[ 95: 80] }
    qv[ 95: 64] = { {16{DataIn[111]}}, DataIn[111: 96] }
    qv[127: 96] = { {16{DataIn[127]}}, DataIn[127:112] }
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDEXT.S16.XP

**Syntax:** `ESP.VLDEXT.S16.XP qu,qz,rs1,rs2`

**Description:**

This instruction loads 128-bit data from memory and sign-extends the data from a 16-bit segment to a 32-bit segment.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 31:  0] = { {16{DataIn[ 15]}}, DataIn[ 15:  0] }
    qu[ 63: 32] = { {16{DataIn[ 31]}}, DataIn[ 31: 16] }
    qu[ 95: 64] = { {16{DataIn[ 47]}}, DataIn[ 47: 32] }
    qu[127: 96] = { {16{DataIn[ 63]}}, DataIn[ 63: 48] }
    qv[ 31:  0] = { {16{DataIn[ 79]}}, DataIn[ 79: 64] }
    qv[ 63: 32] = { {16{DataIn[ 95]}}, DataIn[ 95: 80] }
    qv[ 95: 64] = { {16{DataIn[111]}}, DataIn[111: 96] }
    qv[127: 96] = { {16{DataIn[127]}}, DataIn[127:112] }
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDEXT.S8.IP

**Syntax:** `ESP.VLDEXT.S8.IP qu,qz,rs1,imm`

**Description:**

This instruction loads 128 bit data from memory, and sign-extend the data as 8-bit segment to 16-bit, with pointer post update by immediate value.

imm starts at -2048, ends at 2032, with a step of step 16.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 15:  0] = { {8{DataIn[  7]}}, DataIn[  7:  0] }
    qu[ 31: 16] = { {8{DataIn[ 15]}}, DataIn[ 15:  8] }
    qu[ 47: 32] = { {8{DataIn[ 23]}}, DataIn[ 23: 16] }
    qu[ 63: 48] = { {8{DataIn[ 31]}}, DataIn[ 31: 24] }
    qu[ 79: 64] = { {8{DataIn[ 39]}}, DataIn[ 39: 32] }
    qu[ 95: 80] = { {8{DataIn[ 47]}}, DataIn[ 47: 40] }
    qu[111: 96] = { {8{DataIn[ 55]}}, DataIn[ 55: 48] }
    qu[127:112] = { {8{DataIn[ 63]}}, DataIn[ 63: 56] }
    qv[ 15:  0] = { {8{DataIn[ 71]}}, DataIn[ 71: 64] }
    qv[ 31: 16] = { {8{DataIn[ 79]}}, DataIn[ 79: 72] }
    qv[ 47: 32] = { {8{DataIn[ 87]}}, DataIn[ 87: 80] }
    qv[ 63: 48] = { {8{DataIn[ 95]}}, DataIn[ 95: 88] }
    qv[ 79: 64] = { {8{DataIn[103]}}, DataIn[103: 96] }
    qv[ 95: 80] = { {8{DataIn[111]}}, DataIn[111:104] }
    qv[111: 96] = { {8{DataIn[119]}}, DataIn[119:112] }
    qv[127:112] = { {8{DataIn[127]}}, DataIn[127:120] }
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDEXT.S8.XP

**Syntax:** `ESP.VLDEXT.S8.XP qu,qz,rs1,rs2`

**Description:**

This instruction loads 128-bit data from memory and sign-extends the data from an 8-bit segment to a 16-bit segment.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 15:  0] = { {8{DataIn[  7]}}, DataIn[  7:  0] }
    qu[ 31: 16] = { {8{DataIn[ 15]}}, DataIn[ 15:  8] }
    qu[ 47: 32] = { {8{DataIn[ 23]}}, DataIn[ 23: 16] }
    qu[ 63: 48] = { {8{DataIn[ 31]}}, DataIn[ 31: 24] }
    qu[ 79: 64] = { {8{DataIn[ 39]}}, DataIn[ 39: 32] }
    qu[ 95: 80] = { {8{DataIn[ 47]}}, DataIn[ 47: 40] }
    qu[111: 96] = { {8{DataIn[ 55]}}, DataIn[ 55: 48] }
    qu[127:112] = { {8{DataIn[ 63]}}, DataIn[ 63: 56] }
    qv[ 15:  0] = { {8{DataIn[ 71]}}, DataIn[ 71: 64] }
    qv[ 31: 16] = { {8{DataIn[ 79]}}, DataIn[ 79: 72] }
    qv[ 47: 32] = { {8{DataIn[ 87]}}, DataIn[ 87: 80] }
    qv[ 63: 48] = { {8{DataIn[ 95]}}, DataIn[ 95: 88] }
    qv[ 79: 64] = { {8{DataIn[103]}}, DataIn[103: 96] }
    qv[ 95: 80] = { {8{DataIn[111]}}, DataIn[111:104] }
    qv[111: 96] = { {8{DataIn[119]}}, DataIn[119:112] }
    qv[127:112] = { {8{DataIn[127]}}, DataIn[127:120] }
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDEXT.U16.IP

**Syntax:** `ESP.VLDEXT.U16.IP qu,qz,rs1,imm`

**Description:**

This instruction loads 128-bit data from memory and zero-extends the data from a 16-bit segment to a 32-bit segment.

`imm` starts at -2048, ends at 2032, and steps in increments of 16.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 31:  0] = { {16{0}}, DataIn[ 15:  0] }
    qu[ 63: 32] = { {16{0}}, DataIn[ 31: 16] }
    qu[ 95: 64] = { {16{0}}, DataIn[ 47: 32] }
    qu[127: 96] = { {16{0}}, DataIn[ 63: 48] }
    qv[ 31:  0] = { {16{0}}, DataIn[ 79: 64] }
    qv[ 63: 32] = { {16{0}}, DataIn[ 95: 80] }
    qv[ 95: 64] = { {16{0}}, DataIn[111: 96] }
    qv[127: 96] = { {16{0}}, DataIn[127:112] }
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDEXT.U16.XP

**Syntax:** `ESP.VLDEXT.U16.XP qu,qz,rs1,rs2`

**Description:**

This instruction loads 128-bit data from memory and zero-extends the data from a 16-bit segment to a 32-bit segment.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 31:  0] = { {16{0}}, DataIn[ 15:  0] }
    qu[ 63: 32] = { {16{0}}, DataIn[ 31: 16] }
    qu[ 95: 64] = { {16{0}}, DataIn[ 47: 32] }
    qu[127: 96] = { {16{0}}, DataIn[ 63: 48] }
    qv[ 31:  0] = { {16{0}}, DataIn[ 79: 64] }
    qv[ 63: 32] = { {16{0}}, DataIn[ 95: 80] }
    qv[ 95: 64] = { {16{0}}, DataIn[111: 96] }
    qv[127: 96] = { {16{0}}, DataIn[127:112] }
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDEXT.U8.IP

**Syntax:** `ESP.VLDEXT.U8.IP qu,qz,rs1,imm`

**Description:**

This instruction loads 128-bit data from memory and zero-extends the data from an 8-bit segment to a 16-bit segment.

`imm` starts at -2048, ends at 2032, and steps in increments of 16.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 15:  0] = { {8{0}}, DataIn[  7:  0] }
    qu[ 31: 16] = { {8{0}}, DataIn[ 15:  8] }
    qu[ 47: 32] = { {8{0}}, DataIn[ 23: 16] }
    qu[ 63: 48] = { {8{0}}, DataIn[ 31: 24] }
    qu[ 79: 64] = { {8{0}}, DataIn[ 39: 32] }
    qu[ 95: 80] = { {8{0}}, DataIn[ 47: 40] }
    qu[111: 96] = { {8{0}}, DataIn[ 55: 48] }
    qu[127:112] = { {8{0}}, DataIn[ 63: 56] }
    qv[ 15:  0] = { {8{0}}, DataIn[ 71: 64] }
    qv[ 31: 16] = { {8{0}}, DataIn[ 79: 72] }
    qv[ 47: 32] = { {8{0}}, DataIn[ 87: 80] }
    qv[ 63: 48] = { {8{0}}, DataIn[ 95: 88] }
    qv[ 79: 64] = { {8{0}}, DataIn[103: 96] }
    qv[ 95: 80] = { {8{0}}, DataIn[111:104] }
    qv[111: 96] = { {8{0}}, DataIn[119:112] }
    qv[127:112] = { {8{0}}, DataIn[127:120] }
    rs1[31:0] = rs1[31:0] + imm
```

## ESP.VLDEXT.U8.XP

**Syntax:** `ESP.VLDEXT.U8.XP qu,qz,rs1,rs2`

**Description:**

This instruction loads 128-bit data from memory and zero-extends the data from an 8-bit segment to a 16-bit segment.

**Operation:**

```c
DataIn[127:0] = load128(rs1[31:0])
    qu[ 15:  0] = { {8{0}}, DataIn[  7:  0] }
    qu[ 31: 16] = { {8{0}}, DataIn[ 15:  8] }
    qu[ 47: 32] = { {8{0}}, DataIn[ 23: 16] }
    qu[ 63: 48] = { {8{0}}, DataIn[ 31: 24] }
    qu[ 79: 64] = { {8{0}}, DataIn[ 39: 32] }
    qu[ 95: 80] = { {8{0}}, DataIn[ 47: 40] }
    qu[111: 96] = { {8{0}}, DataIn[ 55: 48] }
    qu[127:112] = { {8{0}}, DataIn[ 63: 56] }
    qv[ 15:  0] = { {8{0}}, DataIn[ 71: 64] }
    qv[ 31: 16] = { {8{0}}, DataIn[ 79: 72] }
    qv[ 47: 32] = { {8{0}}, DataIn[ 87: 80] }
    qv[ 63: 48] = { {8{0}}, DataIn[ 95: 88] }
    qv[ 79: 64] = { {8{0}}, DataIn[103: 96] }
    qv[ 95: 80] = { {8{0}}, DataIn[111:104] }
    qv[111: 96] = { {8{0}}, DataIn[119:112] }
    qv[127:112] = { {8{0}}, DataIn[127:120] }
    rs1[31:0] = rs1[31:0] + rs2[31:0]
```

## ESP.VLDHBC.16.INCP

**Syntax:** `ESP.VLDHBC.16.INCP qu,qz,rs1`

**Description:**

This instruction loads 16-byte data from memory, extends it to 256 bits in the following way, and assigns the result to the registers `qu` and `qz`. After the access, the value in the register `rs1` is incremented by 16.\\
