package fr.sae.boggle.dicgen;

import java.nio.file.Path;
import java.util.List;

/**
 * Command line options of the generator.
 * <p>
 * TODO: decide the final list, see docs/dic_generator_todo.md (output file, minimum word length,
 * minimum occurrence count, weight policy, maximum number of words).
 */
public record CliOptions(
        List<Path> corpusFiles,
        Path outputFile,
        int minLength,
        long minCount
) {

    /** Parses the command line, throws {@link IllegalArgumentException} with a usage message on bad arguments. */
    public static CliOptions parse(String[] args) {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }

    public static String usage() {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }
}
