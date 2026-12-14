package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class LanguageTest {
    @Test
    void findsTheSupportedLanguages() {
        assertSame(Language.FRENCH, Language.fromCode("fr"));
        assertSame(Language.ENGLISH, Language.fromCode("en"));
    }

    @Test
    void rejectsAnUnknownLanguage() {
        assertThrows(IllegalArgumentException.class, () -> Language.fromCode("de"));
        assertThrows(IllegalArgumentException.class, () -> Language.fromCode(null));
    }

    @Test
    void eachLanguageHasItsOwnAbbreviationTemplates() {
        assertTrue(Language.FRENCH.isAbbreviation("{{sigle|fr}} Un sigle."));
        assertFalse(Language.FRENCH.isAbbreviation("{{acronym of|en|x}}"));
        assertTrue(Language.ENGLISH.isAbbreviation("{{lb|en|sports}} {{acronym of|en|National}}"));
        assertFalse(Language.ENGLISH.isAbbreviation("{{sigle|fr}}"));
    }
}
