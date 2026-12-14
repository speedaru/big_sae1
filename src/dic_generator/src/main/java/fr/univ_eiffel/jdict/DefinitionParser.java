package fr.univ_eiffel.jdict;

import module java.base;

// one implementation per wiktionary language
public interface DefinitionParser {
    // map from word type to its definitions
    Map<String, List<String>> parse(String wikitext);
}
