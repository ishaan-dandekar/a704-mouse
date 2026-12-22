import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

import java.util.Map;
import java.util.TreeMap;

public class DumpRelevantFunctions extends GhidraScript {
    private static final long[] TARGETS = {
        0x004158a6L, 0x004158b6L, 0x004158e1L, 0x00415904L, 0x00415940L,
        0x00415972L, 0x00415ab4L, 0x00415ac1L, 0x00417d68L, 0x00417ea0L,
        0x00418a85L, 0x00418bf0L, 0x00418c75L, 0x00418d11L, 0x00418fb8L,
        0x00419f95L, 0x00419fb1L, 0x00419fcdL, 0x0041c875L, 0x0041dd47L,
        0x0042779dL, 0x004277d3L, 0x004279abL, 0x004279e6L, 0x00428738L,
        0x004287f9L, 0x00431fb8L, 0x0043204bL
    };

    @Override
    public void run() throws Exception {
        Map<Long, Function> functions = new TreeMap<>();
        for (long target : TARGETS) {
            Address address = toAddr(target);
            Function function = getFunctionContaining(address);
            println(String.format("TARGET 0x%08x function=%s", target,
                function == null ? "<none>" : function.getName() + " @ " + function.getEntryPoint()));
            if (function != null) {
                functions.put(function.getEntryPoint().getOffset(), function);
            }
        }

        DecompInterface decompiler = new DecompInterface();
        decompiler.openProgram(currentProgram);
        for (Function function : functions.values()) {
            monitor.checkCancelled();
            println("\n===== " + function.getName() + " @ " + function.getEntryPoint()
                + " size=" + function.getBody().getNumAddresses() + " =====");
            DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
            if (result.decompileCompleted() && result.getDecompiledFunction() != null) {
                println(result.getDecompiledFunction().getC());
            } else {
                println("DECOMPILE_FAILED " + result.getErrorMessage());
            }
        }
        decompiler.dispose();
    }
}
