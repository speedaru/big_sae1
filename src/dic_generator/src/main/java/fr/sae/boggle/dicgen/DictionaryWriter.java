package fr.sae.boggle.dicgen;

import java.io.IOException;
import java.nio.file.Path;
import java.util.Map;

/**
 * Writes the dictionary in the text format read by the C engine ({@code dictionnary_build}):
 * one word per line, {@code WORD WEIGHT}, separated by one space, uppercase A-Z, {@code '.'} as the
 * decimal separator (never the locale one), lines starting with {@code '#'} are comments.
 */
public final class DictionaryWriter {

    public void write(Path output, Map<String, Long> counts, WeightPolicy policy) throws IOException {
        // TODO: sort the words (stable, diff friendly output), format with Locale.ROOT, UTF-8 / LF line endings
        throw new UnsupportedOperationException("TODO");
    }
}
