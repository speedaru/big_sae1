package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class EnglishWiktionaryParserTest {
    private final DefinitionParser parser = new EnglishWiktionaryParser();

    @Test
    void readsTheDefinitionsOfEachWordType() {
        String text = """
                ==English==

                ===Pronunciation===
                * {{IPA|en|/kæt/}}

                ===Noun===
                {{en-noun}}

                # A [[feline]] animal.
                # {{lb|en|slang}} A [[jazz]] fan.

                ===Verb===
                {{en-verb}}

                # To [[vomit]].
                """;

        assertEquals(Map.of(
                "noun", List.of("A [[feline]] animal.", "{{lb|en|slang}} A [[jazz]] fan."),
                "verb", List.of("To [[vomit]].")), parser.parse(text));
    }

    @Test
    void ignoresOtherLanguages() {
        String text = """
                ==Translingual==
                ===Symbol===
                # An ISO code.

                ==English==
                ===Noun===
                # A word.

                ==French==
                ===Noun===
                # Un mot.
                """;

        assertEquals(Map.of("noun", List.of("A word.")), parser.parse(text));
    }

    @Test
    void skipsExamplesAndQuotations() {
        String text = """
                ==English==
                ===Noun===
                # A definition.
                #* {{quote-book|en|year=1967}}
                #: An example.
                #:: Another one.
                """;

        assertEquals(Map.of("noun", List.of("A definition.")), parser.parse(text));
    }

    @Test
    void keepsTheSubSenses() {
        String text = """
                ==English==
                ===Verb===
                # To move [[swiftly]].
                ## {{lb|en|intransitive}} To go fast.
                ##: {{ux|en|I run.}}
                ##* {{quote-book|en}}
                """;

        assertEquals(List.of("To move [[swiftly]].", "{{lb|en|intransitive}} To go fast."), parser.parse(text).get("verb"));
    }

    @Test
    void readsTheSectionsUnderNumberedEtymologies() {
        String text = """
                ==English==
                ===Etymology 1===
                From Old English.
                ====Noun====
                # A first thing.
                ===Etymology 2===
                ====Verb====
                # To do a second thing.
                ====Noun====
                # A second thing.
                """;

        assertEquals(Map.of(
                "noun", List.of("A first thing.", "A second thing."),
                "verb", List.of("To do a second thing.")), parser.parse(text));
    }

    @Test
    void ignoresSectionsThatAreNotWordTypes() {
        String text = """
                ==English==
                ===Noun===
                # A thing.
                ====Translations====
                # not a definition
                ===Anagrams===
                # not a definition either
                """;

        assertEquals(Map.of("noun", List.of("A thing.")), parser.parse(text));
    }

    @Test
    void typesAreLowercaseAndHeadingsMayHaveSpaces() {
        String text = """
                ==English==
                === Proper noun ===
                # A [[name]].
                """;

        assertTrue(parser.parse(text).containsKey("proper noun"));
    }

    @Test
    void noEnglishSectionGivesNothing() {
        assertTrue(parser.parse("==French==\n===Noun===\n# Un mot.\n").isEmpty());
        assertTrue(parser.parse("").isEmpty());
    }
}
