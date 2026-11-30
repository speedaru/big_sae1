package fr.univ_eiffel.jdict;

public interface WeightPolicy {
    double weight(long occurrences, long highestOccurrences);
}
