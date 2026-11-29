package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertTrue;

class LanguagesTest {
    @Test
    void findsTheSupportedLanguages() {
        assertSame(Languages.FRENCH, Languages.find("fr").orElseThrow());
        assertSame(Languages.ENGLISH, Languages.find("en").orElseThrow());
    }

    @Test
    void unknownLanguageIsEmpty() {
        assertTrue(Languages.find("de").isEmpty());
        assertTrue(Languages.find(null).isEmpty());
    }

    @Test
    void eachLanguageHasItsOwnAbbreviationTemplates() {
        assertTrue(Languages.FRENCH.isAbbreviation().test("{{sigle|fr}} Un sigle."));
        assertFalse(Languages.FRENCH.isAbbreviation().test("{{acronym of|en|x}}"));
        assertTrue(Languages.ENGLISH.isAbbreviation().test("{{lb|en|sports}} {{acronym of|en|National}}"));
        assertFalse(Languages.ENGLISH.isAbbreviation().test("{{sigle|fr}}"));
    }
}
