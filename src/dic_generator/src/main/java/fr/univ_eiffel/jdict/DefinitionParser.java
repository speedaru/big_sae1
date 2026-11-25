package fr.univ_eiffel.jdict;

import java.util.List;
import java.util.Map;

// one implementation per wiktionary language
public interface DefinitionParser {
    // map from word type to its definitions
    Map<String, List<String>> parse(String wikitext);
}
