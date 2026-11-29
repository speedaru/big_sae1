package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class TitleOrderTest {
    private final TitleOrder order = new TitleOrder();

    @Test
    void sortKeyIsUppercaseWithoutDiacritics() {
        assertEquals("CONGRES", TitleOrder.sortKey("congres"));
        assertEquals("CONGRES", TitleOrder.sortKey("congrès"));
        assertEquals("CONGRES", TitleOrder.sortKey("Congrès"));
        assertEquals("CAFE", TitleOrder.sortKey("café"));
        assertEquals("GARCON", TitleOrder.sortKey("garçon"));
    }

    @Test
    void sortKeyExpandsLigatures() {
        assertEquals("COEUR", TitleOrder.sortKey("cœur"));
        assertEquals("COEUR", TitleOrder.sortKey("Cœur"));
        assertEquals("OEUF", TitleOrder.sortKey("ŒUF"));
        assertEquals("CAESIUM", TitleOrder.sortKey("cæsium"));
    }

    @Test
    void ligatureSortsLikeItsLetters() {
        assertTrue(order.compare("coeur", "cœur") < 0);
        assertTrue(order.compare("cœur", "coin") < 0);
        assertTrue(order.compare("cœur", "cocon") > 0);
    }

    @Test
    void sortKeyHandlesDecomposedAccents() {
        assertEquals("CAFE", TitleOrder.sortKey("café"));
    }

    @Test
    void sortKeyKeepsOtherCharacters() {
        assertEquals("PEUT-ETRE", TitleOrder.sortKey("peut-être"));
        assertEquals("L'ETE", TitleOrder.sortKey("l'été"));
        assertEquals("", TitleOrder.sortKey(""));
    }

    @Test
    void sameKeyIsOrderedByUnicodeCode() {
        assertTrue(order.compare("congres", "congrès") < 0);
        assertTrue(order.compare("congrès", "congres") > 0);
        assertTrue(order.compare("Congrès", "congres") < 0);
    }

    @Test
    void differentKeysAreOrderedByKey() {
        assertTrue(order.compare("abc", "abd") < 0);
        assertTrue(order.compare("zèbre", "zoo") < 0);
        assertTrue(order.compare("été", "fin") < 0);
        assertTrue(order.compare("Zoo", "abc") > 0);
    }

    @Test
    void equalTitlesCompareAsEqual() {
        assertEquals(0, order.compare("congrès", "congrès"));
    }

    @Test
    void sortsTheSubjectExample() {
        List<String> titles = new ArrayList<>(List.of("congrès", "Congrès", "congres", "abaisse"));
        Collections.sort(titles, order);

        assertEquals(List.of("abaisse", "Congrès", "congres", "congrès"), titles);
    }
}
