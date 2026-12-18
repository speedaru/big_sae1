package fr.univ_eiffel.jdict;

public class WordNormalizer {
    // uppercase without accents, été gives ETE and cœur gives COEUR
    // returns null if the word cannot be written with A-Z only
    public static String normalize(String rawWord) {
        if (rawWord.isEmpty()) {
            return null;
        }

        String word = TitleOrder.sortKey(rawWord);
        for (char ch : word.toCharArray()) {
            if (ch < 'A' || ch > 'Z') {
                return null; // digit, dash, apostrophe or non latin letter
            }
        }

        return word;
    }
}
