package fr.univ_eiffel.jdict;

import java.text.Normalizer;
import java.util.Comparator;
import java.util.Locale;

// normalized form first, then the plain String order
public final class TitleOrder implements Comparator<String> {
    // uppercase and without diacritics: congrès gives CONGRES, cœur gives COEUR
    public static String sortKey(String title) {
        String decomposed = Normalizer.normalize(title, Normalizer.Form.NFD);

        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < decomposed.length(); i++) {
            char ch = decomposed.charAt(i);
            if (Character.getType(ch) == Character.NON_SPACING_MARK) {
                continue;
            }

            switch (ch) {
                case 'œ', 'Œ' -> sb.append("oe");
                case 'æ', 'Æ' -> sb.append("ae");
                default -> sb.append(ch);
            }
        }

        return sb.toString().toUpperCase(Locale.ROOT);
    }

    @Override
    public int compare(String a, String b) {
        int byKey = sortKey(a).compareTo(sortKey(b));
        if (byKey != 0) {
            return byKey;
        }
        return a.compareTo(b);
    }
}
