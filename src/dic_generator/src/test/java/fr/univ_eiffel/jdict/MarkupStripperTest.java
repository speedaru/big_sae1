package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;

class MarkupStripperTest {
    @Test
    void plainTextIsKept() {
        assertEquals("un chat dort", MarkupStripper.plainText("un chat dort"));
    }

    @Test
    void removesTemplates() {
        assertEquals(" Partie d’un tout.", MarkupStripper.plainText("{{lexique|mathématiques|fr}} Partie d’un tout."));
        assertEquals("a  b", MarkupStripper.plainText("a {{par ext}} b"));
    }

    @Test
    void removesNestedTemplates() {
        assertEquals("avant  après", MarkupStripper.plainText("avant {{a|{{b|c}}|d}} après"));
    }

    @Test
    void keepsTheTextOfSimpleLinks() {
        assertEquals("un grain de sable", MarkupStripper.plainText("un grain de [[sable]]"));
    }

    @Test
    void keepsOnlyTheShownTextOfPipedLinks() {
        assertEquals("Étendue de sable", MarkupStripper.plainText("[[étendue|Étendue]] de [[sable]]"));
        assertEquals("congre", MarkupStripper.plainText("[[congre#fr|congre]]"));
    }

    @Test
    void keepsUnbalancedBracesAsText() {
        assertEquals("a }} b", MarkupStripper.plainText("a }} b"));
    }

    @Test
    void emptyTextStaysEmpty() {
        assertEquals("", MarkupStripper.plainText(""));
        assertEquals("", MarkupStripper.plainText("{{only a template}}"));
    }
}
