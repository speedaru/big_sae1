package fr.univ_eiffel.jdict;

import fr.univ_eiffel.DictionaryMaker;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.List;
import java.util.SortedMap;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

class CharTableMakerTest {
    @TempDir
    Path dir;

    private final CharTableMaker maker = new CharTableMaker(0.9, 1);

    private LetterCounter counterOf(String... texts) {
        LetterCounter counter = new LetterCounter();
        for (String text : texts) {
            counter.add(text);
        }
        return counter;
    }

    private void buildSample() throws IOException, XMLStreamException {
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml")) {
            new DictionaryMaker("fr", new FrenchWiktionaryParser(), new JsonEntryCodec())
                    .build(in, dir.resolve("definitions.dict"), dir.resolve("definitions.index"));
        }
    }

    @Test
    void weightsFollowTheFrequenciesOfTheLetters() {
        SortedMap<String, Integer> weights = maker.weights(counterOf("aaab"));

        assertEquals(List.of("A", "B"), List.copyOf(weights.keySet()));
        assertEquals(7500, weights.get("A"));
        assertEquals(2500, weights.get("B"));
    }

    @Test
    void lettersThatNeverAppearAreLeftOut() {
        SortedMap<String, Integer> weights = maker.weights(counterOf("a b c"));

        assertEquals(List.of("A", "B", "C"), List.copyOf(weights.keySet()));
    }

    @Test
    void everyWeightIsAtLeastOne() {
        SortedMap<String, Integer> weights = maker.weights(counterOf("a ".repeat(100_000) + "b"));

        assertEquals(1, weights.get("B"));
    }

    @Test
    void aLetterAlwaysFollowedByTheSameOneMakesADigram() {
        SortedMap<String, Integer> weights = maker.weights(counterOf("quoi que quel", "ecole"));

        assertTrue(weights.containsKey("QU"));
        assertFalse(weights.containsKey("Q"));
        assertFalse(weights.containsKey("U"));
        assertTrue(weights.containsKey("O"));
    }

    @Test
    void theLettersOfADigramAreNotCountedTwice() {
        // QU x3, O, I, E x2, L: 8 cells in all (only Q occurs often enough to make a digram)
        SortedMap<String, Integer> weights = new CharTableMaker(0.9, 3).weights(counterOf("quoi que quel"));

        assertEquals(List.of("E", "I", "L", "O", "QU"), List.copyOf(weights.keySet()));
        assertEquals(3750, weights.get("QU"));
        assertEquals(2500, weights.get("E"));
        assertEquals(1250, weights.get("O"));
    }

    @Test
    void aLetterThatOftenHasAnotherFollowerIsNotADigram() {
        SortedMap<String, Integer> weights = maker.weights(counterOf("qu qu qu qa qe"));

        assertFalse(weights.containsKey("QU"));
        assertTrue(weights.containsKey("Q"));
    }

    @Test
    void rareLettersAreNotDigramCandidates() {
        CharTableMaker strict = new CharTableMaker(0.9, 100);

        assertFalse(strict.weights(counterOf("quoi que")).containsKey("QU"));
    }

    @Test
    void sampleDictionaryGivesLettersOnlyFromTheEntries() throws IOException, XMLStreamException {
        buildSample();

        try (DictionaryReader reader = new DictionaryReader(dir.resolve("definitions.dict"), dir.resolve("definitions.index"), new JsonEntryCodec())) {
            SortedMap<String, Integer> weights = new CharTableMaker().weights(new CharTableMaker().count(reader));

            assertTrue(weights.get("E") > weights.getOrDefault("Z", 0));
            for (var cell : weights.entrySet()) {
                assertTrue(cell.getKey().matches("[A-Z]{1,2}"), cell.getKey());
                assertTrue(cell.getValue() > 0);
            }
        }
    }

    @Test
    void markupOfTheDefinitionsIsNotCounted() throws IOException, XMLStreamException {
        String xml = "<mediawiki><page><title>a</title><ns>0</ns><revision><text>"
                + "== {{langue|fr}} ==\n=== {{S|nom|fr}} ===\n# {{zzzzzz|zzzzzz}} [[zzzzzz|b]]"
                + "</text></revision></page></mediawiki>";
        new DictionaryMaker("fr", new FrenchWiktionaryParser(), new JsonEntryCodec())
                .build(new java.io.ByteArrayInputStream(xml.getBytes(StandardCharsets.UTF_8)),
                        dir.resolve("definitions.dict"), dir.resolve("definitions.index"));

        try (DictionaryReader reader = new DictionaryReader(dir.resolve("definitions.dict"), dir.resolve("definitions.index"), new JsonEntryCodec())) {
            LetterCounter counter = maker.count(reader);

            assertEquals(0, counter.count('Z'));
            assertEquals(2, counter.total());
        }
    }

    @Test
    void commandWritesTheFormatOfTheEngineWithUnixLineEndings() throws IOException, XMLStreamException {
        buildSample();
        ByteArrayOutputStream outBytes = new ByteArrayOutputStream();
        PrintStream out = new PrintStream(outBytes, true, StandardCharsets.UTF_8);

        int code = CharTableMaker.run(new String[] {dir.resolve("definitions").toString()}, out, System.err);

        assertEquals(0, code);
        List<String> lines = outBytes.toString(StandardCharsets.UTF_8).lines().toList();
        assertEquals("# LETTERS WEIGHT", lines.get(0));
        for (String line : lines.subList(1, lines.size())) {
            assertTrue(line.matches("[A-Z]{1,2} [1-9][0-9]*"), line);
        }
        assertFalse(outBytes.toString(StandardCharsets.UTF_8).contains("\r"));
    }

    @Test
    void commandFailsWithoutArgumentsOrFiles() {
        PrintStream silent = new PrintStream(new ByteArrayOutputStream());

        assertEquals(1, CharTableMaker.run(new String[] {}, silent, silent));
        assertEquals(1, CharTableMaker.run(new String[] {dir.resolve("missing").toString()}, silent, silent));
    }
}
