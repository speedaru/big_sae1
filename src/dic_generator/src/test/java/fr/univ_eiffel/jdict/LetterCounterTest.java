package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;

class LetterCounterTest {
    private final LetterCounter counter = new LetterCounter();

    @Test
    void countsLettersWithoutCaseOrAccents() {
        counter.add("Été éTé");

        assertEquals(4, counter.count('E'));
        assertEquals(2, counter.count('T'));
        assertEquals(6, counter.total());
    }

    @Test
    void ignoresNonLetters() {
        counter.add("a1b-c d'e, 42!");

        assertEquals(5, counter.total());
    }

    @Test
    void aLigatureIsTwoLetters() {
        counter.add("cœur");

        assertEquals(1, counter.count('O'));
        assertEquals(1, counter.count('E'));
        assertEquals(1, counter.pairCount('O', 'E'));
        assertEquals(1, counter.pairCount('E', 'U'));
    }

    @Test
    void countsWhichLetterFollowsWhich() {
        counter.add("quoi que");

        assertEquals(2, counter.pairCount('Q', 'U'));
        assertEquals(1, counter.pairCount('U', 'O'));
        assertEquals(1, counter.pairCount('O', 'I'));
        assertEquals(1, counter.pairCount('U', 'E'));
    }

    @Test
    void aSeparatorEndsTheWord() {
        counter.add("ab cd a-d");

        assertEquals(1, counter.pairCount('A', 'B'));
        assertEquals(1, counter.pairCount('C', 'D'));
        assertEquals(0, counter.pairCount('B', 'C'));
        assertEquals(0, counter.pairCount('A', 'D'));
    }

    @Test
    void textsAreIndependent() {
        counter.add("a");
        counter.add("b");

        assertEquals(0, counter.pairCount('A', 'B'));
    }

    @Test
    void emptyCounterHasNothing() {
        assertEquals(0, counter.total());
        assertEquals(0, counter.count('A'));
    }
}
