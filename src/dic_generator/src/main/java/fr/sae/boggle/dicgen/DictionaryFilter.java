package fr.sae.boggle.dicgen;

import java.util.Map;

/**
 * Removes the words that should not be in the dictionary: too short (the game needs words of at least
 * 3 or 4 letters), too rare (typos, names) or too long.
 */
public final class DictionaryFilter {

    public Map<String, Long> filter(Map<String, Long> counts, int minLength, long minCount) {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }
}
