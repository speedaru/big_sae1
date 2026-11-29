package fr.univ_eiffel.jdict;

import java.nio.file.Path;

// the "definitions" or "compressed:definitions" argument of the programs
public record DictionaryName(String base, boolean compressed) {
    static final String COMPRESSED_PREFIX = "compressed:";

    public static DictionaryName parse(String argument) {
        if (argument.startsWith(COMPRESSED_PREFIX)) {
            return new DictionaryName(argument.substring(COMPRESSED_PREFIX.length()), true);
        }
        return new DictionaryName(argument, false);
    }

    public Path definitionsFile() {
        return Path.of(base + ".dict");
    }

    public Path indexFile() {
        return Path.of(base + ".index");
    }
}
