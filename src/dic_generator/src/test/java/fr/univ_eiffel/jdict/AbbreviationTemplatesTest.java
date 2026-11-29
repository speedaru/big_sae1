package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.util.Set;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

class AbbreviationTemplatesTest {
    private final AbbreviationTemplates french = new AbbreviationTemplates(Set.of("sigle", "abréviation", "acronyme"));

    @Test
    void recognizesTheAbbreviationTemplates() {
        assertTrue(french.isAbbreviation("{{sigle|fr}} Point de raccordement."));
        assertTrue(french.isAbbreviation("{{abréviation|fr}} Et cetera."));
        assertTrue(french.isAbbreviation("{{acronyme|fr}}"));
    }

    @Test
    void findsTheTemplateAfterOtherTemplates() {
        assertTrue(french.isAbbreviation("{{lexique|télécommunications|fr}} {{France|fr}} {{sigle|fr}} [[point]]."));
        assertTrue(french.isAbbreviation("  {{Sigle|fr}} x"));
    }

    @Test
    void ignoresOtherDefinitions() {
        assertFalse(french.isAbbreviation("Un animal."));
        assertFalse(french.isAbbreviation("{{lexique|informatique|fr}} Un programme."));
        assertFalse(french.isAbbreviation(""));
    }

    @Test
    void onlyLooksAtTheTemplatesBeforeTheText() {
        assertFalse(french.isAbbreviation("Un mot {{sigle|fr}}."));
        assertFalse(french.isAbbreviation("{{lexique|fr}} Une {{abréviation|fr}}."));
    }

    @Test
    void anUnclosedTemplateIsNotAnAbbreviation() {
        assertFalse(french.isAbbreviation("{{sigle|fr"));
    }
}
