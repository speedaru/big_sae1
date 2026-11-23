package fr.sae.boggle.dicgen;

import java.io.IOException;
import java.nio.file.Path;
import java.util.Map;

public final class DictionaryWriter {

    // format: one "WORD WEIGHT" line per word, A-Z only, "." as decimal separator
    public void write(Path output, Map<String, Long> counts, WeightPolicy policy) throws IOException {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }
}
