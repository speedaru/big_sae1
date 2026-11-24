package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;

class WordExtractorTest {
    private final WordExtractor extractor = new WordExtractor();

    @Test
    void splitsOnSpaces() {
        assertEquals(List.of("le", "chat", "dort"), extractor.extractWords("le chat dort"));
    }

    @Test
    void keepsOneWordLine() {
        assertEquals(List.of("chat"), extractor.extractWords("chat"));
    }

    @Test
    void emptyLineGivesNoWords() {
        assertEquals(List.of(), extractor.extractWords(""));
    }

    @Test
    void lineWithoutLettersGivesNoWords() {
        assertEquals(List.of(), extractor.extractWords("  , ; 123 -- !? "));
    }

    @Test
    void ignoresLeadingAndTrailingSeparators() {
        assertEquals(List.of("chat", "dort"), extractor.extractWords("  ,chat   dort!! "));
    }

    @Test
    void keepsWordAtTheEndOfTheLine() {
        assertEquals(List.of("le", "chat"), extractor.extractWords("le chat"));
    }

    @Test
    void splitsOnApostropheAndHyphen() {
        assertEquals(List.of("L", "été", "c", "est", "Peut", "être"),
                extractor.extractWords("L'été, c'est Peut-être"));
    }

    @Test
    void splitsOnCurlyApostrophe() {
        assertEquals(List.of("qu", "il"), extractor.extractWords("qu’il"));
    }

    @Test
    void digitsSeparateWords() {
        assertEquals(List.of("abc", "def"), extractor.extractWords("abc3def"));
    }

    @Test
    void keepsAccentsAndLigaturesAndCase() {
        assertEquals(List.of("Noël", "CŒUR", "ça"), extractor.extractWords("Noël CŒUR ça"));
    }

    @Test
    void keepsRepeatedWords() {
        assertEquals(List.of("chat", "chat", "chat"), extractor.extractWords("chat, chat. chat"));
    }
}
