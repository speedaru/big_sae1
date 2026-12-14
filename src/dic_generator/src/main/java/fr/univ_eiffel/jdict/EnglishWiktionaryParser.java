package fr.univ_eiffel.jdict;

import module java.base;

public final class EnglishWiktionaryParser implements DefinitionParser {
    private static final String ENGLISH_SECTION = "English";
    private static final String DEFINITION_PREFIX = "# ";
    private static final String SUB_DEFINITION_PREFIX = "## ";

    private static final Set<String> WORD_TYPES = Set.of(
            "noun", "proper noun", "verb", "adjective", "adverb", "pronoun", "preposition", "postposition",
            "conjunction", "interjection", "determiner", "article", "numeral", "number", "particle",
            "contraction", "phrase", "prepositional phrase", "proverb", "idiom", "prefix", "suffix",
            "infix", "affix", "symbol", "letter", "abbreviation", "acronym", "initialism");

    @Override
    public Map<String, List<String>> parse(String wikitext) {
        Map<String, List<String>> definitions = new LinkedHashMap<>();

        boolean inEnglish = false;
        String currentType = null;

        for (String line : wikitext.lines().toList()) {
            if (line.startsWith("=")) {
                int level = WikiHeading.level(line);
                String title = WikiHeading.title(line);

                if (level == 2) {
                    inEnglish = title.equals(ENGLISH_SECTION);
                    currentType = null;
                }
                else if (inEnglish) {
                    currentType = wordType(title);
                }
            }
            else if (currentType != null) {
                String definition = definitionOf(line);
                if (!definition.isEmpty()) {
                    add(definitions, currentType, definition);
                }
            }
        }

        return definitions;
    }

    private static void add(Map<String, List<String>> definitions, String type, String definition) {
        if (!definitions.containsKey(type)) {
            definitions.put(type, new ArrayList<>());
        }
        definitions.get(type).add(definition);
    }

    // "Proper noun" returns "proper noun". null when it is not a word type section
    private static String wordType(String title) {
        String type = title.toLowerCase(Locale.ROOT);
        if (WORD_TYPES.contains(type)) {
            return type;
        }
        return null;
    }

    // the examples and quotations start with #* or #:, they are not definitions
    private static String definitionOf(String line) {
        if (line.startsWith(DEFINITION_PREFIX)) {
            return line.substring(DEFINITION_PREFIX.length()).trim();
        }
        if (line.startsWith(SUB_DEFINITION_PREFIX)) {
            return line.substring(SUB_DEFINITION_PREFIX.length()).trim();
        }
        return "";
    }
}
