package fr.sae.boggle.dicgen;

/**
 * Turns a raw word into the form the C engine accepts: uppercase letters {@code A-Z} only
 * (no accent, no ligature). The engine rejects any other character.
 * <p>
 * TODO: accents (e with acute, c with cedilla...), ligatures (oe, ae), ss for the German sharp s,
 * and what to do with a word that still contains a non A-Z character after normalization (drop it).
 */
public final class WordNormalizer {

    /** Returns the normalized word, or {@code null} if the word cannot be written with A-Z only. */
    public String normalize(String rawWord) {
        // TODO: java.text.Normalizer (NFD) then remove the combining marks
        throw new UnsupportedOperationException("TODO");
    }
}
