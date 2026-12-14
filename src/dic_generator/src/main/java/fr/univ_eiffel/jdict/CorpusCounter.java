package fr.univ_eiffel.jdict;

import module java.base;

// counts how often the words of a list appear in a text
public final class CorpusCounter {
    private final Set<String> words;
    private final Map<String, Long> counts = new HashMap<>();
    private final WordExtractor extractor = new WordExtractor();
    private long highest = 0;

    public CorpusCounter(Set<String> words) {
        this.words = Objects.requireNonNull(words);
    }

    public void addLine(String line) {
        for (String rawWord : extractor.extractWords(line)) {
            // same normalization as the words of the list
            String word = WordNormalizer.normalize(TitleOrder.sortKey(rawWord));
            if (word != null && words.contains(word)) {
                long count = counts.getOrDefault(word, 0L) + 1;
                counts.put(word, count);
                highest = Math.max(highest, count);
            }
        }
    }

    public long count(String word) {
        return counts.getOrDefault(word, 0L);
    }

    public long highestCount() {
        return highest;
    }

    // how many different words of the list appear
    public int seenWords() {
        return counts.size();
    }
}
