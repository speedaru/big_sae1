package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

class FrenchAbbreviationsTest {
    @Test
    void recognizesTheAbbreviationTemplates() {
        assertTrue(FrenchAbbreviations.isAbbreviation("{{sigle|fr}} Point de raccordement."));
        assertTrue(FrenchAbbreviations.isAbbreviation("{{abréviation|fr}} Et cetera."));
        assertTrue(FrenchAbbreviations.isAbbreviation("{{acronyme|fr}}"));
    }

    @Test
    void findsTheTemplateAfterOtherTemplates() {
        assertTrue(FrenchAbbreviations.isAbbreviation("{{lexique|télécommunications|fr}} {{France|fr}} {{sigle|fr}} [[point]]."));
        assertTrue(FrenchAbbreviations.isAbbreviation("  {{Sigle|fr}} x"));
    }

    @Test
    void ignoresOtherDefinitions() {
        assertFalse(FrenchAbbreviations.isAbbreviation("Un animal."));
        assertFalse(FrenchAbbreviations.isAbbreviation("{{lexique|informatique|fr}} Un programme."));
        assertFalse(FrenchAbbreviations.isAbbreviation(""));
    }

    @Test
    void onlyLooksAtTheTemplatesBeforeTheText() {
        assertFalse(FrenchAbbreviations.isAbbreviation("Un mot {{sigle|fr}}."));
        assertFalse(FrenchAbbreviations.isAbbreviation("{{lexique|fr}} Une {{abréviation|fr}}."));
    }

    @Test
    void anUnclosedTemplateIsNotAnAbbreviation() {
        assertFalse(FrenchAbbreviations.isAbbreviation("{{sigle|fr"));
    }
}
