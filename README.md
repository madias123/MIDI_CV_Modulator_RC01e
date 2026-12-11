<img width="1319" height="995" alt="grafik" src="https://github.com/user-attachments/assets/cc143cd5-9dc6-47e6-9d5a-0cd84fa380e5" />
Feel free to use it as a blueprint for your own Step Sequencer project with a RP2040 - please use the modded libraries included in this repo.


MCU: Raspberry Pi Pico (RP2040), arduino-pico, USB-Stack Pico SDK, Flash 16MB (8MB Sketch / 8MB FS).

Display & DAC: ILI9341 (320×240, TFT_eSPI, Setup_ILI9341_SPI2_MD.h, SPI1); MCP4922 ("MD_MCP_DAC.h", SPI0, CS GP17, 20 MHz, setExclusiveSPI(true)), 12-Bit CV0/CV1.

I/O, MIDI & LED: MCP23017 ("MD_MCP23017.h", I²C 0x20, INT GP28) für Buttons 0–15; Serial1 (GP0 TX, GP1 RX, 31250 Baud, 256B FIFO); WS2812 RGB-LED an GP23 (PIO).

First off: This hardware prototype was never intended for this specific use—it’s a testbed for a much larger hardware sequencer.

Fully modular with comprehensive routing (HW MIDI, USB MIDI, CV).

Scale-based mode (supporting all scale types).

Complete synchronization functions (Master/Slave, etc.).

6 sequencers, each with 64 steps and 8 patterns. Every sequencer is modularly routable and can function as a mono-step sequencer, in CC mode, as a polyphonic piano roll, or for drum patterns. Each sequencer can operate in "one-shot" or loop mode and supports a MIDI transpose function.

4 fully modular LFOs: outputs routable to CV or MIDI CC; individually triggerable via MIDI clock, MIDI note-on/key events, or sequencer outputs.

4 ADSR envelopes: exponential/linear and fast/slow settings; outputs routable to MIDI CC or CV, with triggering possible from any of the sequencers.

Simple Song Mode (pattern chaining + transposition).

128 drum patterns in ROM, 128 for user storage, 8 banks of 128 patches each, and global patches (for routing configurations, etc.).

Everything—with the exception of saving data to flash memory—operates in real-time, without any dropouts or interruptions. For instance, drum patterns can be previewed in real-time directly from ROM/RAM.
