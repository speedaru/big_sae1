package fr.univ_eiffel.jdict;

import java.util.Map;
import java.util.Optional;
import java.util.Set;

public final class Languages {
    public static final Language FRENCH = new Language("fr", new FrenchWiktionaryParser(),
            new AbbreviationTemplates(Set.of("sigle", "abréviation", "acronyme"))::isAbbreviation);

    public static final Language ENGLISH = new Language("en", new EnglishWiktionaryParser(),
            new AbbreviationTemplates(Set.of("abbreviation of", "abbrev of", "abbr of", "acronym of", "initialism of"))::isAbbreviation);

    private static final Map<String, Language> BY_CODE = Map.of(FRENCH.code(), FRENCH, ENGLISH.code(), ENGLISH);

    private Languages() { }

    public static Optional<Language> find(String code) {
        if (code == null) {
            return Optional.empty();
        }
        return Optional.ofNullable(BY_CODE.get(code));
    }
}
