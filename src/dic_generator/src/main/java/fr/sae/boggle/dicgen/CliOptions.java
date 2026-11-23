package fr.sae.boggle.dicgen;

import java.nio.file.Path;
import java.util.List;

public record CliOptions(
        List<Path> corpusFiles,
        Path outputFile,
        int minLength,
        long minCount
) {

    public static CliOptions parse(String[] args) {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }

    public static String usage() {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }
}
