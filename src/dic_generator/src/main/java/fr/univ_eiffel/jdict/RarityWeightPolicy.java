package fr.univ_eiffel.jdict;

// 1 - 2 most frequent to least frequent
public final class RarityWeightPolicy implements WeightPolicy {
    @Override
    public double weight(long occurrences, long highestOccurrences) {
        return 2.0 - Math.log1p(occurrences) / Math.log1p(highestOccurrences);
    }
}
