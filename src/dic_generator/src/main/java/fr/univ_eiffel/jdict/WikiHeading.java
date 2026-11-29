package fr.univ_eiffel.jdict;

// lines such as "=== {{S|nom|fr}} ==="
final class WikiHeading {
    private WikiHeading() { }

    // number of = characters at the start of the line
    static int level(String line) {
        int level = 0;
        while (level < line.length() && line.charAt(level) == '=') {
            level++;
        }
        return level;
    }

    // "=== {{S|nom|fr}} ===" returns "{{S|nom|fr}}"
    static String title(String line) {
        int start = level(line);
        int end = line.length();
        while (end > start && line.charAt(end - 1) == '=') {
            end--;
        }
        return line.substring(start, end).trim();
    }
}
