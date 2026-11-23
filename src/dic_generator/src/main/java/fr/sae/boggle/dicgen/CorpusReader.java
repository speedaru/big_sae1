package fr.sae.boggle.dicgen;

import java.io.IOException;
import java.nio.file.Path;
import java.util.function.Consumer;

/**
 * Reads the text corpus files (UTF-8) and hands the text to the caller line by line,
 * so a big corpus never has to fit in memory.
 */
public final class CorpusReader {

    /** Calls {@code lineConsumer} for every line of the file. */
    public void readLines(Path file, Consumer<String> lineConsumer) throws IOException {
        // TODO: Files.newBufferedReader (UTF-8), decide what to do with a bad encoding
        throw new UnsupportedOperationException("TODO");
    }
}
