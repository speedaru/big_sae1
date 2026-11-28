package fr.univ_eiffel.jdict;

// keeps the readable text of a media wiki definition
public final class MarkupStripper {
    private MarkupStripper() {
    }

    // "{{lexique|math|fr}} un [[sable|grain]] de [[sel]]" becomes " un grain de sel"
    public static String plainText(String wikitext) {
        StringBuilder text = new StringBuilder();
        int templateDepth = 0;
        int linkStart = -1;

        int i = 0;
        while (i < wikitext.length()) {
            if (wikitext.startsWith("{{", i)) {
                templateDepth++;
                i += 2;
            }
            else if (templateDepth > 0 && wikitext.startsWith("}}", i)) {
                templateDepth--;
                i += 2;
            }
            else if (templateDepth > 0) {
                i++;
            }
            else if (wikitext.startsWith("[[", i)) {
                linkStart = text.length();
                i += 2;
            }
            else if (wikitext.startsWith("]]", i)) {
                linkStart = -1;
                i += 2;
            }
            else if (wikitext.charAt(i) == '|' && linkStart >= 0) {
                // [[target|shown text]] only the shown text is kept
                text.setLength(linkStart);
                linkStart = -1;
                i++;
            }
            else {
                text.append(wikitext.charAt(i));
                i++;
            }
        }

        return text.toString();
    }
}
