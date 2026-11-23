package fr.sae.boggle.dicgen;

/**
 * Turns the number of occurrences of a word into the weight written in the dictionary.
 * The engine reads the weight as a positive {@code double}; a line without weight means 1.0.
 * <p>
 * TODO: pick the policy (see docs/dic_generator_todo.md): raw count, count / total, logarithm, rank...
 */
@FunctionalInterface
public interface WeightPolicy {

    /**
     * @param count      occurrences of the word in the corpus
     * @param totalCount occurrences of all the kept words
     * @return a finite weight greater than 0
     */
    double weight(long count, long totalCount);
}
