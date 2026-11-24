package fr.univ_eiffel.jdict;

import java.util.Map;

public final class WordNormalizer {
    // weird letters to normal letters map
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
    public static String normalize(String rawWord) {
        if (rawWord.isEmpty()) {
            return null;
        }

        StringBuilder sb = new StringBuilder();

        for (char ch : rawWord.toCharArray()) {
            char lower = Character.toLowerCase(ch);

            if ('a' <= lower && lower <= 'z') {
                sb.append(Character.toUpperCase(lower));
            }
            else if (LETTER_REPLACEMENTS.containsKey(lower)) {
                sb.append(LETTER_REPLACEMENTS.get(lower));
            }
            else {
                return null; // non latin character
            }
        }

        return sb.toString();
    }
}
