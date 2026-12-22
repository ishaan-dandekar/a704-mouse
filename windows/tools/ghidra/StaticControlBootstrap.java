import java.lang.reflect.Method;
import java.util.Arrays;

/** Adds the exporter to Ghidra's loader without altering the installation. */
public class StaticControlBootstrap {
    public static void main(String[] args) throws Exception {
        ClassLoader loader = ClassLoader.getSystemClassLoader();
        loader.getClass().getMethod("addPath", String.class).invoke(loader, args[0]);
        Class<?> launcher = loader.loadClass("ghidra.GhidraLauncher");
        String[] forwarded = new String[args.length];
        forwarded[0] = "StaticControls";
        System.arraycopy(args, 1, forwarded, 1, args.length - 1);
        launcher.getMethod("launch", String[].class).invoke(null, (Object) forwarded);
    }
}

