package fr.univ_eiffel.jdict;

import java.util.function.Predicate;

// what depends on the language of the Wiktionary
public record Language(String code, DefinitionParser parser, Predicate<String> isAbbreviation) { }
