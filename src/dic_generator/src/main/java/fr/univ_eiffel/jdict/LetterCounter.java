package fr.univ_eiffel.jdict;

// counts the letters A-Z of a string and which letter follows which inside a word
public final class LetterCounter {
    private static final int ALPHABET = 26;

    private final long[] letters = new long[ALPHABET];
    private final long[][] pairs = new long[ALPHABET][ALPHABET];

    public void add(String text) {
        int previous = -1;

        for (char ch : TitleOrder.sortKey(text).toCharArray()) {
            String normalized = WordNormalizer.normalize(String.valueOf(ch));
            if (normalized == null) {
                previous = -1;
                continue;
            }

            for (char letter : normalized.toCharArray()) {
                int index = letter - 'A';
                letters[index]++;
                if (previous >= 0) {
                    pairs[previous][index]++;
                }
                previous = index;
            }
        }
    }

    public long count(char letter) {
        return letters[letter - 'A'];
    }

    // how many times second comes right after first, in the same word
    public long pairCount(char first, char second) {
        return pairs[first - 'A'][second - 'A'];
    }

    public long total() {
        long total = 0;
        for (long count : letters) {
            total += count;
        }
        return total;
    }
}
