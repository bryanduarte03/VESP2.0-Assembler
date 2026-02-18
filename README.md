# VESP 2.0 Assembler

This repository contains an assembler for the **VESP 2.0 (Very Simple Processor)** ISA designed by Prof. Yavuz Oruc at the University of Maryland (UMD). The assembler takes in assembly language source code written for the VESP 2.0 instruction set and produces machine-readable instruction words that can be executed on the VESP machine.

The purpose of this project is to demonstrate my understanding of computer architecture, assembly language encoding, and systems programming in C without using high-level libraries.

## 💡 Project Overview

The VESP 2.0 assembler:

- Parses VESP 2.0 assembly code (`.asm` or `.s`)
- Converts instructions into 4-digit machine code
- Handles labels using a two-pass algorithm
- Outputs binary-encoded instructions suitable for the VESP processor

This project was completed as part of the Computer Architecture course at UMD and demonstrates deep engagement with instruction encoding and low-level systems implementation.

## 🧠 Skills Demonstrated

- Knowledge of instruction set architecture (ISA)
- Text parsing and symbol table construction
- Two-pass assembler algorithm
- Systems-level C programming
- Problem decomposition and engineering tradeoffs

## 🛠 Usage

To build and run the assembler:

```bash
# Compile
gcc -o VESP2.0Assembler VESP2.0Assembler.c

# Run the assembler
./VESP2.0Assembler input.asm output.bin
