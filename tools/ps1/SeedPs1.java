// SeedPs1.java - Ghidra pre-script for a raw Hogs of War PlayStation memory image.
//
// The images made by extract_modules.py are plain memory (base 0x80010000,
// MIPS little endian) without symbols, so Ghidra's analysis finds little on
// its own. Before it runs, this script:
//   - sets the gp register to 0x8002B500 (the loader sets it at 0x8001794C),
//     so gp-relative globals resolve;
//   - marks the entry point 0x800178CC;
//   - creates a function at every jal target, and at every word that points
//     to a stack-frame prologue (addiu sp,sp,-n), which finds the C++
//     virtual methods only ever called through tables.
// Usage: see tools/ps1/README.md. Never commit what Ghidra produces.
//
// @category OpenHogs
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.mem.*;
import java.math.BigInteger;
/** Seeds functions and gp before the analysis of a PS1 image. */
public class SeedPs1 extends GhidraScript {
  public void run() throws Exception {
    Memory mem = currentProgram.getMemory();
    AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
    Address start = sp.getAddress(0x80010000L), end = sp.getAddress(0x80010000L + mem.getSize() - 1);
    Register gp = currentProgram.getRegister("gp");
    currentProgram.getProgramContext().setValue(gp, start, end, BigInteger.valueOf(0x8002b500L));
    java.util.TreeSet<Long> targets = new java.util.TreeSet<>();
    targets.add(0x800178ccL);
    for (long a = 0x80010000L; a <= end.getOffset() - 3; a += 4) {
      int w = mem.getInt(sp.getAddress(a));
      if ((w >>> 26) == 3) {
        long t = (a & 0xf0000000L) | ((long)(w & 0x03ffffff) << 2);
        if (t >= 0x80010000L && t <= end.getOffset()) targets.add(t);
      }
    }
    // Pointers stored as data (C++ vtables, callback tables) that land on a stack-frame prologue.
    for (long a = 0x80010000L; a <= end.getOffset() - 3; a += 4) {
      long p = mem.getInt(sp.getAddress(a)) & 0xffffffffL;
      if (p >= 0x80010000L && p <= end.getOffset() - 3 && (p & 3) == 0) {
        int w = mem.getInt(sp.getAddress(p));
        if ((w >>> 16) == 0x27bd && (short)(w & 0xffff) < 0) targets.add(p);
      }
    }
    println("jal targets: " + targets.size());
    for (long t : targets) {
      Address a = sp.getAddress(t);
      disassemble(a);
      if (getFunctionAt(a) == null) createFunction(a, null);
    }
    addEntryPoint(sp.getAddress(0x800178ccL));
  }
}
