package fr.sae.boggle.dicgen;

import java.util.Map;

public final class WordNormalizer {

    // lowercase non-ASCII letter -> replacement (can be several letters), a-z are not listed
    private static final Map<Character, String> LETTER_REPLACEMENTS = Map.ofEntries(
            Map.entry('à', "A"), Map.entry('â', "A"), Map.entry('ä', "A"),
            Map.entry('ç', "C"),
            Map.entry('é', "E"), Map.entry('è', "E"), Map.entry('ê', "E"), Map.entry('ë', "E"),
            Map.entry('î', "I"), Map.entry('ï', "I"),
            Map.entry('ô', "O"), Map.entry('ö', "O"),
            Map.entry('ù', "U"), Map.entry('û', "U"), Map.entry('ü', "U"),
            Map.entry('ÿ', "Y"),
            Map.entry('œ', "OE"), Map.entry('æ', "AE"), Map.entry('ß', "SS")
    );

    // returns null if the word cannot be written with A-Z only
    public String normalize(String rawWord) {
        // TODO
        throw new UnsupportedOperationException("TODO");
    }
}
