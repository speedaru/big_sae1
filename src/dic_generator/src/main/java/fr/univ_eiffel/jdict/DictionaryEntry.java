package fr.univ_eiffel.jdict;

import java.util.List;
import java.util.Map;

// one line of the definitions file
public record DictionaryEntry(String title, Map<String, List<String>> definitions) { }
