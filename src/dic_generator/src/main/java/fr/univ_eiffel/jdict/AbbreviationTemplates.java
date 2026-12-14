package fr.univ_eiffel.jdict;

import module java.base;

// definitions that start with templates such as {{sigle|fr}} are abbreviations
public final class AbbreviationTemplates {
    private final Set<String> names;

    // lowercase template names
    public AbbreviationTemplates(Set<String> names) {
        this.names = Objects.requireNonNull(names);
    }

    public boolean isAbbreviation(String definition) {
        int position = 0;

        while (true) {
            while (position < definition.length() && definition.charAt(position) == ' ') {
                position++;
            }
            if (!definition.startsWith("{{", position)) {
                return false;
            }

            int end = definition.indexOf("}}", position);
            if (end < 0) {
                return false;
            }

            String content = definition.substring(position + 2, end);
            int bar = content.indexOf('|');
            String name = bar < 0 ? content : content.substring(0, bar);
            if (names.contains(name.trim().toLowerCase(Locale.ROOT))) {
                return true;
            }
            position = end + 2;
        }
    }
}
