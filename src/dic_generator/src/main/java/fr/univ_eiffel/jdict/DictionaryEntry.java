package fr.univ_eiffel.jdict;

import module java.base;

// one line of the definitions file
public record DictionaryEntry(String title, Map<String, List<String>> definitions) { }
