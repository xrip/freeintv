# Mattel Intellivision Hardware Specifications

**Reference Document for Emulator Implementation**
**Based on Original 1979 Intellivision Console**

## Overview

The Mattel Intellivision was released in 1979 as a second-generation video game console. This document provides complete technical specifications for accurate emulation implementation.

## 1. CP1610 CPU Specifications

### Clock and Timing
- **Machine cycle rate**: 894.886 KHz (NTSC), 1 MHz (PAL/SECAM)
- **Base clock**: 1.7897725 MHz two-phase clock (NTSC)
- **Individual operations**: 4-12 micro cycles
- **Address width**: 16-bit
- **Instruction opcode width**: 10-bit (stored as "decles")

### Registers
- **8 × 16-bit general purpose registers** (R0-R7)
- **R7**: Program Counter (PC)
  - Reset address: `$1000`
  - Interrupt address: `$1004`
- **R6**: Stack Pointer (SP)
- **R4-R5**: Auto-increment on indirect reads/writes

### Status Flags
- **S (Sign)**: Indicates negative result
- **Z (Zero)**: Indicates zero result
- **O (Overflow)**: Indicates signed overflow
- **C (Carry)**: Indicates unsigned integer overflow
- **I (Interrupt Enable)**
- **D (Double Byte Data)**

### Instruction Set (7 Primary Instructions)
1. **MVI (Move In)**: Read value into register from memory
2. **MVO (Move Out)**: Write value from register to memory
3. **ADD**: Add two values together
4. **SUB**: Subtract two values
5. **CMP**: Compare two values by subtracting them
6. **AND**: Bitwise logical AND
7. **XOR**: Bitwise logical XOR

### Addressing Modes
- **Register Mode**: Operations between two registers
- **Direct Mode**: Operations on values directly from memory locations
- **Indirect Mode**: Address obtained from register
- **Immediate Mode**: Uses constant values
- **Stack operations**
- **Implied addressing**

### Instruction Formats
- **Most opcodes**: 10-bit wide (1 decle)
- **Some opcodes**: 2-3 memory locations (bidecles/tridecles)
- **Total opcodes**: 1024 separate op-codes
- **Data widths**: Supports 8-bit, 10-bit, 14-bit, and 16-bit data

## 2. Memory Map and Organization

### Official Memory Map
```
$0000-$003F: STIC Registers (Read/Write during VBlank Period 1)
$0040-$007F: STIC-responsive (Read only)
$0100-$01EF: Scratchpad RAM (240 bytes, 8-bit wide)
$01F0-$01FF: PSG Registers (Read/Write)
$0200-$035F: System RAM (352 × 16-bits = 704 bytes, dual-ported)
$1000-$1FFF: Executive ROM (4K, 10-bit wide)
$3000-$37FF: Graphics ROM (2K, 8-bit wide)
$3800-$39FF: Graphics RAM (512 bytes, 8-bit wide)
```

### Additional Memory Regions
```
$0360-$03FF: Garbage values (Intellivision II)
$0400-$04FF: Additional EXEC ROM (Intellivision II)
$3A00-$3FFF: Additional Graphics RAM
$4000-$403F: STIC Registers (Write, VBlank Period 1)
$7800-$7FFF: Additional Graphics RAM (Write)
```

### Cartridge Memory Regions (Safe Mapping Areas)
```
$4800-$6FFF: Cartridge ROM
$9000-$BFFF: Cartridge ROM
$D000-$DFFF: Cartridge ROM
$F000-$FFFF: Cartridge ROM
```

### Bus Architecture
- **CPU Address/Data bus**: 16-bit multiplexed
- **STIC Address/Data bus**: 14-bit multiplexed
- **Control signals**: BDIR, BC2, BC1
- **Bidirectional with external pull-up resistors**
- **Unresponsive locations return**: `$FFFF`

## 3. Video Display Processor (STIC) Specifications

### Chip Information
- **Chip**: General Instruments AY-3-8900-1

### Display Resolution
- **Display**: 160×96 pixels (visible area: 159×96)
- **Background**: 20×12 cards (8×8 pixels each) = 240 total cards
- **NTSC**: 167×105 pixels addressable
- **PAL**: 168×104 pixels addressable

### Color Palette (16 colors)
**Primary Set (0-7):**
- 0: Black
- 1: Blue
- 2: Red
- 3: Tan
- 4: Dark Green
- 5: Green
- 6: Yellow
- 7: White

**Pastel Set (8-15):**
- 8: Grey
- 9: Cyan
- 10: Orange
- 11: Brown
- 12: Pink
- 13: Light Blue
- 14: Yellow-Green
- 15: Purple

### Moveable Objects (MOBs - Hardware Sprites)
- **Maximum**: 8 simultaneous MOBs
- **Sizes**: 8×8 or 8×16 pixels
- **Horizontal stretching**: 2×
- **Vertical stretching**: 2×, 4×, or 8×
- **Mirroring**: Horizontal, vertical, or both
- **Colors**: Single color per MOB
- **Collision detection**: With other MOBs, background, and screen border

### Background Display Modes
1. **Foreground/Background Mode**: Individual card color definition, one color limited to 8 primary colors
2. **Color Stack Mode**: Uses 4-color circular stack for background colors
3. **Colored Squares Mode**: Each card quadrant can be one of 8 colors

### STIC Registers
```
$00-$07: MOB X Coordinates
$08-$0F: MOB Y Coordinates
$10-$17: MOB Attribute Registers
$18-$1F: MOB Collision Registers
$20-$27: (Reserved)
$28-$2B: Color Stack
$2C: Border Color
$2D-$2F: (Reserved)
$30-$31: Horizontal/Vertical Scrolling Delay
$32-$3F: (Reserved)
```

## 4. Programmable Sound Generator (PSG) Specifications

### Chip Information
- **Chip**: AY-3-8914 (Intellivision-specific variant of AY-3-8910)

### Audio Specifications
- **Channels**: 3 independent analog output channels
- **Clock frequency**: 3.579545 MHz ÷ 16 = 223,721.5625 Hz (NTSC)
- **Clock frequency**: 4 MHz ÷ 16 = 250,000 Hz (PAL)
- **Frequency range**: 30 Hz to 125 kHz (12-bit frequency control)
- **Tone calculation**: `Frequency = (sound clock) / (32 × channel period)`

### Register Layout (16 total, R0-R15)
- **Memory locations**: `$01F0-$01FF` (Master Component)
- **Memory locations**: `$00F0-$00FF` (ECS)
- **Register width**: 8-bit (except Volume/Envelope: 6-bit in AY-3-8914)

### Audio Features
- **Square wave tone generators**: 3 channels
- **Noise generator**: Pseudo-random algorithm
- **Volume envelope generator**
- **Volume levels**: 4-bit (`$00-$0F`)
- **Envelope generator**: For levels `$30-$3F`
- **Noise calculation**: `noise = (noise >> 1) ^ ((noise & 1) ? 0x14000 : 0)`

### Enhanced AY-3-8914 Features
- **6-bit Volume/Envelope register** (vs 5-bit in standard AY-3-8910)
- **Additional C0/C1 bits**: For volume output shifting (0, 1, or 2 bits right)

## 5. Cartridge System and ROM Formats

### ROM Format
- **Native format**: 10-bit wide ROM (decles)
- **Commercial games**: 10-bit Mask ROMs
- **Development**: Dual 8-bit EPROMs (low 8 bits + high 2 bits)
- **Modern homebrew**: 16-bit EPROMs

### ROM Sizes
- **Early games**: 4,096 decles (5,120 bytes equivalent)
- **Later games**: 8,192, 12,288, 16,384, 24,576 decles
- **Binary ROM format**: Double the decle size

### Loading Mechanism
1. Executive ROM checks `$4800` and `$7000` for viable ROM
2. If found: Immediate program execution
3. If not found: Normal startup sequence, jump to `$5000` (standard cartridge start)

### Physical Interface
- **Connector**: 44-pin edge-card connector (0.1" spacing)
- **Bus**: 16-bit multiplexed address/data bus
- **Control signals**: BC1, BC2, BDIR, ~BUSAK, SR1, RESET, ~MSYNC
- **Power**: +5V (Vcc)
- **Master Clock**: 3.579545 MHz
- **Support**: External audio/video inputs, Intellivoice serial bus signals

### Word-Addressable Architecture
- Each memory location holds 16-bit word
- 10-bit ROMs fill upper bits with 0s
- **Bidecles**: 16-bit values stored in two successive 10-bit locations

## 6. System Timing and Synchronization

### Frame Rates
- **NTSC**: 29.97 fps (60 fields/second)
- **PAL**: 25 fps (50 fields/second)

### VBlank Timing (NTSC)
- **VBlank interrupt frequency**: Every 14,934 CPU cycles (some sources: 14,394)
- **VBlank interrupt duration**: 3,791 CP1610 clock cycles
- **STIC register access window**: ~2,900 cycles after VBlank interrupt

### VBlank Periods
- **VBlank Period 1**: STIC registers accessible (~2,900 cycles NTSC)
- **VBlank Period 2**: Graphics ROM/RAM accessible (longer than Period 1)

### PAL/SECAM Differences
- Longer VBlank periods due to lower refresh rate
- PSG generates slightly lower frequency tones
- Games run slower due to reduced "heartbeat" frequency
- **Design recommendation**: Target tighter NTSC timing windows

### Synchronization Requirements
- STIC generates VBlank interrupt for CPU synchronization
- System RAM implements Bus Copy mode during VBlank
- Graphics updates must occur during VBlank periods
- **"No flicker law"**: Display manipulation only during vertical retrace

### Critical Timing Relationships
- CPU-STIC synchronization via VBlank interrupt
- PSG clock derived from STIC master clock
- Game logic timing dependent on VBlank frequency
- Memory access restrictions outside VBlank periods

## 7. Input System

### Controller Interface
- **Disc**: 16-direction disc (not analog)
- **Action buttons**: 4 side action buttons
- **Keypad**: 12-button telephone-style keypad
- **Interface**: Multiplexed through I/O ports
- **Scanning**: Row/column matrix scanning for keypad

### Input Timing
- Controller scanning occurs during VBlank
- Debouncing handled in software
- Multiple controller support (up to 2 controllers)

## 8. Audio/Video Output

### Video Output
- **Signal**: Composite video (NTSC/PAL)
- **Colors**: 16 simultaneous colors from palette
- **Timing**: Synchronized with master clock
- **Interlaced**: Standard TV interlaced output

### Audio Output
- **Channels**: Mono output (mixed from 3 PSG channels)
- **Frequency response**: Limited by PSG capabilities
- **Output level**: Line level for TV input

## Implementation Notes for Emulator

### Critical Timing Requirements
1. Maintain cycle-accurate CPU timing
2. Respect VBlank timing windows
3. Synchronize all components to master clock
4. Handle memory access restrictions properly

### Memory Access Patterns
1. STIC registers only accessible during VBlank Period 1
2. Graphics ROM/RAM accessible during VBlank Period 2
3. System RAM dual-ported for CPU/STIC access
4. Cartridge ROM always accessible

### Accuracy Priorities
1. **Highest**: CPU instruction timing and execution
2. **High**: VBlank timing and STIC synchronization
3. **Medium**: Audio sample accuracy and PSG timing
4. **Lower**: Exact video timing (can be approximated)

This specification provides the technical foundation for implementing an accurate Intellivision emulator that maintains compatibility with original software while providing educational insight into the console's architecture.