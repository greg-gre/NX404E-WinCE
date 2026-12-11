# NX404E WinCE ARM diagnostic

Experimental read-only diagnostic for Clarion NX404E research.

## Current v0.1 scope
- Windows CE / CPU / RAM / display report
- touch DOWN/UP logging
- device-change logging
- writes `NX404E_DIAG.txt` on SD when available
- exits after 5 taps in the lower-right corner

## Deliberately NOT included yet
- firmware flashing
- NandFlash writes
- raw disk writes
- OS backup/dump
- Android Auto receiver

The first objective is to prove that our own CeGCC-built ARM WinCE executable runs correctly on the NX404E before adding backup, USB/AOAP, H.264, audio and microphone diagnostics.
