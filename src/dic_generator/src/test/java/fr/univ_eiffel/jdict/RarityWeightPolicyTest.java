package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class RarityWeightPolicyTest {
    private final RarityWeightPolicy policy = new RarityWeightPolicy();

    @Test
    void mostFrequentWordWeighsOne() {
        assertEquals(1.0, policy.weight(500, 500), 1e-9);
    }

    @Test
    void unseenWordWeighsTwo() {
        assertEquals(2.0, policy.weight(0, 500), 1e-9);
    }

    @Test
    void rarerWordsWeighMore() {
        assertTrue(policy.weight(1, 500) > policy.weight(10, 500));
        assertTrue(policy.weight(10, 500) > policy.weight(100, 500));
    }
}
