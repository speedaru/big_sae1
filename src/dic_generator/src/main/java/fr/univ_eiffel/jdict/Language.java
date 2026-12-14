package fr.univ_eiffel.jdict;

import module java.base;

// what depends on the language of the Wiktionary
public enum Language {
    FRENCH("fr", new FrenchWiktionaryParser(), Set.of("sigle", "abréviation", "acronyme")),
    ENGLISH("en", new EnglishWiktionaryParser(),
            Set.of("abbreviation of", "abbrev of", "abbr of", "acronym of", "initialism of"));

    private final String code;
    private final DefinitionParser parser;
    private final AbbreviationTemplates abbreviations;

    Language(String code, DefinitionParser parser, Set<String> abbreviationTemplates) {
        this.code = Objects.requireNonNull(code);
        this.parser = Objects.requireNonNull(parser);
        this.abbreviations = new AbbreviationTemplates(abbreviationTemplates);
    }

    public String getCode() {
        return code;
    }

    public DefinitionParser getParser() {
        return parser;
    }

    public boolean isAbbreviation(String definition) {
        return abbreviations.isAbbreviation(definition);
    }

    public static Language fromCode(String code) {
        for (Language language : values()) {
            if (language.code.equals(code)) {
                return language;
            }
        }
        throw new IllegalArgumentException("unsupported language: " + code);
    }
}
