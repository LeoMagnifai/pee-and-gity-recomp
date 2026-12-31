import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;

public class DumpAll extends GhidraScript {
  @Override public void run() throws Exception {
    String out = getScriptArgs()[0];
    DecompInterface di = new DecompInterface();
    di.openProgram(currentProgram);
    PrintWriter pw = new PrintWriter(new FileWriter(out + "/all_funcs.c"));
    PrintWriter idx = new PrintWriter(new FileWriter(out + "/func_index.txt"));
    FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
    int n=0;
    while (it.hasNext()) {
      Function f = it.next();
      DecompileResults r = di.decompileFunction(f, 60, monitor);
      long size = f.getBody().getNumAddresses();
      idx.println(f.getEntryPoint() + "\t" + f.getName() + "\t" + size);
      pw.println("// ===== " + f.getEntryPoint() + " " + f.getName() + " size=" + size);
      if (r.decompileCompleted()) pw.println(r.getDecompiledFunction().getC());
      else pw.println("// FAILED: " + r.getErrorMessage());
      n++;
    }
    pw.close(); idx.close();
    println("dumped " + n);
  }
}
