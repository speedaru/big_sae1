package fr.sae.boggle.dicgen;

import java.util.ArrayList;
import java.util.List;

public final class WordExtractor {
    // split words by non letter characters
    public List<String> extractWords(String line) {
        List<String> words = new ArrayList<>();

        int start = -1;
        for (int i = 0; i < line.length(); i++) {
            if (Character.isLetter(line.charAt(i))) {
                if (start < 0) start = i;
            }
            else if (start >= 0) {
                words.add(line.substring(start, i));
                start = -1;
            }
        }

        // add final word
        if (start >= 0) {
            words.add(line.substring(start));
        }

        return words;
    }
}
