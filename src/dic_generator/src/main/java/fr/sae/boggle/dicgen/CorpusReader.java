package fr.sae.boggle.dicgen;

import java.io.IOException;
import java.nio.file.Path;
import java.util.function.Consumer;

public final class CorpusReader {

    // line by line, so a big corpus never has to fit in memory
    public void readLines(Path file, Consumer<String> lineConsumer) throws IOException {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }
}
