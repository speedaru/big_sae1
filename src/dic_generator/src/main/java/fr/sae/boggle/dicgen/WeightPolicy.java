package fr.sae.boggle.dicgen;

@FunctionalInterface
public interface WeightPolicy {

    // must be finite and greater than 0
    double weight(long count, long totalCount);
}
