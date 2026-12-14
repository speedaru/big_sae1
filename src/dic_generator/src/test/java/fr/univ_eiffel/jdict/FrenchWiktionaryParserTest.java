package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;

import javax.xml.stream.XMLStreamException;
import java.io.IOException;
import java.io.InputStream;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class FrenchWiktionaryParserTest {
    private static final Map<String, String> SAMPLE_TEXTS = new HashMap<>();

    private final FrenchWiktionaryParser parser = new FrenchWiktionaryParser();

    @BeforeAll
    static void readSample() throws IOException, XMLStreamException {
        try (InputStream in = FrenchWiktionaryParserTest.class.getResourceAsStream("/wiktionary_sample.xml")) {
            try (DumpReader dump = new DumpReader(in)) {
                WikiPage page;
                while ((page = dump.nextPage()) != null) {
                    SAMPLE_TEXTS.put(page.title(), page.text());
                }
            }
        }
    }

    private Map<String, List<String>> parseSample(String title) {
        return parser.parse(SAMPLE_TEXTS.get(title));
    }

    @Test
    void takesTheDefinitionsOfTheFrenchSection() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|nom|fr}} ===",
                "# first definition",
                "# second definition");

        assertEquals(Map.of("nom", List.of("first definition", "second definition")), parser.parse(text));
    }

    @Test
    void skipsExamples() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|nom|fr}} ===",
                "# the definition",
                "#* {{exemple | lang=fr | an example}}",
                "#: a comment");

        assertEquals(Map.of("nom", List.of("the definition")), parser.parse(text));
    }

    @Test
    void stopsAtTheNextLanguage() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|nom|fr}} ===",
                "# french",
                "== {{langue|de}} ==",
                "=== {{S|nom|de}} ===",
                "# german");

        assertEquals(Map.of("nom", List.of("french")), parser.parse(text));
    }

    @Test
    void ignoresALanguageBeforeTheFrenchSection() {
        String text = String.join("\n",
                "== {{langue|en}} ==",
                "=== {{S|nom|en}} ===",
                "# english",
                "== {{langue|fr}} ==",
                "=== {{S|nom|fr}} ===",
                "# french");

        assertEquals(Map.of("nom", List.of("french")), parser.parse(text));
    }

    @Test
    void mergesSectionsOfTheSameType() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|nom|fr|num=1}} ===",
                "# one",
                "=== {{S|nom|fr|num=2}} ===",
                "# two");

        assertEquals(Map.of("nom", List.of("one", "two")), parser.parse(text));
    }

    @Test
    void ignoresExtraHeadingParameters() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|prénom|fr|genre=mf}} ===",
                "# a name",
                "=== {{S|verbe|fr|flexion}} ===",
                "# a form");

        assertEquals(List.of("prénom", "verbe"), List.copyOf(parser.parse(text).keySet()));
    }

    @Test
    void ignoresSectionsThatAreNotWordTypes() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|nom|fr}} ===",
                "# the definition",
                "==== {{S|synonymes}} ====",
                "# not a definition",
                "=== {{S|homophones|fr}} ===",
                "* not a definition either",
                "=== {{S|prononciation}} ===",
                "# nor this");

        assertEquals(Map.of("nom", List.of("the definition")), parser.parse(text));
    }

    @Test
    void ignoresDefinitionsOutsideAnySection() {
        String text = String.join("\n",
                "# before everything",
                "== {{langue|fr}} ==",
                "# before the first type");

        assertTrue(parser.parse(text).isEmpty());
    }

    @Test
    void keepsTheOrderOfTheTypes() {
        String text = String.join("\n",
                "== {{langue|fr}} ==",
                "=== {{S|verbe|fr}} ===",
                "# v",
                "=== {{S|nom|fr}} ===",
                "# n",
                "=== {{S|adjectif|fr}} ===",
                "# a");

        assertEquals(List.of("verbe", "nom", "adjectif"), List.copyOf(parser.parse(text).keySet()));
    }

    @Test
    void handlesWindowsLineEndings() {
        String text = "== {{langue|fr}} ==\r\n=== {{S|nom|fr}} ===\r\n# a definition\r\n";

        assertEquals(Map.of("nom", List.of("a definition")), parser.parse(text));
    }

    @Test
    void emptyTextOrNoFrenchSectionGivesNothing() {
        assertTrue(parser.parse("").isEmpty());
        assertTrue(parser.parse("#REDIRECTION [[autre]]").isEmpty());
        assertTrue(parser.parse("== {{langue|de}} ==\n=== {{S|nom|de}} ===\n# x").isEmpty());
    }

    @Test
    void keepsTheMarkupOfTheDefinitions() {
        Map<String, List<String>> definitions = parseSample("congres");

        assertEquals(Map.of("nom", List.of("''Pluriel de'' [[congre#fr|congre]].")), definitions);
    }

    @Test
    void parsesPlage() {
        Map<String, List<String>> definitions = parseSample("plage");

        assertEquals(List.of("nom", "verbe"), List.copyOf(definitions.keySet()));
        assertEquals(7, definitions.get("nom").size());
        assertEquals("[[étendue|Étendue]] de [[sable]] ou de [[galet]]s bordant un plan d’[[eau]].",
                definitions.get("nom").get(0));
        assertEquals(5, definitions.get("verbe").size());
    }

    @Test
    void parsesChatWithSeveralNounSections() {
        Map<String, List<String>> definitions = parseSample("chat");

        assertEquals(List.of("nom"), List.copyOf(definitions.keySet()));
        assertEquals(16, definitions.get("nom").size());
    }

    @Test
    void parsesParisTypesInOrder() {
        Map<String, List<String>> definitions = parseSample("Paris");

        assertEquals(List.of("nom propre", "nom de famille", "prénom"), List.copyOf(definitions.keySet()));
    }

    @Test
    void parsesEveryWordOfTheSample() {
        for (String title : SAMPLE_TEXTS.keySet()) {
            assertTrue(!parseSample(title).isEmpty(), title);
        }
    }
}
