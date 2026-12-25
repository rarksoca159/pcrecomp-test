// Export readable, function-level Ghidra C pseudocode.
// @category Analysis
//
// Run with:
//   analyzeHeadless <project-dir> <project-name> -import input/SpinWin.exe \
//     -scriptPath tools/ghidra -postScript DecompileSplit.java decompiled/spinwin

import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.FunctionManager;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Locale;

public class DecompileSplit extends GhidraScript {

    private static String safeFilePart(String value) {
        String safe = value.replaceAll("[^A-Za-z0-9_.-]", "_");
        return safe.isEmpty() ? "unnamed" : safe;
    }

    private static String json(String value) {
        if (value == null) return "null";
        StringBuilder out = new StringBuilder("\"");
        for (int i = 0; i < value.length(); i++) {
            char c = value.charAt(i);
            switch (c) {
                case '\\': out.append("\\\\"); break;
                case '"': out.append("\\\""); break;
                case '\n': out.append("\\n"); break;
                case '\r': out.append("\\r"); break;
                case '\t': out.append("\\t"); break;
                default:
                    if (c < 0x20) {
                        out.append(String.format(Locale.ROOT, "\\u%04x", (int)c));
                    } else {
                        out.append(c);
                    }
            }
        }
        return out.append('"').toString();
    }

    private static void writeUtf8(Path path, String content) throws Exception {
        Files.createDirectories(path.getParent());
        Files.write(path, content.getBytes(StandardCharsets.UTF_8));
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outputPath;

        if (args.length > 0 && !args[0].trim().isEmpty()) {
            outputPath = args[0];
        } else {
            String executable = currentProgram.getExecutablePath();
            File parent = executable == null
                ? null
                : new File(executable).getParentFile();
            if (parent == null) parent = new File(".");
            outputPath = new File(parent, currentProgram.getName() + "_decompiled").getPath();
        }

        Path outputDir = new File(outputPath).toPath().toAbsolutePath().normalize();
        Path functionsDir = outputDir.resolve("functions");
        Files.createDirectories(functionsDir);

        DecompInterface decompiler = new DecompInterface();
        decompiler.setOptions(new DecompileOptions());
        if (!decompiler.openProgram(currentProgram)) {
            println("ERROR: Ghidra could not open the current program in the decompiler.");
            decompiler.dispose();
            return;
        }

        FunctionManager manager = currentProgram.getFunctionManager();
        FunctionIterator iterator = manager.getFunctions(true);
        StringBuilder manifest = new StringBuilder();
        manifest.append("[\n");

        int total = 0;
        int succeeded = 0;
        int failed = 0;
        boolean first = true;

        try {
            while (iterator.hasNext()) {
                monitor.checkCancelled();
                Function function = iterator.next();
                if (function.isExternal()) continue;

                total++;
                Address entry = function.getEntryPoint();
                String address = entry.toString();
                String name = function.getName();
                long size = function.getBody().getNumAddresses();

                String status = "failed";
                String relativeFile = null;
                String error = null;

                try {
                    DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
                    if (result == null) {
                        error = "Ghidra returned no decompilation result";
                    } else if (!result.decompileCompleted()) {
                        error = result.getErrorMessage();
                    } else if (result.getDecompiledFunction() == null) {
                        error = "Ghidra returned no decompiled function";
                    } else {
                        String code = result.getDecompiledFunction().getC();
                        if (code == null || code.trim().isEmpty()) {
                            error = "Ghidra returned empty C pseudocode";
                        } else {
                            String fileName = String.format(
                                Locale.ROOT, "%08X_%s.c",
                                entry.getOffset(), safeFilePart(name));
                            Path filePath = functionsDir.resolve(fileName);
                            String header =
                                "/* Ghidra pseudocode; review types and memory accesses before editing. */\n" +
                                "/* Function: " + name + " */\n" +
                                "/* Address:  " + address + " */\n" +
                                "/* Size:     " + size + " bytes */\n\n";
                            writeUtf8(filePath, header + code + "\n");
                            relativeFile = "functions/" + fileName;
                            status = "decompiled";
                        }
                    }
                } catch (Exception exception) {
                    error = exception.getClass().getSimpleName() + ": " +
                        String.valueOf(exception.getMessage());
                }

                if ("decompiled".equals(status)) succeeded++;
                else failed++;

                if (!first) manifest.append(",\n");
                first = false;
                manifest.append("  {")
                    .append("\"address\":").append(json(address)).append(',')
                    .append("\"name\":").append(json(name)).append(',')
                    .append("\"size_bytes\":").append(size).append(',')
                    .append("\"status\":").append(json(status)).append(',')
                    .append("\"file\":").append(json(relativeFile)).append(',')
                    .append("\"error\":").append(json(error))
                    .append("}");

                if (total % 50 == 0) {
                    println("Progress: " + total + " functions (" +
                        succeeded + " decompiled, " + failed + " failed)");
                }
            }
        } finally {
            decompiler.dispose();
        }

        manifest.append("\n]\n");
        writeUtf8(outputDir.resolve("functions.json"), manifest.toString());

        String summary =
            "# Ghidra function decompilation\n\n" +
            "- Program: `" + currentProgram.getName() + "`\n" +
            "- Functions processed: " + total + "\n" +
            "- Decompiled: " + succeeded + "\n" +
            "- Failed: " + failed + "\n\n" +
            "Each successful function is in `functions/`. These files are Ghidra " +
            "pseudocode, not recovered original source and not guaranteed to compile. " +
            "Review types, globals, calling conventions, and memory accesses before " +
            "using the output in the Android build.\n";
        writeUtf8(outputDir.resolve("README.md"), summary);

        println("Done: " + succeeded + "/" + total +
            " functions exported to " + outputDir);
    }
}
