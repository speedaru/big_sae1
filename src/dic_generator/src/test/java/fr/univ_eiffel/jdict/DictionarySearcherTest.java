package fr.univ_eiffel.jdict;

import fr.univ_eiffel.DictionaryMaker;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class DictionarySearcherTest {
    @TempDir
    static Path dir;

    private static Path definitions;
    private static Path index;

    private final JsonEntryCodec codec = new JsonEntryCodec();

    @BeforeAll
    static void buildTheSampleDictionary() throws IOException, XMLStreamException {
        definitions = dir.resolve("definitions.dict");
        index = dir.resolve("definitions.index");

        DictionaryMaker maker = new DictionaryMaker(Language.FRENCH, new JsonEntryCodec());
        try (InputStream in = DictionarySearcherTest.class.getResourceAsStream("/wiktionary_sample.xml")) {
            maker.build(in, definitions, index);
        }
    }

    private List<String> titlesFound(String query) throws IOException {
        try (DictionaryReader reader = new DictionaryReader(definitions, index, codec)) {
            return new DictionarySearcher(reader).search(query).stream().map(DictionaryEntry::title).toList();
        }
    }

    @Test
    void normalizedFormFindsTheLigature() throws IOException {
        assertEquals(List.of("cœur"), titlesFound("COEUR"));
    }

    @Test
    void findsAWordByItsExactTitle() throws IOException {
        assertEquals(List.of("plage"), titlesFound("plage"));
        assertEquals(List.of("peut-être"), titlesFound("peut-être"));
        assertEquals(List.of("Paris"), titlesFound("Paris"));
    }

    @Test
    void anExactWordDoesNotReturnItsVariants() throws IOException {
        assertEquals(List.of("congres"), titlesFound("congres"));
        assertEquals(List.of("congrès"), titlesFound("congrès"));
        assertEquals(List.of("Congrès"), titlesFound("Congrès"));
    }

    @Test
    void aWordInUpperCaseReturnsEveryWordWithThatNormalizedForm() throws IOException {
        assertEquals(List.of("Congrès", "congres", "congrès"), titlesFound("CONGRES"));
        assertEquals(List.of("plage"), titlesFound("PLAGE"));
        assertEquals(List.of("être"), titlesFound("ETRE"));
    }

    @Test
    void unknownWordsGiveNothing() throws IOException {
        assertEquals(List.of(), titlesFound("zzzz"));
        assertEquals(List.of(), titlesFound("ZZZZ"));
        assertEquals(List.of(), titlesFound("aaaa"));
        assertEquals(List.of(), titlesFound("plages"));
        assertEquals(List.of(), titlesFound(""));
    }

    @Test
    void theWrongCaseIsNotAnExactMatch() throws IOException {
        assertEquals(List.of(), titlesFound("Plage"));
        assertEquals(List.of(), titlesFound("paris"));
    }

    @Test
    void findsEveryWordOfTheDictionary() throws IOException {
        try (DictionaryReader reader = new DictionaryReader(definitions, index, codec)) {
            DictionarySearcher searcher = new DictionarySearcher(reader);
            for (int i = 0; i < reader.count(); i++) {
                DictionaryEntry entry = reader.get(i);
                assertTrue(searcher.search(entry.title()).contains(entry), entry.title());
            }
        }
    }

    @Test
    void doesNotReadTheWholeFile() throws IOException {
        Path bigDefinitions = dir.resolve("big.dict");
        Path bigIndex = dir.resolve("big.index");

        int size = 1000;
        List<IndexEntry> ranges = new ArrayList<>();
        var header = new DefinitionsHeader("definition file", "20261014T145610Z", "fr", null);
        try (DefinitionsWriter writer = new DefinitionsWriter(bigDefinitions, header, codec)) {
            for (int i = 0; i < size; i++) {
                String title = String.format("mot%04d", i);
                ranges.add(writer.append(new DictionaryEntry(title, Map.of("nom", List.of("def " + i)))));
            }
        }
        new IndexWriter().write(bigIndex, ranges);

        int[] decodes = {0};
        EntryCodec countingCodec = new EntryCodec() {
            @Override
            public byte[] encode(DictionaryEntry entry) throws IOException {
                return codec.encode(entry);
            }

            @Override
            public DictionaryEntry decode(byte[] data) throws IOException {
                decodes[0]++;
                return codec.decode(data);
            }

            @Override
            public String compression() {
                return null;
            }
        };

        try (DictionaryReader reader = new DictionaryReader(bigDefinitions, bigIndex, countingCodec)) {
            DictionarySearcher searcher = new DictionarySearcher(reader);
            for (int i = 0; i < size; i += 37) {
                decodes[0] = 0;
                List<DictionaryEntry> found = searcher.search(String.format("mot%04d", i));

                assertEquals(1, found.size());
                assertTrue(decodes[0] <= 12, "read " + decodes[0] + " entries");
            }
        }
    }

    private int run(String... args) {
        return DictionarySearcher.run(args, out, err);
    }

    private final ByteArrayOutputStream outBytes = new ByteArrayOutputStream();
    private final ByteArrayOutputStream errBytes = new ByteArrayOutputStream();
    private final PrintStream out = new PrintStream(outBytes, true, StandardCharsets.UTF_8);
    private final PrintStream err = new PrintStream(errBytes, true, StandardCharsets.UTF_8);

    private String output() {
        return outBytes.toString(StandardCharsets.UTF_8);
    }

    private String base() {
        return dir.resolve("definitions").toString();
    }

    @Test
    void commandPrintsOneJsonLinePerWord() {
        assertEquals(0, run(base(), "CONGRES"));

        List<String> lines = output().lines().toList();
        assertEquals(3, lines.size());
        assertTrue(lines.get(0).startsWith("{\"title\":\"Congrès\",\"definitions\":{"));
        assertTrue(lines.get(1).startsWith("{\"title\":\"congres\",\"definitions\":{\"nom\":[\"''Pluriel de'' [[congre#fr|congre]].\"]}}"));
        assertTrue(lines.get(2).startsWith("{\"title\":\"congrès\""));
    }

    @Test
    void commandPrintsYamlWithThePrefix() throws IOException {
        assertEquals(0, run(base(), "yaml:congres"));

        assertTrue(output().contains("title: congres"));
        assertTrue(output().contains("nom:"));
        assertTrue(output().contains("Pluriel de"));
    }

    @Test
    void commandFailsOnAnUnknownWord() {
        assertEquals(2, run(base(), "zzzz"));
        assertEquals("", output());
        assertTrue(errBytes.toString(StandardCharsets.UTF_8).contains("zzzz"));
    }

    @Test
    void commandFailsWithoutArgumentsOrFiles() {
        assertEquals(254, run());
        assertEquals(255, run(dir.resolve("missing").toString(), "plage"));
    }

    @Test
    void commandReturnsOneForThePrefixOfAWord() {
        assertEquals(1, run(base(), "pla"));
        assertEquals(1, run(base(), "PLA"));
        assertEquals(1, run(base(), "Congr"));
        assertEquals("", output());
    }

    @Test
    void commandReturnsTwoWhenNoWordStartsWithTheQuery() {
        assertEquals(2, run(base(), "plages"));
        assertEquals(2, run(base(), "PLAGES"));
        assertEquals(2, run(base(), "Plag"));
        assertEquals(2, run(base(), ""));
    }
}
