package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import java.util.Set;

import static org.junit.jupiter.api.Assertions.assertEquals;

class CorpusCounterTest {
    private final CorpusCounter counter = new CorpusCounter(Set.of("ETE", "OEIL", "EAU", "L"));

    @Test
    void countsTheNormalizedFormOfTheWords() {
        counter.addLine("L'été, un Été... ETE ! L'œil et l'eau.");

        assertEquals(3, counter.count("ETE"));
        assertEquals(1, counter.count("OEIL"));
        assertEquals(1, counter.count("EAU"));
        assertEquals(3, counter.count("L"));
        assertEquals(3, counter.highestCount());
        assertEquals(4, counter.seenWords());
    }

    @Test
    void ignoresWordsThatAreNotInTheList() {
        counter.addLine("un chat gris 42");

        assertEquals(0, counter.count("CHAT"));
        assertEquals(0, counter.highestCount());
        assertEquals(0, counter.seenWords());
    }

    @Test
    void addsUpSeveralLines() {
        counter.addLine("eau");
        counter.addLine("EAU eau");

        assertEquals(3, counter.count("EAU"));
    }
}
