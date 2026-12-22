import ghidra.GhidraApplicationLayout;
import ghidra.GhidraLaunchable;
import ghidra.GhidraLauncher;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.base.project.GhidraProject;
import ghidra.framework.Application;
import ghidra.framework.HeadlessGhidraApplicationConfiguration;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Program;
import ghidra.program.model.symbol.Reference;
import ghidra.util.task.TaskMonitor;
import java.util.Map;
import java.util.TreeMap;

/** Offline read-only pseudocode export; never runs the imported executable. */
public class StaticExport implements GhidraLaunchable {
    private static final long[] TARGETS = {
        0x004158a6L, 0x004158b6L, 0x004158e1L, 0x00415904L, 0x00415940L,
        0x00415972L, 0x00415ab4L, 0x00415ac1L, 0x00417d68L, 0x00417ea0L,
        0x00418a85L, 0x00418bf0L, 0x00418c75L, 0x00418d11L, 0x00418fb8L,
        0x00419f95L, 0x00419fb1L, 0x00419fcdL, 0x0041c875L, 0x0041dd47L,
        0x0042779dL, 0x004277d3L, 0x004279abL, 0x004279e6L, 0x00428738L,
        0x004287f9L, 0x00431fb8L, 0x0043204bL,
        0x00416180L, 0x00417ed0L, 0x00418040L, 0x00426b10L,
        0x004283e0L, 0x00428810L, 0x004157a0L, 0x004297c0L,
        0x0042fa60L, 0x00427a00L, 0x00428ba0L, 0x00417850L
    };

    public static void main(String[] args) throws Exception {
        String[] forwarded = new String[args.length + 1];
        forwarded[0] = StaticExport.class.getName();
        System.arraycopy(args, 0, forwarded, 1, args.length);
        GhidraLauncher.launch(forwarded);
    }

    @Override
    public void launch(GhidraApplicationLayout layout, String[] args) throws Exception {
        Application.initializeApplication(layout, new HeadlessGhidraApplicationConfiguration());
        GhidraProject project = GhidraProject.openProject(args[0], args[1], true);
        Program program = null;
        DecompInterface decompiler = new DecompInterface();
        try {
            program = project.openProgram("/", "GamingMouse.exe", true);
            Map<Long, Function> functions = new TreeMap<>();
            var nearby = program.getFunctionManager().getFunctions(true);
            while (nearby.hasNext()) {
                Function function = nearby.next();
                long entry = function.getEntryPoint().getOffset();
                if (entry >= 0x00430700L && entry < 0x00431210L)
                    functions.put(entry, function);
            }
            for (long table : new long[]{0x00602000L, 0x0060203cL, 0x00602044L, 0x0060205cL}) {
                Address address = program.getAddressFactory().getDefaultAddressSpace().getAddress(table);
                byte[] bytes = new byte[64];
                program.getMemory().getBytes(address, bytes);
                System.out.printf("TABLE %08x:", table);
                for (byte value : bytes) System.out.printf(" %02x", value & 255);
                System.out.println();
            }
            for (long target : new long[]{0x00427710L, 0x004283e0L, 0x00428810L, 0x00608fdcL, 0x00608888L}) {
                Address address = program.getAddressFactory().getDefaultAddressSpace().getAddress(target);
                for (Reference reference : program.getReferenceManager().getReferencesTo(address)) {
                    Function caller = program.getFunctionManager().getFunctionContaining(reference.getFromAddress());
                    System.out.printf("XREF %08x from=%s type=%s function=%s%n", target,
                        reference.getFromAddress(), reference.getReferenceType(), caller == null ? "<none>" : caller.getName());
                    if (caller != null) functions.put(caller.getEntryPoint().getOffset(), caller);
                }
            }
            for (long target : TARGETS) {
                Address address = program.getAddressFactory().getDefaultAddressSpace().getAddress(target);
                Function function = program.getFunctionManager().getFunctionContaining(address);
                System.out.printf("TARGET 0x%08x function=%s%n", target,
                    function == null ? "<none>" : function.getName() + " @ " + function.getEntryPoint());
                if (function != null) functions.put(function.getEntryPoint().getOffset(), function);
            }
            decompiler.openProgram(program);
            for (Function function : functions.values()) {
                System.out.println("\n===== " + function.getName() + " @ " + function.getEntryPoint()
                    + " size=" + function.getBody().getNumAddresses() + " =====");
                DecompileResults result = decompiler.decompileFunction(function, 60, TaskMonitor.DUMMY);
                if (result.decompileCompleted() && result.getDecompiledFunction() != null)
                    System.out.println(result.getDecompiledFunction().getC());
                else System.out.println("DECOMPILE_FAILED " + result.getErrorMessage());
            }
        } finally {
            decompiler.dispose();
            if (program != null) project.close(program);
            project.close();
        }
    }
}
