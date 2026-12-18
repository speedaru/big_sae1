package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNull;

class WordNormalizerTest {

    @ParameterizedTest
    @CsvSource({
            "chat, CHAT",
            "Chat, CHAT",
            "CHAT, CHAT",
            "noël, NOEL",
            "Noël, NOEL",
            "NOËL, NOEL",
            "été, ETE",
            "ÉTÉ, ETE",
            "garçon, GARCON",
            "cœur, COEUR",
            "Œuvre, OEUVRE",
            "æon, AEON",
            "Straße, STRASSE",
            "ÿ, Y",
            "a, A",
            "naïvé, NAIVE"
    })
    void normalizesToUppercaseAZ(String input, String expected) {
        assertEquals(expected, WordNormalizer.normalize(input));
    }

    @ParameterizedTest
    @ValueSource(strings = {"l'été", "peut-être", "abc3", "42", "a b", "chat!", "日本", "😀"})
    void rejectsWordsWithOtherCharacters(String input) {
        assertNull(WordNormalizer.normalize(input));
    }

    @Test
    void rejectsEmptyWord() {
        assertNull(WordNormalizer.normalize(""));
    }
}
