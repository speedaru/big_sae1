package fr.univ_eiffel.jdict;

import module java.base;

public final class FrenchWiktionaryParser implements DefinitionParser {
    private static final String FRENCH_SECTION = "{{langue|fr}}";
    private static final String LANGUAGE_CODE = "fr";
    private static final String TYPE_PREFIX = "{{S|";
    private static final String TYPE_SUFFIX = "}}";
    private static final String DEFINITION_PREFIX = "# ";

    @Override
    public Map<String, List<String>> parse(String wikitext) {
        Map<String, List<String>> definitions = new LinkedHashMap<>();

        boolean inFrench = false;
        String currentType = null;

        for (String line : wikitext.lines().toList()) {
            if (line.startsWith("=")) {
                int level = WikiHeading.level(line);
                String title = WikiHeading.title(line);

                if (level == 2) {
                    inFrench = title.equals(FRENCH_SECTION);
                    currentType = null;
                }
                else if (inFrench) {
                    currentType = wordType(title);
                }
            }
            else if (currentType != null && line.startsWith(DEFINITION_PREFIX)) {
                String definition = line.substring(DEFINITION_PREFIX.length()).trim();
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

    // "{{S|nom|fr|num=1}}" returns "nom". null when it is not a french word type section
    private static String wordType(String title) {
        if (!title.startsWith(TYPE_PREFIX) || !title.endsWith(TYPE_SUFFIX)) {
            return null;
        }

        String inside = title.substring(TYPE_PREFIX.length(), title.length() - TYPE_SUFFIX.length());
        List<String> parameters = splitOnPipe(inside);
        if (parameters.size() < 2 || !parameters.get(1).trim().equals(LANGUAGE_CODE)) {
            return null;
        }

        return parameters.get(0).trim();
    }

    private static List<String> splitOnPipe(String text) {
        List<String> parts = new ArrayList<>();
        int start = 0;
        for (int i = 0; i < text.length(); i++) {
            if (text.charAt(i) == '|') {
                parts.add(text.substring(start, i));
                start = i + 1;
            }
        }
        parts.add(text.substring(start));
        return parts;
    }
}
